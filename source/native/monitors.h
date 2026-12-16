// One independent Win32 surface per selected work area. All geometry is in
// signed virtual desktop pixels until it is translated to layer coordinates.
#define SCREEN_LIMIT 8
typedef struct {
    HMONITOR monitor;
    RECT desktop, work;
    HWND layer;
    HDC memDC;
    HGDIOBJ orig;
    HBITMAP dib;
    Margin margins[2];
    Weather field;
    ULONGLONG scanTime, lastStep;
    BOOL covered, strip;
    UINT dpi;
} Display;
static Display displays[SCREEN_LIMIT];
static BOOL displayReady;
static int screenMode, displayCount, illumination = 3;
static HMONITOR lastFocus;
static HMONITOR primaryMonitor(void) { return MonitorFromPoint((POINT){0, 0}, MONITOR_DEFAULTTOPRIMARY); }
static HMONITOR focusMonitor(void) {
    if (!screenMode)
        return primaryMonitor();
    return MonitorFromWindow(panel, MONITOR_DEFAULTTONEAREST);
}
static BOOL workArea(HMONITOR monitor, RECT *out) {
    MONITORINFO mi = {.cbSize = sizeof(mi)};
    if (!GetMonitorInfoW(monitor, &mi))
        return FALSE;
    *out = mi.rcWork;
    return TRUE;
}
static UINT monitorDpi(HMONITOR h) {
    typedef HRESULT(WINAPI * GetEffectiveDpi)(HMONITOR, int, UINT *, UINT *);
    static GetEffectiveDpi query;
    static BOOL initialized;
    if (!initialized) {
        HMODULE lib = LoadLibraryExW(L"shcore.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (lib)
            query = (GetEffectiveDpi)GetProcAddress(lib, "GetDpiForMonitor");
        initialized = TRUE;
    }
    UINT dx = 0, dy = 0;
    return query && SUCCEEDED(query(h, 0, &dx, &dy)) && dx ? dx : GetDpiForSystem();
}
static BOOL fullOn(HMONITOR monitor) {
    HWND f = GetForegroundWindow();
    if (!f || f == panel || f == GetDesktopWindow() || f == GetShellWindow())
        return FALSE;
    wchar_t cls[64] = {0};
    GetClassNameW(f, cls, 64);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Shell_TrayWnd"))
        return FALSE;
    RECT r;
    if (FAILED(DwmGetWindowAttribute(f, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r))) && !GetWindowRect(f, &r))
        return FALSE;
    MONITORINFO mi = {.cbSize = sizeof(mi)};
    if (!GetMonitorInfoW(monitor, &mi))
        return FALSE;
    RECT b = mi.rcMonitor;
    return r.left <= b.left && r.top <= b.top && r.right >= b.right && r.bottom >= b.bottom;
}
static BOOL inFullScreen(void) { return fullOn(focusMonitor()); }
static BOOL CALLBACK scan(HWND hwnd, LPARAM param) {
    Display *d = (Display *)param;
    if (hwnd == d->layer || hwnd == d->margins[0].hwnd || hwnd == d->margins[1].hwnd ||
        !IsWindowVisible(hwnd) || IsIconic(hwnd))
        return TRUE;
    DWORD ex = (DWORD)GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if (ex & (WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT))
        return TRUE;
    if (!(GetWindowLongPtrW(hwnd, GWL_STYLE) & WS_CAPTION) && hwnd != panel &&
        GetWindow(hwnd, GW_OWNER) != NULL)
        return TRUE;
    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked)
        return TRUE;
    wchar_t cls[72] = {0};
    GetClassNameW(hwnd, cls, 72);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Shell_TrayWnd") ||
        !wcscmp(cls, L"Shell_SecondaryTrayWnd"))
        return TRUE;
    RECT r;
    if (FAILED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r))) &&
        !GetWindowRect(hwnd, &r))
        return TRUE;
    if (r.right - r.left < 65 || r.bottom - r.top < 35 || r.right <= d->desktop.left ||
        r.left >= d->desktop.right || r.bottom <= d->desktop.top || r.top >= d->desktop.bottom)
        return TRUE;
    // Ignore our own panel when checking whether the first work window fills the screen.
    BOOL front =
        !d->field.count || (d->field.count == 1 && d->field.edges[0].seed == (unsigned)(UINT_PTR)panel);
    if (d->field.mode == 0 && front && hwnd != panel && r.left <= d->desktop.left + 1 &&
        r.top <= d->desktop.top + 1 && r.right >= d->desktop.right - 1 && r.bottom >= d->desktop.bottom - 1) {
        d->covered = TRUE;
        d->field.count = 0;
        return FALSE;
    }
    d->field.edges[d->field.count++] =
        (Edge){r.left - d->desktop.left, r.top - d->desktop.top, r.right - d->desktop.left,
               r.bottom - d->desktop.top, (unsigned)(UINT_PTR)hwnd};
    return d->field.count < MAX_EDGES;
}
static void hideMargins(Display *d) {
    for (int i = 0; i < 2; i++)
        if (d->margins[i].hwnd && IsWindowVisible(d->margins[i].hwnd))
            ShowWindow(d->margins[i].hwnd, SW_HIDE);
}
static void releaseMargins(Display *d) {
    hideMargins(d);
    for (int i = 0; i < 2; i++) {
        Margin *m = d->margins + i;
        if (m->old && m->dc)
            SelectObject(m->dc, m->old);
        if (m->bmp)
            DeleteObject(m->bmp);
        if (m->dc)
            DeleteDC(m->dc);
        m->dc = NULL;
        m->bmp = NULL;
        m->old = NULL;
        m->field.pixels = NULL;
    }
}
static void prepareMargins(Display *d) {
    int width = min((int)(72 * d->field.scale), d->field.width / 9), height = d->work.top - d->desktop.top;
    if (width < 10 || height < 10 || height > 16384)
        return;
    for (int i = 0; i < 2; i++) {
        Margin *m = d->margins + i;
        Weather *s = &m->field;
        if (!m->hwnd)
            continue;
        s->width = width;
        s->height = height;
        s->scale = d->field.scale;
        s->side = i ? 1 : -1;
        BITMAPINFO info = {0};
        info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
        m->dc = CreateCompatibleDC(NULL);
        m->bmp = CreateDIBSection(m->dc, &info, DIB_RGB_COLORS, (void **)&s->pixels, NULL, 0);
        if (!m->dc || !m->bmp || !s->pixels) {
            releaseMargins(d);
            return;
        }
        m->old = SelectObject(m->dc, m->bmp);
        seedSnow(s);
    }
}
static void drawMargins(Display *d, float dt) {
    if (!d->field.compact || d->field.phase == 3) {
        hideMargins(d);
        return;
    }
    RECT r;
    BOOL mask = IsWindowVisible(panel) && !IsIconic(panel) && GetWindowRect(panel, &r);
    for (int i = 0; i < 2; i++) {
        Margin *m = d->margins + i;
        Weather *s = &m->field;
        if (!s->pixels || !m->hwnd)
            continue;
        POINT corner = {i ? d->desktop.right - s->width : d->desktop.left, d->desktop.top}, zero = {0};
        s->phase = d->field.phase;
        s->style = d->field.style;
        s->contrast = d->field.contrast;
        s->count = mask ? 1 : 0;
        if (mask)
            s->edges[0] =
                (Edge){r.left - corner.x, r.top - corner.y, r.right - corner.x, r.bottom - corner.y, 0};
        POINT cur;
        if (GetCursorPos(&cur))
            pointerAt(s, cur.x - corner.x, cur.y - corner.y, dt);
        s->elapsed = d->field.elapsed - dt;
        s->level = d->field.level;
        s->front = d->field.front;
        drawSnow(s, dt);
        SIZE area = {s->width, s->height};
        BLENDFUNCTION blend = {AC_SRC_OVER, 0, 225, AC_SRC_ALPHA};
        if (UpdateLayeredWindow(m->hwnd, NULL, &corner, &area, m->dc, &zero, 0, &blend, ULW_ALPHA) &&
            !IsWindowVisible(m->hwnd))
            SetWindowPos(m->hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
}
static void releaseSurface(Display *d) {
    releaseMargins(d);
    if (d->orig && d->memDC)
        SelectObject(d->memDC, d->orig);
    if (d->dib)
        DeleteObject(d->dib);
    if (d->memDC)
        DeleteDC(d->memDC);
    d->memDC = NULL;
    d->orig = NULL;
    d->dib = NULL;
    d->field.pixels = NULL;
}
static void clearLayer(Display *d) {
    if (d->layer)
        ShowWindow(d->layer, SW_HIDE);
    releaseSurface(d);
}
static void prepare(Display *d) {
    // Keep the frame timer alive across transitions between maximized and normal windows.
    releaseSurface(d);
    d->work = d->desktop;
    d->field.scale = (float)d->dpi / 96.f;
    d->field.compact = d->covered && d->field.mode == 0;
    d->strip = (d->field.mode == 1);
    if (d->strip || d->field.compact)
        d->work.top = max(d->work.top, d->work.bottom - (int)((d->strip ? 86 : 32) * d->field.scale));
    d->field.width = d->work.right - d->work.left;
    d->field.height = d->work.bottom - d->work.top;
    if (d->field.width < 10 || d->field.height < 10 || d->field.width > 16384 || d->field.height > 16384)
        return;
    BITMAPINFO bmi = {0};
    bmi.bmiHeader =
        (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), d->field.width, -d->field.height, 1, 32, BI_RGB};
    d->memDC = CreateCompatibleDC(NULL);
    d->dib = CreateDIBSection(d->memDC, &bmi, DIB_RGB_COLORS, (void **)&d->field.pixels, NULL, 0);
    if (!d->memDC || !d->dib || !d->field.pixels) {
        clearLayer(d);
        return;
    }
    d->orig = SelectObject(d->memDC, d->dib);
    seedSnow(&d->field);
    if (d->field.compact)
        prepareMargins(d);
    d->lastStep = GetTickCount64();
}
static UINT framePeriod(Display *d) {
    if (d->field.phase != 1)
        return 240;
    return (long long)d->field.width * d->field.height > 5000000 ? 80 : (d->field.compact ? 60 : 42);
}
static void drawDisplay(Display *d) {
    if (!d->layer)
        return;

    if (fullOn(d->monitor)) {
        hideMargins(d);
        if (IsWindowVisible(d->layer))
            ShowWindow(d->layer, SW_HIDE);
        d->lastStep = 0;
        d->scanTime = 0;
        return;
    }
    ULONGLONG tick = GetTickCount64();
    if (!d->scanTime || tick - d->scanTime >= ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) ? 40 : 95)) {
        d->field.count = 0;
        d->covered = FALSE;
        if (d->field.mode != 1)
            EnumWindows(scan, (LPARAM)d);
        d->scanTime = tick;
    }
    BOOL changed = !d->field.pixels || d->strip != (d->field.mode == 1) ||
                   d->field.compact != (d->covered && d->field.mode == 0);
    if (changed)
        prepare(d);
    if (!d->field.pixels)
        return;

    float dt = d->lastStep && tick > d->lastStep ? fminf((tick - d->lastStep) * .001f, .16f) : 0.f;
    d->lastStep = tick;
    POINT cur;
    if (GetCursorPos(&cur))
        pointerAt(&d->field, cur.x - d->work.left, cur.y - d->work.top, dt);
    drawSnow(&d->field, dt);
    drawMargins(d, dt);
    POINT dest = {d->work.left, d->work.top}, zero = {0};
    SIZE area = {d->field.width, d->field.height};
    BLENDFUNCTION mode = {AC_SRC_OVER, 0, d->field.compact ? 225 : 255, AC_SRC_ALPHA};
    if (UpdateLayeredWindow(d->layer, NULL, &dest, &area, d->memDC, &zero, 0, &mode, ULW_ALPHA) &&
        !IsWindowVisible(d->layer))
        SetWindowPos(d->layer, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

static void resetWeather(void) {
    for (int i = 0; i < displayCount; i++)
        resetDrifts(&displays[i].field);
}
static void closeDisplays(void) {
    KillTimer(panel, FRAME);
    for (int i = 0; i < displayCount; i++) {
        Display *d = &displays[i];
        clearLayer(d);
        if (d->layer)
            DestroyWindow(d->layer);
        for (int k = 0; k < 2; k++)
            if (d->margins[k].hwnd)
                DestroyWindow(d->margins[k].hwnd);
        memset(d, 0, sizeof(*d));
    }
    displayCount = 0;
}
static HWND makeSurface(const wchar_t *cls) {
    return CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
                               WS_EX_NOACTIVATE,
                           cls, L"", WS_POPUP, 0, 0, 1, 1, NULL, NULL, instance, NULL);
}
static BOOL CALLBACK addDisplay(HMONITOR h, HDC dc, LPRECT bounds, LPARAM param) {
    if (displayCount >= SCREEN_LIMIT)
        return FALSE;
    if (screenMode != 2 && h != lastFocus)
        return TRUE;
    MONITORINFO mi = {.cbSize = sizeof(mi)};
    if (!GetMonitorInfoW(h, &mi))
        return TRUE;
    Display *d = &displays[displayCount++];
    d->monitor = h;
    d->desktop = mi.rcWork;
    d->dpi = monitorDpi(h);
    d->layer = makeSurface(L"SnowPause.Weather.01");
    for (int k = 0; k < 2; k++)
        d->margins[k].hwnd = makeSurface(L"SnowPause.Margin.01");
    return TRUE;
}
static BOOL weatherActive(void) {
    return snow.phase && snow.phase != 4 && snow.mode != 3 && !locked &&
           !(snow.phase == 3 && snow.level < .001f);
}
static UINT activePeriod;
static void refresh(void) {
    if (!weatherActive()) {
        KillTimer(panel, FRAME);
        activePeriod = 0;
        for (int i = 0; i < displayCount; i++)
            clearLayer(&displays[i]);
        return;
    }
    UINT period = 250;
    long long pixels = 0;
    for (int i = 0; i < displayCount; i++) {
        Display *d = &displays[i];
        Weather *f = &d->field;
        f->phase = snow.phase;
        f->level = snow.level;
        f->mode = snow.mode;
        f->light = illumination;
        f->style = snow.style;
        f->contrast = snow.contrast;
        drawDisplay(d);
        if (IsWindowVisible(d->layer)) {
            period = min(period, framePeriod(d));
            pixels += (long long)f->width * f->height;
        }
    }
    if (pixels > 5000000)
        period = max(period, 80);
    if (period != activePeriod) {
        SetTimer(panel, FRAME, period, NULL);
        activePeriod = period;
    }
}
static int previousMode = -1;
static void schedule(void) {
    if (!displayReady)
        return;
    HMONITOR focus = focusMonitor();
    if (!displayCount || screenMode != previousMode || (screenMode == 1 && focus != lastFocus)) {
        closeDisplays();
        lastFocus = focus;
        previousMode = screenMode;
        EnumDisplayMonitors(NULL, NULL, addDisplay, 0);
        activePeriod = 0;
    }
    for (int i = 0; i < displayCount; i++)
        displays[i].scanTime = 0;
    refresh();
}
// A scale change can leave the pixel resolution unchanged. Avoid discarding
// another display's snow when only one DPI changed.
static BOOL syncDpi(void) {
    BOOL changed = FALSE;
    for (int i = 0; i < displayCount; i++) {
        Display *d = displays + i;
        UINT dpi = monitorDpi(d->monitor);
        if (dpi != d->dpi) {
            changed = TRUE;
            d->dpi = dpi;
            releaseSurface(d);
            d->scanTime = 0;
        }
    }
    if (changed)
        refresh();
    return changed;
}
