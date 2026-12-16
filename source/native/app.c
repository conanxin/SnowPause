// SnowPause 0.5.0 — Windows x64, native tray and transparent snow layer.
// The clock, sound, writing canvas and settings live in local SnowPause.html.
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <dwmapi.h>
#include <wtsapi32.h>
#include <stdio.h>
#include <wchar.h>
#include "WebView2.h"
#include "weather.h"

#define TRAY (WM_APP + 2)
#define DRAG (WM_APP + 3)
#define PANELSHOW (WM_APP + 4)
#define WEBFAIL (WM_APP + 5)
#define HEARTBEAT 30
#define FRAME 31
static HINSTANCE instance;
static HWND panel, layer;
// Two narrow surfaces keep the middle of a maximized document entirely clear.
typedef struct {
    HWND hwnd;
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ old;
    Weather field;
} Margin;
static Margin margins[2];
static Weather snow;
static NOTIFYICONDATAW tray;
static HDC memDC;
static HGDIOBJ orig;
static HBITMAP dib;
static RECT work, desktop, beforeWriting;
static BOOL covered, hinted;
static UINT restartMsg;
static BOOL hasTray, wide, locked, quitting, loaded, strip;
static int remaining;
static ULONGLONG lastStep, scanTime;
static ICoreWebView2Controller *control;
static ICoreWebView2 *web;
static wchar_t url[8192];
static EventRegistrationToken recvToken, navToken;
static const wchar_t *title = L"雪间 · SnowPause";

