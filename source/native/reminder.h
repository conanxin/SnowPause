// Native deadline and in-app card. WebView owns the session and its history.
// Either clock may finish first. Only the first completion delivers the alert.
#pragma once
#define ALARM_TIMER 83
#define CARD_TIMER 84
#define CARD_W 396
#define CARD_H 162
enum { SHORT_BREAK = 1, LONG_BREAK, BREAK_OVER, AUTO_NEXT, SAMPLE, MORE_BREAK, STARTED };
static struct {
    HWND window;
    ULONGLONG due;
    int kind, minutes, delivered;
    int card, sound, volume, shown, pending, cardMinutes;
    int audioOK, demo, canAdd, hover, pressed, repeat;
    ULONGLONG repeatAt, nextAdd;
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
    reminder.repeatAt = 0;
    reminder.pressed = reminder.hover = 0;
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
enum { OPEN_PANEL = 1, ACK, TRAIL, EXTEND, NEXT, SNOOZE };
typedef struct {
    int x, w, id;
    LPCWSTR label;
} CardAction;
static int restNotice(int kind) { return kind == SHORT_BREAK || kind == LONG_BREAK || kind == MORE_BREAK; }
// Paint and hit test the same logical rectangles at every monitor scale.
// A stale card cannot issue a command against a different phase.
static int actionsFor(int kind, CardAction *a) {
    int n = 0;
    if (!wide && restNotice(kind) && snow.phase == 3) {
        a[n++] = (CardAction){18, 96, TRAIL, L"森林漫游"};
        if (reminder.canAdd)
            a[n++] = (CardAction){120, 92, EXTEND, L"多休 2 分"};
    } else if (!wide && kind == BREAK_OVER && !snow.phase) {
        a[n++] = (CardAction){18, 96, NEXT, reminder.demo ? L"再试玩" : L"开始下一轮"};
        a[n++] = (CardAction){120, 92, SNOOZE, L"再休 2 分"};
    }
    int x = n == 2 ? 218 : n == 1 ? 120 : 18;
    a[n++] = (CardAction){x, 86, OPEN_PANEL, L"打开雪间"};
    a[n++] = (CardAction){x + 92, 68, ACK, L"知道了"};
    return n;
}
static int hitCard(int x, int y) {
    if (x >= CARD_W - 42 && y < 40)
        return ACK;
    if (y < 103)
        return OPEN_PANEL;
    CardAction a[4];
    int count = actionsFor(reminder.shown, a);
    for (int i = 0; i < count; i++)
        if (y >= 108 && y < 146 && x >= a[i].x && x < a[i].x + a[i].w)
            return a[i].id;
    return 0;
}
static void cardButtons(HDC dc, int width, int kind) {
    CardAction a[4];
    int count = actionsFor(kind, a);
    int top = MulDiv(109, width, CARD_W), bottom = MulDiv(145, width, CARD_W);
    int r = MulDiv(18, width, CARD_W);
    HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(DC_BRUSH));
    for (int i = 0; i < count; i++) {
        int x = MulDiv(a[i].x, width, CARD_W), end = MulDiv(a[i].x + a[i].w, width, CARD_W);
        int active = reminder.hover == a[i].id;
        SetDCBrushColor(dc, i == 0   ? (active ? RGB(210, 255, 247) : RGB(155, 237, 224))
                            : active ? RGB(66, 114, 152)
                                     : RGB(42, 80, 115));
        RoundRect(dc, x, top, end, bottom, r, r);
        int offset = (a[i].w - lstrlenW(a[i].label) * 14) / 2;
        cardText(dc, width, a[i].label, a[i].x + offset, 117, 14, 600,
                 i ? RGB(242, 249, 255) : RGB(16, 58, 75));
    }
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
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
    int n = MulDiv(166, width, CARD_W), h = n / 2;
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
            int y0 = MulDiv(21, width, CARD_W);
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
    LPCWSTR captions[] = {L"",         L"专注完成",     L"四轮专注完成",
                          L"休息结束", L"新一轮已开始", L"到点提醒测试",
                          L"继续休息", L"新一轮已开始"};
    wchar_t detail[80];
    if (kind == SAMPLE)
        lstrcpyW(detail, reminder.sound
                             ? (reminder.audioOK ? L"请确认能听到三声轻铃" : L"声音失败，请检查输出设备")
                             : L"轻铃已关闭，仅显示提醒");
    else if (kind == STARTED)
        lstrcpyW(detail, reminder.demo ? L"试玩 15 秒，不计入统计" : L"已开始计时，收进托盘也会提醒");
    else if (kind == BREAK_OVER && wide)
        lstrcpyW(detail, L"写完贺卡再出发吧");
    else if (kind == BREAK_OVER && reminder.demo)
        lstrcpyW(detail, L"试玩结束，未计入统计");
    else if (restNotice(kind) && snow.phase == 3)
        swprintf(detail, 80, L"%ls还剩  %02d:%02d",
                 reminder.demo        ? L"试玩休息"
                 : kind == LONG_BREAK ? L"长休息"
                                      : L"休息",
                 remaining / 60, remaining % 60);
    else if (ending)
        lstrcpyW(detail, kind == AUTO_NEXT ? L"继续保持专注吧" : L"准备好再开始下一轮");
    else if (reminder.cardMinutes)
        swprintf(detail, 80, kind == LONG_BREAK ? L"长休息 %d 分钟，放松一下" : L"休息 %d 分钟，起来走走吧",
                 reminder.cardMinutes);
    else
        lstrcpyW(detail, L"试玩休息 30 秒");
    cardText(mem, width, L"雪间   SnowPause", 20, 13, 13, 600, RGB(180, 220, 247));
    cardText(mem, width, kind == STARTED && reminder.demo ? L"试玩已开始" : captions[kind], 19, 37, 24, 700,
             RGB(255, 255, 255));
    cardText(mem, width, detail, 20, 74, 14, 400, RGB(229, 242, 255));
    cardButtons(mem, width, kind);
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
    if (m == WM_CLOSE) {
        dismissCard();
        return 0;
    }
    if (m == WM_MOUSELEAVE) {
        reminder.hover = 0;
        InvalidateRect(w, NULL, FALSE);
        return 0;
    }
    if (m == WM_MOUSEMOVE || m == WM_LBUTTONDOWN || m == WM_LBUTTONUP) {
        RECT box;
        GetClientRect(w, &box);
        if (!box.right || !reminder.shown)
            return 0;
        int id = hitCard(MulDiv((short)LOWORD(b), CARD_W, box.right),
                         MulDiv((short)HIWORD(b), CARD_H, box.bottom));
        if (m == WM_MOUSEMOVE) {
            if (id != reminder.hover) {
                reminder.hover = id;
                TRACKMOUSEEVENT ev = {sizeof(ev), TME_LEAVE, w, 0};
                TrackMouseEvent(&ev);
                InvalidateRect(w, NULL, FALSE);
            }
            return 0;
        }
        if (m == WM_LBUTTONDOWN) {
            reminder.pressed = id;
            return 0;
        }
        int pressed = reminder.pressed;
        reminder.pressed = 0;
        if (!id || id != pressed || locked)
            return 0;
        reminder.repeatAt = 0;
        if (id == EXTEND || id == SNOOZE) {
            ULONGLONG now = GetTickCount64();
            if (now >= reminder.nextAdd) {
                reminder.nextAdd = now + 750;
                post(id == EXTEND ? L"cardAdd" : L"cardSnooze");
            }
            return 0;
        }
        dismissCard();
        if (id == TRAIL) {
            if (park.game.mode != WALK)
                startMatch(WALK);
            if (park.game.mode != WALK) {
                showPanel(TRUE);
                post(L"park");
            }
        } else if (id == NEXT)
            post(L"cardStart");
        else if (id == OPEN_PANEL)
            showPanel(TRUE);
        return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
// Reopening from the tray can place the panel under an existing card.
// Moving it must not extend its lifetime or re-arm the second chime.
static void avoidPanel(void) {
    RECT box, card, area, cross;
    if (!reminder.shown || !IsWindowVisible(panel) || IsIconic(panel) || !GetWindowRect(panel, &box) ||
        !GetWindowRect(reminder.window, &card) || !IntersectRect(&cross, &card, &box))
        return;
    HMONITOR mon = MonitorFromWindow(reminder.window, MONITOR_DEFAULTTONEAREST);
    if (!workArea(mon, &area))
        return;
    int gap = MulDiv(14, monitorDpi(mon), 96);
    int x = area.right - gap - (card.right - card.left), y = area.top + gap;
    if (y + card.bottom - card.top > box.top) {
        if (box.bottom + gap + card.bottom - card.top <= area.bottom)
            y = box.bottom + gap;
        else if (x < box.right)
            x = area.left + gap;
    }
    SetWindowPos(reminder.window, HWND_TOPMOST, x, y, 0, 0, SWP_NOACTIVATE | SWP_NOSIZE);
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
    avoidPanel();
    UpdateWindow(reminder.window);
    if (kind == SAMPLE || kind == STARTED || reminder.card == 2)
        SetTimer(panel, CARD_TIMER, kind == STARTED ? 3000 : kind == SAMPLE ? 8000 : 15000, NULL);
    else if (reminder.sound && reminder.repeat &&
             (kind == SHORT_BREAK || kind == LONG_BREAK || kind == BREAK_OVER))
        reminder.repeatAt = GetTickCount64() + 30000;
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
static void repeatOnce(ULONGLONG now) {
    if (!reminder.repeatAt || now < reminder.repeatAt)
        return;
    reminder.repeatAt = 0;
    if (restNotice(reminder.shown) && snow.phase == 3 && remaining <= 5)
        return;
    if (reminder.shown && reminder.repeat && reminder.card == 1 && reminder.sound && !locked &&
        !inFullScreen())
        snowChime(reminder.shown == BREAK_OVER, reminder.volume);
}
static void refreshCard(int prev, int seconds) {
    int k = reminder.shown;
    if (!k)
        return;
    if (snow.phase == 3 && (k == BREAK_OVER || (restNotice(k) && prev == 3 && remaining > seconds))) {
        reminder.shown = MORE_BREAK;
        reminder.repeatAt = 0;
        if (reminder.card == 2)
            SetTimer(panel, CARD_TIMER, 15000, NULL);
    }
    if (restNotice(k) || k == BREAK_OVER)
        InvalidateRect(reminder.window, NULL, FALSE);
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
    if (swscanf(msg, L"repeatBell %d", &kind) == 1) {
        reminder.repeat = kind == 1;
        if (!reminder.repeat)
            reminder.repeatAt = 0;
        return 1;
    }
    if (!wcscmp(msg, L"startedFromCard")) {
        if (reminder.card && !locked) {
            dismissCard();
            reminder.pending = STARTED;
            presentCard();
        }
        return 1;
    }
    if (swscanf(msg, L"alerts %d %d %d", &kind, &ms, &minutes) == 3) {
        if (kind >= 0 && kind <= 2 && ms >= 0 && ms <= 1 && minutes >= 1 && minutes <= 100) {
            reminder.card = kind;
            reminder.sound = ms;
            reminder.volume = minutes;
            if (!ms || kind != 1)
                reminder.repeatAt = 0;
            if (!kind)
                dismissCard();
            else if (reminder.shown && reminder.shown != SAMPLE && reminder.shown != STARTED) {
                if (kind == 1)
                    KillTimer(panel, CARD_TIMER);
                else
                    SetTimer(panel, CARD_TIMER, 15000, NULL);
            }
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
