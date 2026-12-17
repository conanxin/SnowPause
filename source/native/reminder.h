// Native deadline and in-app card. WebView owns the session and its history.
// Either clock may finish first. Only the first completion delivers the alert.
#pragma once
#define ALARM_TIMER 83
#define CARD_TIMER 84
#define CARD_W 376
#define CARD_H 148
enum { SHORT_BREAK = 1, LONG_BREAK, BREAK_OVER, AUTO_NEXT, SAMPLE };
static struct {
    HWND window;
    ULONGLONG due;
    int kind, minutes, delivered;
    int card, sound, volume, shown, pending, cardMinutes;
    int audioOK;
} reminder = {.card = 1, .sound = 1, .volume = 70};

// One nonblocking, local PCM chime. Keep both buffers alive during playback.
typedef BOOL(WINAPI *PlayMemory)(LPCWSTR, HMODULE, DWORD);
static int snowChime(int ending, int volume) {
    enum { RATE = 24000, COUNT = RATE * 3 };
    static unsigned char waves[2][44 + COUNT * 2];
    static int slot;
    static PlayMemory play;
    if (!play) {
        HMODULE dll = LoadLibraryExW(L"winmm.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (dll)
            play = (PlayMemory)GetProcAddress(dll, "PlaySoundW");
    }
    if (!play)
        return 0;
    unsigned char *wav = waves[slot ^= 1];
    unsigned header[] = {0x46464952, 36 + COUNT * 2, 0x45564157, 0x20746d66, 16,       0x10001,
                         RATE,       RATE * 2,       0x100002,   0x61746164, COUNT * 2};
    memcpy(wav, header, sizeof(header));
    const float tones[3] = {659.255f, 830.609f, 987.767f};
    for (int i = 0; i < COUNT; i++) {
        float value = 0;
        for (int j = 0; j < 3; j++) {
            float t = (float)i / RATE - j * .36f;
            if (t < 0)
                continue;
            float phase = t * 6.2831853f * tones[ending ? 2 - j : j];
            float envelope = fminf(1.f, t * 65) * expf(-2.4f * t) * fminf(1.f, (COUNT - i) / 960.f);
            value += envelope * (sinf(phase) + .19f * sinf(phase * 2.002f) + .075f * sinf(phase * 3.01f));
        }
        int16_t sample = (int16_t)(value * 146.f * volume);
        memcpy(wav + 44 + 2 * i, &sample, 2);
    }
    // SND_MEMORY | SND_ASYNC | SND_NODEFAULT
    return play((LPCWSTR)wav, NULL, 0x0007) != 0;
}
static void dismissCard(void) {
    reminder.pending = reminder.shown = 0;
    KillTimer(panel, CARD_TIMER);
    if (reminder.window)
        ShowWindow(reminder.window, SW_HIDE);
}
static void cardText(HDC dc, int width, LPCWSTR text, int x, int y, int height, int weight, COLORREF color) {
    HFONT font = CreateFontW(-MulDiv(height, width, CARD_W), 0, 0, 0, weight, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH, L"Microsoft YaHei UI");
    HGDIOBJ old = SelectObject(dc, font);
    SetTextColor(dc, color);
    TextOutW(dc, MulDiv(x, width, CARD_W), MulDiv(y, width, CARD_W), text, lstrlenW(text));
    SelectObject(dc, old);
    DeleteObject(font);
}
static void paintReminder(HWND w) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w, &ps);
    RECT r;
    GetClientRect(w, &r);
    int width = r.right;
    int kind = reminder.shown;
    int ending = kind == BREAK_OVER || kind == AUTO_NEXT;
    // A dark winter sky with a small village on the right.
    int n = MulDiv(180, width, CARD_W), h = n / 2;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP buffer = CreateCompatibleBitmap(dc, width, r.bottom);
    HGDIOBJ old = SelectObject(mem, buffer);
    SetBkMode(mem, TRANSPARENT);
    for (int i = 0; i < r.bottom; i++) {
        float p = (float)i / r.bottom;
        COLORREF color =
            ending ? RGB(18 + 9 * p, 48 + 38 * p, 66 + 36 * p) : RGB(17 + 18 * p, 37 + 34 * p, 74 + 45 * p);
        RECT row = {0, i, width, i + 1};
        SetDCBrushColor(mem, color);
        FillRect(mem, &row, (HBRUSH)GetStockObject(DC_BRUSH));
    }
    if (n > 1) {
        Art picture = {.px = calloc((size_t)n * n, 4), .size = n, .scale = n / 352.f};
        if (picture.px) {
            renderVillage(&picture, 1, 0, 2);
            paintSky(&picture, 3);
            BITMAPINFO bi = {0};
            bi.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), n, -h, 1, 32, BI_RGB};
            int y0 = r.bottom - h - width / 40;
            for (int y = 0; y < h; y++) {
                float p = (float)(y + y0) / r.bottom;
                unsigned bg = ending ? RGB(66 + 36 * p, 48 + 38 * p, 18 + 9 * p)
                                     : RGB(74 + 45 * p, 37 + 34 * p, 17 + 18 * p);
                for (int x = 0; x < n; x++) {
                    uint32_t *v = &picture.px[y * n + x];
                    int inv = 255 - (*v >> 24);
                    for (int a = 0; a < 24; a += 8)
                        *v += ((((bg >> a) & 255) * inv + 127) / 255) << a;
                }
            }
            SetDIBitsToDevice(mem, width - n, y0, n, h, 0, 0, 0, h, picture.px, &bi, DIB_RGB_COLORS);
            free(picture.px);
        }
    }
    LPCWSTR captions[] = {L"", L"专注完成", L"四轮专注完成", L"休息结束", L"新一轮已开始", L"到点提醒测试"};
    wchar_t detail[80];
    if (kind == SAMPLE)
        lstrcpyW(detail, reminder.sound
                             ? (reminder.audioOK ? L"请确认能听到三声轻铃" : L"声音失败，请检查输出设备")
                             : L"轻铃已关闭，仅显示提醒");
    else if (ending)
        lstrcpyW(detail, kind == AUTO_NEXT ? L"继续保持专注吧" : L"准备好再开始下一轮");
    else if (reminder.cardMinutes)
        swprintf(detail, 80, kind == LONG_BREAK ? L"长休息 %d 分钟，放松一下" : L"休息 %d 分钟，起来走走吧",
                 reminder.cardMinutes);
    else
        lstrcpyW(detail, L"试玩休息 30 秒");
    cardText(mem, width, L"雪间   SnowPause", 20, 13, 13, 600, RGB(180, 220, 247));
    cardText(mem, width, captions[kind], 19, 37, 24, 700, RGB(255, 255, 255));
    cardText(mem, width, detail, 20, 74, 14, 400, RGB(229, 242, 255));
    cardText(mem, width, L"打开雪间  ›", 20, 111, 14, 600, RGB(165, 247, 223));
    cardText(mem, width, L"知道了", 116, 111, 14, 500, RGB(230, 241, 255));
    cardText(mem, width, L"×", CARD_W - 32, 7, 21, 400, RGB(228, 241, 255));
    BitBlt(dc, 0, 0, width, r.bottom, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(buffer);
    DeleteDC(mem);
    EndPaint(w, &ps);
}
static LRESULT CALLBACK reminderProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_PAINT) {
        paintReminder(w);
        return 0;
    }
    if (m == WM_ERASEBKGND)
        return 1;
    if (m == WM_LBUTTONUP || m == WM_CLOSE) {
        RECT box;
        GetClientRect(w, &box);
        int x = MulDiv(LOWORD(b), CARD_W, box.right), y = MulDiv(HIWORD(b), CARD_H, box.bottom);
        dismissCard();
        if (m == WM_LBUTTONUP && !(x > 329 && y < 43) && !(x >= 100 && y >= 101))
            showPanel(TRUE);
        return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
static void presentCard(void) {
    if (!reminder.pending || locked || inFullScreen())
        return;
    int kind = reminder.pending;
    HMONITOR mon = focusMonitor();
    RECT area;
    if (!workArea(mon, &area))
        return;
    if (!reminder.window) {
        WNDCLASSW wc = {.lpfnWndProc = reminderProc,
                        .hInstance = instance,
                        .lpszClassName = L"SnowPause.Reminder.01",
                        .hCursor = LoadCursorW(NULL, IDC_HAND)};
        RegisterClassW(&wc);
        reminder.window =
            CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, wc.lpszClassName,
                            L"雪间 · 到点提醒", WS_POPUP, 0, 0, 1, 1, NULL, NULL, instance, NULL);
    }
    if (!reminder.window) {
        reminder.pending = 0;
        inform(kind == BREAK_OVER || kind == AUTO_NEXT ? L"休息结束了。" : L"专注已完成，休息一下吧。");
        return;
    }
    int pad = MulDiv(14, monitorDpi(mon), 96);
    int width = min(area.right - area.left - 2 * pad, MulDiv(CARD_W, monitorDpi(mon), 96));
    if (width < 128)
        return;
    int height = MulDiv(CARD_H, width, CARD_W);
    int x = area.right - pad - width, y = area.bottom - pad - height;
    RECT box, overlap, candidate = {x, y, x + width, y + height};
    if (IsWindowVisible(panel) && !IsIconic(panel) && GetWindowRect(panel, &box) &&
        IntersectRect(&overlap, &candidate, &box))
        y = area.top + pad;
    reminder.shown = kind;
    reminder.pending = 0;
    SetWindowRgn(reminder.window, CreateRoundRectRgn(0, 0, width + 1, height + 1, 2 * pad, 2 * pad), FALSE);
    SetWindowPos(reminder.window, HWND_TOPMOST, x, y, width, height, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    InvalidateRect(reminder.window, NULL, FALSE);
    UpdateWindow(reminder.window);
    if (kind == SAMPLE || reminder.card == 2)
        SetTimer(panel, CARD_TIMER, kind == SAMPLE ? 8000 : 15000, NULL);
}
static void deliverReminder(int kind, int minutes) {
    dismissCard();
    reminder.audioOK = 0;
    if (reminder.sound && !locked) {
        reminder.audioOK = snowChime(kind == BREAK_OVER || kind == AUTO_NEXT, reminder.volume);
        if (!reminder.audioOK)
            MessageBeep(MB_ICONINFORMATION);
    }
    if (reminder.card || kind == SAMPLE) {
        reminder.cardMinutes = minutes;
        reminder.pending = kind;
        presentCard();
    }
}
static void fireAlarm(void) {
    if (!reminder.kind || reminder.delivered)
        return;
    reminder.delivered = 1;
    KillTimer(panel, ALARM_TIMER);
    deliverReminder(reminder.kind, reminder.minutes);
}
static void checkAlarm(void) {
    if (reminder.kind && !reminder.delivered && GetTickCount64() >= reminder.due) {
        fireAlarm();
        post(L"pulse");
    }
}
static int reminderCommand(LPCWSTR msg) {
    int kind, ms, minutes;
    if (swscanf(msg, L"alerts %d %d %d", &kind, &ms, &minutes) == 3) {
        if (kind >= 0 && kind <= 2 && ms >= 0 && ms <= 1 && minutes >= 1 && minutes <= 100) {
            reminder.card = kind;
            reminder.sound = ms;
            reminder.volume = minutes;
            if (!kind)
                dismissCard();
        }
        return 1;
    }
    if (swscanf(msg, L"deadline %d %d %d", &kind, &ms, &minutes) == 3) {
        if (kind < 0 || kind > 4 || ms < 0 || ms > 7200000 || minutes < 0 || minutes > 60)
            return 1;
        KillTimer(panel, ALARM_TIMER);
        reminder.kind = kind;
        reminder.minutes = minutes;
        reminder.delivered = 0;
        reminder.due = GetTickCount64() + ms;
        if (kind)
            SetTimer(panel, ALARM_TIMER, max(1, ms), NULL);
        return 1;
    }
    if (!wcscmp(msg, L"tryAlert")) {
        deliverReminder(SAMPLE, 0);
        return 1;
    }
    if (!wcscmp(msg, L"clearAlert")) {
        dismissCard();
        return 1;
    }
    if (!wcscmp(msg, L"rest") || !wcscmp(msg, L"long") || !wcscmp(msg, L"done")) {
        // Ignore stale signals from a previous phase.
        if (reminder.kind && ((!wcscmp(msg, L"done")) == (reminder.kind >= BREAK_OVER)))
            fireAlarm();
        return 1;
    }
    return 0;
}