static BOOL inFullScreen(void) {
    HWND f = GetForegroundWindow();
    if (!f || f == panel || f == layer || f == GetDesktopWindow() || f == GetShellWindow())
        return FALSE;
    wchar_t cls[64] = {0};
    GetClassNameW(f, cls, 64);
    if (!wcscmp(cls, L"Progman") || !wcscmp(cls, L"WorkerW") || !wcscmp(cls, L"Shell_TrayWnd"))
        return FALSE;
    RECT r;
    if (FAILED(DwmGetWindowAttribute(f, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r))) && !GetWindowRect(f, &r))
        return FALSE;
    return r.left <= 0 && r.top <= 0 && r.right >= GetSystemMetrics(SM_CXSCREEN) &&
           r.bottom >= GetSystemMetrics(SM_CYSCREEN);
}
static BOOL CALLBACK scan(HWND hwnd, LPARAM param) {
    if (hwnd == layer || hwnd == margins[0].hwnd || hwnd == margins[1].hwnd || !IsWindowVisible(hwnd) ||
        IsIconic(hwnd))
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
    if (r.right - r.left < 65 || r.bottom - r.top < 35 || r.right <= desktop.left ||
        r.left >= desktop.right || r.bottom <= desktop.top || r.top >= desktop.bottom)
        return TRUE;
    // Ignore our own panel when checking whether the first work window fills the screen.
    BOOL front = !snow.count || (snow.count == 1 && snow.edges[0].seed == (unsigned)(UINT_PTR)panel);
    if (snow.mode == 0 && front && hwnd != panel && r.left <= desktop.left + 1 && r.top <= desktop.top + 1 &&
        r.right >= desktop.right - 1 && r.bottom >= desktop.bottom - 1) {
        covered = TRUE;
        snow.count = 0;
        return FALSE;
    }
    snow.edges[snow.count++] = (Edge){r.left - desktop.left, r.top - desktop.top, r.right - desktop.left,
                                      r.bottom - desktop.top, (unsigned)(UINT_PTR)hwnd};
    return snow.count < MAX_EDGES;
}
static void hideMargins(void) {
    for (int i = 0; i < 2; i++)
        if (margins[i].hwnd && IsWindowVisible(margins[i].hwnd))
            ShowWindow(margins[i].hwnd, SW_HIDE);
}
static void releaseMargins(void) {
    hideMargins();
    for (int i = 0; i < 2; i++) {
        Margin *m = margins + i;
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
static void prepareMargins(void) {
    int width = min((int)(72 * snow.scale), snow.width / 9), height = work.top - desktop.top;
    if (width < 10 || height < 10 || height > 16384)
        return;
    for (int i = 0; i < 2; i++) {
        Margin *m = margins + i;
        Weather *s = &m->field;
        if (!m->hwnd)
            continue;
        s->width = width;
        s->height = height;
        s->scale = snow.scale;
        s->side = i ? 1 : -1;
        BITMAPINFO info = {0};
        info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), width, -height, 1, 32, BI_RGB};
        m->dc = CreateCompatibleDC(NULL);
        m->bmp = CreateDIBSection(m->dc, &info, DIB_RGB_COLORS, (void **)&s->pixels, NULL, 0);
        if (!m->dc || !m->bmp || !s->pixels) {
            releaseMargins();
            return;
        }
        m->old = SelectObject(m->dc, m->bmp);
        seedSnow(s);
    }
}
static void drawMargins(float dt) {
    if (!snow.compact || snow.phase == 3) {
        hideMargins();
        return;
    }
    RECT r;
    BOOL mask = IsWindowVisible(panel) && !IsIconic(panel) && GetWindowRect(panel, &r);
    for (int i = 0; i < 2; i++) {
        Margin *m = margins + i;
        Weather *s = &m->field;
        if (!s->pixels || !m->hwnd)
            continue;
        POINT corner = {i ? desktop.right - s->width : desktop.left, desktop.top}, zero = {0};
        s->phase = snow.phase;
        s->style = snow.style;
        s->contrast = snow.contrast;
        s->count = mask ? 1 : 0;
        if (mask)
            s->edges[0] =
                (Edge){r.left - corner.x, r.top - corner.y, r.right - corner.x, r.bottom - corner.y, 0};
        POINT cur;
        if (GetCursorPos(&cur))
            pointerAt(s, cur.x - corner.x, cur.y - corner.y, dt);
        s->elapsed = snow.elapsed - dt;
        s->level = snow.level;
        s->front = snow.front;
        drawSnow(s, dt);
        SIZE area = {s->width, s->height};
        BLENDFUNCTION blend = {AC_SRC_OVER, 0, 225, AC_SRC_ALPHA};
        if (UpdateLayeredWindow(m->hwnd, NULL, &corner, &area, m->dc, &zero, 0, &blend, ULW_ALPHA) &&
            !IsWindowVisible(m->hwnd))
            SetWindowPos(m->hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                         SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
}
static void releaseSurface(void) {
    releaseMargins();
    if (orig && memDC)
        SelectObject(memDC, orig);
    if (dib)
        DeleteObject(dib);
    if (memDC)
        DeleteDC(memDC);
    memDC = NULL;
    orig = NULL;
    dib = NULL;
    snow.pixels = NULL;
}
static void clearLayer(void) {
    KillTimer(panel, FRAME);
    if (layer)
        ShowWindow(layer, SW_HIDE);
    releaseSurface();
}
static void prepare(void) {
    // Keep the frame timer alive across transitions between maximized and normal windows.
    releaseSurface();
    work = desktop;
    snow.scale = (float)GetDpiForSystem() / 96.f;
    snow.compact = covered && snow.mode == 0;
    strip = (snow.mode == 1);
    if (strip || snow.compact)
        work.top = max(work.top, work.bottom - (int)((strip ? 86 : 32) * snow.scale));
    snow.width = work.right - work.left;
    snow.height = work.bottom - work.top;
    if (snow.width < 10 || snow.height < 10 || snow.width > 16384 || snow.height > 16384)
        return;
    BITMAPINFO bmi = {0};
    bmi.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), snow.width, -snow.height, 1, 32, BI_RGB};
    memDC = CreateCompatibleDC(NULL);
    dib = CreateDIBSection(memDC, &bmi, DIB_RGB_COLORS, (void **)&snow.pixels, NULL, 0);
    if (!memDC || !dib || !snow.pixels) {
        clearLayer();
        return;
    }
    orig = SelectObject(memDC, dib);
    seedSnow(&snow);
    if (snow.compact)
        prepareMargins();
    lastStep = GetTickCount64();
}
static UINT framePeriod(void) {
    if (snow.phase != 1)
        return 240;
    return (long long)snow.width * snow.height > 5000000 ? 80 : (snow.compact ? 60 : 42);
}
static void refresh(void) {
    if (!layer)
        return;
    if (!snow.phase || snow.phase == 4 || snow.mode == 3 || locked ||
        (snow.phase == 3 && snow.level < .001f)) {
        clearLayer();
        return;
    }
    if (inFullScreen()) {
        hideMargins();
        if (IsWindowVisible(layer))
            ShowWindow(layer, SW_HIDE);
        SetTimer(panel, FRAME, 250, NULL);
        scanTime = 0;
        return;
    }
    ULONGLONG tick = GetTickCount64();
    if (!scanTime || tick - scanTime >= ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) ? 40 : 95)) {
        snow.count = 0;
        covered = FALSE;
        if (snow.mode != 1)
            EnumWindows(scan, 0);
        scanTime = tick;
    }
    BOOL changed = !snow.pixels || strip != (snow.mode == 1) || snow.compact != (covered && snow.mode == 0);
    if (changed)
        prepare();
    if (!snow.pixels)
        return;
    if (changed || !IsWindowVisible(layer))
        SetTimer(panel, FRAME, framePeriod(), NULL);
    float dt = tick > lastStep ? fminf((tick - lastStep) * .001f, .16f) : 0.f;
    lastStep = tick;
    POINT cur;
    if (GetCursorPos(&cur))
        pointerAt(&snow, cur.x - work.left, cur.y - work.top, dt);
    drawSnow(&snow, dt);
    drawMargins(dt);
    POINT dest = {work.left, work.top}, zero = {0};
    SIZE area = {snow.width, snow.height};
    BLENDFUNCTION mode = {AC_SRC_OVER, 0, snow.compact ? 225 : 255, AC_SRC_ALPHA};
    if (UpdateLayeredWindow(layer, NULL, &dest, &area, memDC, &zero, 0, &mode, ULW_ALPHA) &&
        !IsWindowVisible(layer))
        SetWindowPos(layer, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void schedule(void) {
    scanTime = 0;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &desktop, 0)) {
        clearLayer();
        return;
    }
    refresh();
    if (layer && IsWindowVisible(layer))
        SetTimer(panel, FRAME, framePeriod(), NULL);
}
static void syncBounds(void) {
    if (control) {
        RECT r;
        GetClientRect(panel, &r);
        ICoreWebView2Controller_put_Bounds(control, r);
        ICoreWebView2Controller_NotifyParentWindowPositionChanged(control);
    }
}
static void resizePanel(BOOL initial) {
    RECT r;
    GetWindowRect(panel, &r);
    UINT dpi = GetDpiForWindow(panel);
    if (!dpi)
        dpi = 96;
    MONITORINFO info = {0};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(MonitorFromWindow(panel, MONITOR_DEFAULTTONEAREST), &info);
    RECT a = info.rcWork;
    int width = min(a.right - a.left, MulDiv(wide ? 780 : 420, dpi, 96));
    int height = min(a.bottom - a.top, MulDiv(wide ? 759 : 556, dpi, 96));
    int x = initial ? a.right - width - 20 : (r.left + r.right - width) / 2;
    int y = initial ? a.bottom - height - 18 : (r.top + r.bottom - height) / 2;
    x = max(a.left, min(x, a.right - width));
    y = max(a.top, min(y, a.bottom - height));
    SetWindowPos(panel, NULL, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
    syncBounds();
}
static void showPanel(BOOL on) {
    if (!on && !hasTray) {
        ShowWindow(panel, SW_MINIMIZE);
        return;
    }
    if (control)
        ICoreWebView2Controller_put_IsVisible(control, on);
    ShowWindow(panel, on ? SW_RESTORE : SW_HIDE);
    if (on) {
        SetForegroundWindow(panel);
        syncBounds();
        if (control)
            ICoreWebView2Controller_MoveFocus(control, COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    }
}
static void post(LPCWSTR msg) {
    if (web && loaded)
        ICoreWebView2_PostWebMessageAsString(web, msg);
}
#include "buddy.h"
#include "scene.h"
static void trayIcon(BOOL init) {
    tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    LPCWSTR labels[] = {L"准备专注", L"专注中", L"暂停", L"休息", L"休息结束"};
    if (!snow.phase)
        lstrcpyW(tray.szTip, title);
    else
        swprintf(tray.szTip, 128, L"雪间 · %ls  %02d:%02d", labels[snow.phase], remaining / 60,
                 remaining % 60);
    if (init)
        hasTray = Shell_NotifyIconW(NIM_ADD, &tray);
    else if (hasTray)
        Shell_NotifyIconW(NIM_MODIFY, &tray);
}
static void inform(LPCWSTR msg) {
    if (!hasTray || locked || inFullScreen())
        return;
    tray.uFlags = NIF_INFO;
    tray.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
    lstrcpyW(tray.szInfoTitle, title);
    lstrcpynW(tray.szInfo, msg, 256);
    Shell_NotifyIconW(NIM_MODIFY, &tray);
}
static void menu(void) {
    POINT p;
    GetCursorPos(&p);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"打开雪间");
    AppendMenuW(m, MF_STRING, 2,
                !snow.phase       ? L"开始专注"
                : snow.phase == 1 ? L"暂停专注"
                : snow.phase == 2 ? L"继续专注"
                                  : L"结束休息");
    if (snow.phase)
        AppendMenuW(m, MF_STRING, 3, L"结束本轮");
    if (!snow.phase && !wide)
        AppendMenuW(m, MF_STRING, 6, L"试玩 15 秒");
    AppendMenuW(m, MF_STRING, 4, snow.mode == 3 ? L"显示雪景" : L"隐藏雪景");
    AppendMenuW(m, MF_STRING, 7, L"堆雪人…");
    AppendMenuW(m, MF_STRING, 8, tucked ? L"显示全部雪人" : L"收起全部雪人");
    AppendMenuW(m, MF_STRING, 9, L"冬日收藏…");
    AppendMenuW(m, MF_STRING, 10, L"专注日历…");
    AppendMenuW(m, MF_STRING, 11, L"布置冬景…");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 5, L"退出");
    SetForegroundWindow(panel);
    int id = TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, panel, NULL);
    DestroyMenu(m);
    PostMessageW(panel, WM_NULL, 0, 0);
    if (id == 1)
        showPanel(TRUE);
    if (id == 2)
        post(L"toggle");
    if (id == 3)
        post(L"stop");
    if (id == 4)
        post(L"hideSnow");
    if (id == 6)
        post(L"demo");
    if (id == 7) {
        showPanel(TRUE);
        post(L"sculpt");
    }
    if (id == 8)
        buddyAction(10, 0);
    if (id == 9) {
        showPanel(TRUE);
        post(L"winter");
    }
    if (id == 10 || id == 11) {
        showPanel(TRUE);
        post(id == 10 ? L"calendar" : L"scene");
    }
    if (id == 5)
        PostMessageW(panel, WM_CLOSE, 0, 0);
}
static void command(LPCWSTR msg) {
    int position, lights, rounds, zoom, motion;
    if (swscanf(msg, L"scene %d %d %d %d %d", &position, &lights, &rounds, &zoom, &motion) == 5) {
        if (position < 0 || position > 2 || rounds < 0 || rounds > 8 || zoom < 65 || zoom > 125)
            return;
        scenePosition = position;
        sceneLights = !!lights;
        sceneRounds = rounds;
        sceneZoom = zoom;
        lively = !!motion;
        scenePulse(1);
        lookAround();
        return;
    }
    int op, val;
    if (swscanf(msg, L"sculpt %d %d", &op, &val) == 2) {
        if (op >= 1 && op <= 12 && val >= -10 && val <= 10)
            buddyAction(op, val);
        return;
    }
    int ph, lev, sty, zone, left, contrast = 1;
    if (swscanf(msg, L"state %d %d %d %d %d %d", &ph, &lev, &sty, &zone, &left, &contrast) >= 5) {
        if (contrast < 0 || contrast > 2 || ph < 0 || ph > 4 || lev < 0 || lev > 10000 || sty < 0 ||
            sty > 4 || zone < 0 || zone > 3 || left < 0 || left > 7200)
            return;
        int prev = snow.phase, oldMode = snow.mode;
        if (ph == 1 && prev != 1 && prev != 2)
            resetDrifts(&snow);
        snow.contrast = contrast;
        snow.phase = ph;
        snow.level = lev * .0001f;
        snow.style = sty;
        snow.mode = zone;
        remaining = left;
        if (ph != prev || oldMode != zone || !lev)
            schedule();
        trayIcon(FALSE);
    } else if (!wcscmp(msg, L"ready")) {
        loaded = TRUE;
        buddyStatus();
        KillTimer(panel, 41);
    } else if (!wcscmp(msg, L"drag"))
        PostMessageW(panel, DRAG, 0, 0);
    else if (!wcscmp(msg, L"exit"))
        PostMessageW(panel, WM_CLOSE, 0, 0);
    else if (!wcscmp(msg, L"hide")) {
        showPanel(FALSE);
        if (hasTray && !hinted) {
            hinted = TRUE;
            inform(L"已收起到任务栏。点击右下角的向上箭头找到雪花，或再次打开雪间。");
        }
    } else if (!wcscmp(msg, L"show"))
        showPanel(TRUE);
    else if (!wcscmp(msg, L"rest"))
        inform(L"雪积满了。起来走走，喝口水吧。");
    else if (!wcscmp(msg, L"long"))
        inform(L"完成四轮，去放松一会儿吧。");
    else if (!wcscmp(msg, L"done"))
        inform(L"休息时间结束了。");
    else if (!wcscmp(msg, L"wide") || !wcscmp(msg, L"normal")) {
        BOOL next = !wcscmp(msg, L"wide");
        if (wide != next) {
            if (next)
                GetWindowRect(panel, &beforeWriting);
            wide = next;
            if (!wide && MonitorFromRect(&beforeWriting, MONITOR_DEFAULTTONULL)) {
                SetWindowPos(panel, NULL, beforeWriting.left, beforeWriting.top,
                             beforeWriting.right - beforeWriting.left,
                             beforeWriting.bottom - beforeWriting.top, SWP_NOZORDER | SWP_NOACTIVATE);
            }
            resizePanel(FALSE);
            redrawFamily();
            scenePulse(1);
        }
    }
}
// All callbacks have static process lifetime and run on the UI apartment.
#define CALLBACK_OBJECT(Name, Type)                                                                          \
    static HRESULT STDMETHODCALLTYPE Name##Query(Type *self, REFIID id, void **out) {                        \
        if (!out)                                                                                            \
            return E_POINTER;                                                                                \
        *out = NULL;                                                                                         \
        if (IsEqualIID(id, &IID_IUnknown) || IsEqualIID(id, &IID_##Type)) {                                  \
            *out = self;                                                                                     \
            return S_OK;                                                                                     \
        }                                                                                                    \
        return E_NOINTERFACE;                                                                                \
    }                                                                                                        \
    static ULONG STDMETHODCALLTYPE Name##Ref(Type *self) { return 2; }                                       \
    static ULONG STDMETHODCALLTYPE Name##Release(Type *self) { return 1; }                                   \
    static Type##Vtbl Name##Vtable = {Name##Query, Name##Ref, Name##Release, Name##Invoke};                  \
    static Type Name = {&Name##Vtable}

static HRESULT STDMETHODCALLTYPE msgInvoke(ICoreWebView2WebMessageReceivedEventHandler *self,
                                           ICoreWebView2 *sender,
                                           ICoreWebView2WebMessageReceivedEventArgs *args) {
    LPWSTR s = NULL;
    if (SUCCEEDED(ICoreWebView2WebMessageReceivedEventArgs_TryGetWebMessageAsString(args, &s)) && s) {
        command(s);
        CoTaskMemFree(s);
    }
    return S_OK;
}
CALLBACK_OBJECT(msg, ICoreWebView2WebMessageReceivedEventHandler);
static HRESULT STDMETHODCALLTYPE navInvoke(ICoreWebView2NavigationStartingEventHandler *self,
                                           ICoreWebView2 *sender,
                                           ICoreWebView2NavigationStartingEventArgs *args) {
    LPWSTR uri = NULL;
    if (SUCCEEDED(ICoreWebView2NavigationStartingEventArgs_get_Uri(args, &uri)) && uri) {
        if (_wcsnicmp(uri, L"file:", 5) && _wcsnicmp(uri, L"data:image/png", 14) &&
            _wcsnicmp(uri, L"blob:", 5) && wcscmp(uri, L"about:blank"))
            ICoreWebView2NavigationStartingEventArgs_put_Cancel(args, TRUE);
        CoTaskMemFree(uri);
    }
    return S_OK;
}
CALLBACK_OBJECT(nav, ICoreWebView2NavigationStartingEventHandler);
static HRESULT fail(void) {
    if (!quitting)
        PostMessageW(panel, WEBFAIL, 0, 0);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ctlInvoke(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self,
                                           HRESULT hr, ICoreWebView2Controller *c) {
    if (quitting)
        return S_OK;
    if (FAILED(hr) || !c)
        return fail();
    control = c;
    ICoreWebView2Controller_AddRef(c);
    if (FAILED(ICoreWebView2Controller_get_CoreWebView2(c, &web)) || !web)
        return fail();
    ICoreWebView2Settings *settings = NULL;
    if (SUCCEEDED(ICoreWebView2_get_Settings(web, &settings)) && settings) {
        ICoreWebView2Settings_put_IsWebMessageEnabled(settings, TRUE);
        ICoreWebView2Settings_put_AreDefaultContextMenusEnabled(settings, TRUE);
        ICoreWebView2Settings_put_IsZoomControlEnabled(settings, FALSE);
        ICoreWebView2Settings_put_IsStatusBarEnabled(settings, FALSE);
        ICoreWebView2Settings_Release(settings);
    }
    if (FAILED(ICoreWebView2_add_WebMessageReceived(web, &msg, &recvToken)))
        return fail();
    ICoreWebView2_add_NavigationStarting(web, &nav, &navToken);
    syncBounds();
    ICoreWebView2Controller_put_IsVisible(c, TRUE);
    if (FAILED(ICoreWebView2_Navigate(web, url)))
        return fail();
    return S_OK;
}
CALLBACK_OBJECT(ctl, ICoreWebView2CreateCoreWebView2ControllerCompletedHandler);
static HRESULT STDMETHODCALLTYPE envInvoke(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self,
                                           HRESULT hr, ICoreWebView2Environment *env) {
    if (quitting)
        return S_OK;
    if (FAILED(hr) || !env || FAILED(ICoreWebView2Environment_CreateCoreWebView2Controller(env, panel, &ctl)))
        return fail();
    return S_OK;
}
CALLBACK_OBJECT(env, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler);
static LRESULT CALLBACK layerProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND)
        return TRUE;
    return DefWindowProcW(w, m, a, b);
}
static LRESULT CALLBACK panelProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (restartMsg && m == restartMsg) {
        trayIcon(TRUE);
        if (!hasTray)
            showPanel(TRUE);
        return 0;
    }
    switch (m) {
    case WM_SIZE:
        syncBounds();
        return 0;
    case WM_MOVE:
        if (control)
            ICoreWebView2Controller_NotifyParentWindowPositionChanged(control);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(a) != WA_INACTIVE && control)
            ICoreWebView2Controller_MoveFocus(control, COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        break;
    case WM_DPICHANGED: {
        RECT *r = (RECT *)b;
        SetWindowPos(w, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        syncBounds();
        return 0;
    }
    case WM_DISPLAYCHANGE:
        if (layer) {
            clearLayer();
            schedule();
            resizePanel(TRUE);
            redrawFamily();
            scenePulse(1);
        }
        return 0;
    case WM_SETTINGCHANGE:
        if (a == SPI_SETWORKAREA && layer) {
            clearLayer();
            schedule();
            resizePanel(FALSE);
            redrawFamily();
            scenePulse(1);
        }
        break;
    case WM_TIMER:
        if (a == BUDDY_FRAME)
            buddyFrame();
        if (a == GAZE_FRAME)
            lookAround();
        if (a == HEARTBEAT) {
            buddyPulse();
            lookAround();
            scenePulse(0);
        }
        if (a == FRAME)
            refresh();
        if (a == HEARTBEAT && snow.phase && snow.phase != 2 && snow.phase != 4)
            post(L"pulse");
        if (a == 41 && !loaded)
            return fail();
        return 0;
    case WM_WTSSESSION_CHANGE:
        if (a == WTS_SESSION_LOCK) {
            locked = TRUE;
            buddyPulse();
            scenePulse(1);
            post(L"suspend");
            schedule();
        }
        if (a == WTS_SESSION_UNLOCK) {
            locked = FALSE;
            buddyPulse();
            scenePulse(1);
            schedule();
        }
        return 0;
    case WM_POWERBROADCAST:
        if (a == PBT_APMSUSPEND)
            post(L"suspend");
        return TRUE;
    case TRAY:
        if (b == WM_LBUTTONUP || b == NIN_BALLOONUSERCLICK)
            showPanel(TRUE);
        if (b == WM_RBUTTONUP)
            menu();
        return 0;
    case PANELSHOW:
        showPanel(TRUE);
        return 0;
    case DRAG:
        ReleaseCapture();
        SendMessageW(w, WM_NCLBUTTONDOWN, HTCAPTION, GetMessagePos());
        return 0;
    case WEBFAIL:
        KillTimer(w, 41);
        MessageBoxW(w,
                    L"无法打开计时面板。请确认已完整解压文件夹，并安装了 Microsoft Edge WebView2 "
                    L"运行时。可以先用浏览器打开同目录的 SnowPause.html。",
                    title, MB_OK | MB_ICONINFORMATION);
        DestroyWindow(w);
        return 0;
    case WM_CLOSE:
        DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        quitting = TRUE;
        KillTimer(w, BUDDY_FRAME);
        KillTimer(w, GAZE_FRAME);
        closeFamily();
        releaseScene();
        if (scenery)
            DestroyWindow(scenery);
        WTSUnRegisterSessionNotification(w);
        if (hasTray)
            Shell_NotifyIconW(NIM_DELETE, &tray);
        clearLayer();
        if (layer)
            DestroyWindow(layer);
        for (int i = 0; i < 2; i++)
            if (margins[i].hwnd)
                DestroyWindow(margins[i].hwnd);
        if (web) {
            ICoreWebView2_remove_WebMessageReceived(web, recvToken);
            ICoreWebView2_remove_NavigationStarting(web, navToken);
        }
        if (control)
            ICoreWebView2Controller_Close(control);
        if (web)
            ICoreWebView2_Release(web);
        if (control)
            ICoreWebView2Controller_Release(control);
        web = NULL;
        control = NULL;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
typedef HRESULT(STDAPICALLTYPE *CreateEnv)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *,
                                           ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
int WINAPI wWinMain(HINSTANCE app, HINSTANCE prev, LPWSTR cmd, int show) {
    instance = app;
    HANDLE singleton = CreateMutexW(NULL, FALSE, L"Local\\SnowPause.Desktop.01");
    if (singleton && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"SnowPause.Main.01", NULL);
        if (existing)
            PostMessageW(existing, PANELSHOW, 0, 0);
        CloseHandle(singleton);
        return 0;
    }
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED)))
        return 1;
    srand(GetTickCount());
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = panelProc;
    wc.hInstance = app;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"SnowPause.Main.01";
    wc.hIcon = LoadIconW(app, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    panel = CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, title,
                            WS_POPUP | WS_CLIPCHILDREN | WS_MINIMIZEBOX | WS_SYSMENU, 0, 0, 420, 556, NULL,
                            NULL, app, NULL);
    if (!panel)
        return 2;
    wc.lpfnWndProc = layerProc;
    wc.lpszClassName = L"SnowPause.Weather.01";
    wc.hbrBackground = NULL;
    RegisterClassW(&wc);
    layer = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
                                WS_EX_NOACTIVATE,
                            wc.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, NULL, NULL, app, NULL);
    wc.lpszClassName = L"SnowPause.Margin.01";
    RegisterClassW(&wc);
    for (int i = 0; i < 2; i++)
        margins[i].hwnd = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST |
                                              WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                          wc.lpszClassName, L"", WS_POPUP, 0, 0, 1, 1, NULL, NULL, app, NULL);
    int corner = 2;
    DwmSetWindowAttribute(panel, 33, &corner, sizeof(corner));
    resizePanel(TRUE);
    tray.cbSize = sizeof(tray);
    tray.hWnd = panel;
    tray.uID = 1;
    tray.uCallbackMessage = TRAY;
    tray.hIcon = (HICON)LoadImageW(app, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                   GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    restartMsg = RegisterWindowMessageW(L"TaskbarCreated");
    trayIcon(TRUE);
    WTSRegisterSessionNotification(panel, NOTIFY_FOR_THIS_SESSION);
    ShowWindow(panel, SW_SHOWNORMAL);
    UpdateWindow(panel);
    wchar_t path[4096] = {0}, dll[4096] = {0}, data[4096] = {0};
    DWORD len = GetModuleFileNameW(NULL, path, 4000), n = 8192;
    if (!len || len >= 4000 || !wcsrchr(path, L'\\'))
        return 3;
    *(wcsrchr(path, L'\\') + 1) = 0;
    wcscpy(dll, path);
    wcscat(dll, L"WebView2Loader.dll");
    wcscat(path, L"SnowPause.html");
    HMODULE library = LoadLibraryW(dll);
    CreateEnv create =
        library ? (CreateEnv)(void *)GetProcAddress(library, "CreateCoreWebView2EnvironmentWithOptions")
                : NULL;
    DWORD envLen = GetEnvironmentVariableW(L"LOCALAPPDATA", data, 3980);
    SetTimer(panel, HEARTBEAT, 1000, NULL);
    SetTimer(panel, 41, 30000, NULL);
    if (!create || !envLen || envLen >= 3980 || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES ||
        FAILED(UrlCreateFromPathW(path, url, &n, 0)))
        fail();
    else {
        wcscat(data, L"\\SnowPause");
        CreateDirectoryW(data, NULL);
        initBuddy(data);
        makeScene();
        wcscat(data, L"\\WebView");
        if (FAILED(create(NULL, data, NULL, &env)))
            fail();
    }
    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    CoUninitialize();
    if (singleton)
        CloseHandle(singleton);
    return 0;
}
