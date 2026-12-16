// One user-created snowman. Weather surfaces remain permanently click-through.
#include "sculpt.h"
#define BUDDY_FRAME 77
typedef struct {
    HWND window;
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ old;
    Art art;
    int parts, stage, look, zoom, pass, x, y;
    POINT anchor;
    int held, dragged, dx, dy;
    float roll;
    ULONGLONG cheer, fallen;
    wchar_t path[4096];
} Buddy;
static Buddy pal;
static void buddyStatus(void) {
    wchar_t msg[120];
    swprintf(msg, 120, L"buddy %d %d %d %d %d", pal.parts, pal.stage, pal.look, pal.zoom, pal.pass);
    post(msg);
}
static void storeBuddy(void) {
    wchar_t state[180];
    swprintf(state, 180, L"%d %d %d %d %d %d %d", pal.parts, pal.stage, pal.look, pal.zoom, pal.pass, pal.x,
             pal.y);
    if (pal.path[0])
        WritePrivateProfileStringW(L"Buddy", L"Snow", state, pal.path);
    buddyStatus();
}
static void releaseBuddy(void) {
    if (pal.old && pal.dc)
        SelectObject(pal.dc, pal.old);
    if (pal.bmp)
        DeleteObject(pal.bmp);
    if (pal.dc)
        DeleteDC(pal.dc);
    pal.dc = NULL;
    pal.old = NULL;
    pal.bmp = NULL;
    pal.art.px = NULL;
}
static void putBuddy(void) {
    if (!pal.window)
        return;
    if (!pal.stage || locked || inFullScreen()) {
        ShowWindow(pal.window, SW_HIDE);
        return;
    }
    RECT area;
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0))
        return;
    int n = MulDiv(180 * pal.zoom, GetDpiForSystem(), 9600);
    n = max(64, min(n, min(768, min(area.right - area.left, area.bottom - area.top))));
    if (!pal.dc || n != pal.art.size) {
        releaseBuddy();
        BITMAPINFO info = {0};
        info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), n, -n, 1, 32, BI_RGB};
        pal.dc = CreateCompatibleDC(NULL);
        pal.bmp = CreateDIBSection(pal.dc, &info, DIB_RGB_COLORS, (void **)&pal.art.px, NULL, 0);
        if (!pal.dc || !pal.bmp || !pal.art.px) {
            releaseBuddy();
            return;
        }
        pal.old = SelectObject(pal.dc, pal.bmp);
        pal.art.size = n;
        pal.art.scale = n / 180.f;
    }
    pal.x = max(area.left, min(area.right - n, pal.x));
    pal.y = max(area.top, min(area.bottom - n, pal.y));
    ULONGLONG now = GetTickCount64();
    float t = pal.cheer ? clamp01((now - pal.cheer) / 650.f) : 0;
    float fall = pal.fallen ? clamp01((now - pal.fallen) / 740.f) : 0;
    drawSculpt(&pal.art, pal.parts, pal.stage, pal.look, pal.roll, sinf(t * 3.14159265f), fall);
    POINT pos = {pal.x, pal.y}, zero = {0};
    SIZE wh = {n, n};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, (BYTE)(255 * clamp01((1 - fall) * 3)), AC_SRC_ALPHA};
    LONG_PTR ex = GetWindowLongPtrW(pal.window, GWL_EXSTYLE);
    LONG_PTR next = pal.pass || pal.fallen ? (ex | WS_EX_TRANSPARENT) : (ex & ~(LONG_PTR)WS_EX_TRANSPARENT);
    if (next != ex)
        SetWindowLongPtrW(pal.window, GWL_EXSTYLE, next);
    if (UpdateLayeredWindow(pal.window, NULL, &pos, &wh, pal.dc, &zero, 0, &bf, ULW_ALPHA) &&
        !IsWindowVisible(pal.window))
        SetWindowPos(pal.window, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void buddyPulse(void) {
    if (!pal.window || !pal.stage)
        return;
    if (locked || inFullScreen()) {
        if (IsWindowVisible(pal.window))
            ShowWindow(pal.window, SW_HIDE);
    } else if (!IsWindowVisible(pal.window))
        putBuddy();
}
static void buddyAction(int kind, int value) {
    if (!pal.window || pal.fallen)
        return;
    // 1 starts another base, 2 adds one ball, 3 changes the outfit.
    if (kind == 1 && (value == 2 || value == 3)) {
        RECT r = {0}, desk = {0};
        GetWindowRect(panel, &r);
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &desk, 0);
        int w = MulDiv(180 * pal.zoom, GetDpiForSystem(), 9600);
        pal.x = r.left - w - 12;
        if (pal.x < desk.left)
            pal.x = r.right + 10;
        pal.y = desk.bottom - w;
        pal.parts = value;
        pal.stage = 1;
        pal.roll = 0;

    } else if (kind == 2 && pal.stage) {
        if (pal.stage < pal.parts)
            pal.stage++;
        pal.roll = 0;
        pal.cheer = GetTickCount64();
        SetTimer(panel, BUDDY_FRAME, 32, NULL);
    } else if (kind == 3 && value >= 0 && value <= 2)
        pal.look = value;
    else if (kind == 4) {
        int old = pal.zoom;
        pal.zoom = max(60, min(170, pal.zoom + value));
        int d = MulDiv(180 * (pal.zoom - old), GetDpiForSystem(), 9600);
        pal.x -= d / 2;
        pal.y -= d;
    } else if (kind == 5 && pal.stage) {
        pal.fallen = GetTickCount64();
        pal.cheer = 0;
        SetTimer(panel, BUDDY_FRAME, 32, NULL);
    } else if (kind == 6)
        pal.pass = !pal.pass;
    else if (kind == 8 && pal.stage == 0 && (value == 2 || value == 3))
        pal.parts = value;
    else if (kind == 7) {
        pal.stage = 0;
        pal.roll = 0;
    } else
        return;
    putBuddy();
    storeBuddy();
}
static void buddyFrame(void) {
    ULONGLONG now = GetTickCount64();
    if (pal.fallen && now - pal.fallen >= 740) {
        pal.fallen = 0;
        pal.stage = 0;
        pal.roll = 0;
        pal.pass = 0;
        storeBuddy();
    }
    if (pal.cheer && now - pal.cheer >= 650)
        pal.cheer = 0;
    if (!pal.cheer && !pal.fallen)
        KillTimer(panel, BUDDY_FRAME);
    putBuddy();
}
static LRESULT CALLBACK buddyProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    POINT p;
    switch (m) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_NCHITTEST: {
        if (pal.pass || pal.fallen || !pal.art.px)
            return HTTRANSPARENT;
        POINT t = {(short)LOWORD(b), (short)HIWORD(b)};
        ScreenToClient(w, &t);
        if (t.x < 0 || t.y < 0 || t.x >= pal.art.size || t.y >= pal.art.size)
            return HTTRANSPARENT;
        return (pal.art.px[t.y * pal.art.size + t.x] >> 24) > 55 ? HTCLIENT : HTTRANSPARENT;
    }
    case WM_LBUTTONDOWN:
        GetCursorPos(&pal.anchor);
        pal.held = 1;
        pal.dragged = 0;
        pal.dx = pal.anchor.x - pal.x;
        pal.dy = pal.anchor.y - pal.y;
        SetCapture(w);
        return 0;
    case WM_MOUSEMOVE:
        if (pal.held && (a & MK_LBUTTON)) {
            GetCursorPos(&p);
            float d = hypotf(p.x - pal.anchor.x, p.y - pal.anchor.y);
            if (!pal.dragged && d < 3)
                return 0;
            pal.dragged = 1;
            pal.x = p.x - pal.dx;
            pal.y = p.y - pal.dy;
            pal.anchor = p;
            if (pal.stage < pal.parts) {
                pal.roll += d / (108.f * pal.art.scale);
                if (pal.roll >= 1) {
                    pal.roll -= 1;
                    pal.stage++;
                    buddyStatus();
                }
            }
            putBuddy();
        }
        return 0;
    case WM_LBUTTONUP:
        if (pal.held) {
            int moved = pal.dragged;
            pal.held = 0;
            ReleaseCapture();
            if (moved)
                storeBuddy();
            else
                buddyAction(2, 0);
        }
        return 0;
    case WM_CAPTURECHANGED:
        pal.held = 0;
        return 0;
    case WM_MOUSEWHEEL:
        buddyAction(4, (short)HIWORD(a) > 0 ? 10 : -10);
        return 0;
    case WM_RBUTTONUP: {
        HMENU menu = CreatePopupMenu();
        GetCursorPos(&p);
        AppendMenuW(menu, MF_STRING, 2, pal.stage == pal.parts ? L"打招呼" : L"再堆一层");
        AppendMenuW(menu, MF_STRING, 3, L"换一身");
        AppendMenuW(menu, MF_STRING, 8, L"放大");
        AppendMenuW(menu, MF_STRING, 9, L"缩小");
        AppendMenuW(menu, MF_STRING, 6, L"鼠标穿透（面板可解锁）");
        AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
        AppendMenuW(menu, MF_STRING, 5, L"推倒雪人");
        SetForegroundWindow(w);
        int k = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTBUTTON, p.x, p.y, 0, w, NULL);
        DestroyMenu(menu);
        PostMessageW(w, WM_NULL, 0, 0);
        if (k == 8 || k == 9)
            buddyAction(4, k == 8 ? 10 : -10);
        else if (k)
            buddyAction(k, (pal.look + 1) % 3);
        return 0;
    }
    case WM_CLOSE:
        buddyAction(7, 0);
        return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
static void initBuddy(const wchar_t *folder) {
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = buddyProc;
    wc.lpszClassName = L"SnowPause.Buddy.01";
    wc.hCursor = LoadCursorW(NULL, IDC_HAND);
    RegisterClassW(&wc);
    pal.window =
        CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST, wc.lpszClassName,
                        L"雪间 · 雪人", WS_POPUP, 0, 0, 1, 1, NULL, NULL, instance, NULL);
    pal.zoom = 100;
    pal.parts = 3;
    swprintf(pal.path, 4096, L"%ls\\Snowman.ini", folder);
    wchar_t state[180] = {0};
    GetPrivateProfileStringW(L"Buddy", L"Snow", L"", state, 180, pal.path);
    int n, b, k, z, pass, x, y;
    if (swscanf(state, L"%d %d %d %d %d %d %d", &n, &b, &k, &z, &pass, &x, &y) == 7 && n >= 2 && n <= 3 &&
        b >= 0 && b <= n && k >= 0 && k <= 2 && z >= 60 && z <= 170) {
        pal.parts = n;
        pal.stage = b;
        pal.look = k;
        pal.zoom = z;
        pal.pass = !!pass;
        pal.x = x;
        pal.y = y;
        putBuddy();
    }
}
