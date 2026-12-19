// Each companion owns an independent layered window and local settings. Weather surfaces remain permanently
// click-through.
#include "sculpt.h"
#define BUDDY_FRAME 77
#define BUDDY_COUNT 4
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
    ULONGLONG cheer, fallen, walking, nextWalk;
    int excursion, offset, hop, grabbedX, grabbedY;
    ULONGLONG nextWave, nextBlink, blinking, response;
} Buddy;
static Buddy family[BUDDY_COUNT];
static int onStage;
static HWND parkWindow;
static void endMatch(void);
static void forgetResident(int slot);
static void roster(void);
static void startMatch(int mode);
static void startOnScreen(int mode, HMONITOR monitor);
static int selected, tucked, lively = 1, roam;
static HMONITOR buddyScreen(Buddy *p) {
    int radius = p->art.size ? p->art.size / 2 : 90;
    POINT mid = {p->x + radius, p->y + radius};
    return MonitorFromPoint(mid, MONITOR_DEFAULTTONEAREST);
}
static void stopWalk(Buddy *p) {
    p->walking = 0;
    p->offset = p->hop = 0;
}
static BOOL canStroll(void) {
    return roam && !wide && !locked && !tucked && (!snow.phase || snow.phase == 3);
}
static int pathFree(Buddy *p, int distance) {
    int n = p->art.size;
    RECT area, r, hit;
    if (!workArea(buddyScreen(p), &area))
        return 0;
    RECT path = {p->x + min(0, distance), p->y, p->x + n + max(0, distance), p->y + n};
    if (path.left < area.left || path.right > area.right)
        return 0;
    // A snowman's visible body occupies the middle of the square surface.
    InflateRect(&path, -n / 9, 0);
    if (IsWindowVisible(panel) && !IsIconic(panel) && GetWindowRect(panel, &r) &&
        IntersectRect(&hit, &path, &r))
        return 0;
    if (scenery && IsWindowVisible(scenery) && GetWindowRect(scenery, &r) && IntersectRect(&hit, &path, &r))
        return 0;
    if (parkWindow && IsWindowVisible(parkWindow) && GetWindowRect(parkWindow, &r) &&
        IntersectRect(&hit, &path, &r))
        return 0;
    for (int i = 0; i < BUDDY_COUNT; i++) {
        Buddy *o = &family[i];
        if (o == p || !o->stage || !IsWindowVisible(o->window))
            continue;
        int k = o->art.size;
        r = (RECT){o->x + k / 9, o->y, o->x + k - k / 9, o->y + k};
        if (IntersectRect(&hit, &path, &r))
            return 0;
    }
    return 1;
}
// Move one companion at a time. The anchor in the INI never follows a trip.
static void stroll(ULONGLONG now) {
    if (!canStroll())
        return;
    for (int i = 0; i < BUDDY_COUNT; i++)
        if (family[i].walking)
            return;
    for (int i = 0; i < BUDDY_COUNT; i++) {
        Buddy *p = &family[i];
        if (p->stage != p->parts || !p->stage || p->held || p->fallen || p->cheer || p->response ||
            p->nextWalk > now || !IsWindowVisible(p->window))
            continue;
        p->nextWalk = now + 31000 + rand() % 25000;
        int sign = rand() % 2 ? 1 : -1;
        for (int k = 0; k < 4; k++) {
            int span = (k < 2 ? 88 : 44) * p->art.scale * (k % 2 ? -sign : sign);
            if (!pathFree(p, span))
                continue;
            p->excursion = span;
            p->walking = now;
            SetTimer(panel, BUDDY_FRAME, 32, NULL);
            return;
        }
    }
}
#define GAZE_FRAME 78
static wchar_t buddyPath[4096];
static const wchar_t *slotNames[BUDDY_COUNT] = {L"Snow", L"Snow2", L"Snow3", L"Snow4"};

static void buddyStatus(void) {
    Buddy *p = &family[selected];
    int used = 0;
    for (int i = 0; i < BUDDY_COUNT; i++)
        if (family[i].stage)
            used |= 1 << i;
    wchar_t msg[160];
    swprintf(msg, 160, L"buddy %d %d %d %d %d %d %d %d %d %d", p->parts, p->stage, p->look, p->zoom, p->pass,
             selected, used, tucked, p->art.scarf, p->art.face);
    post(msg);
    roster();
}
static void saveSelection(void) {
    wchar_t state[24];
    swprintf(state, 24, L"%d %d", selected, tucked);
    WritePrivateProfileStringW(L"Buddy", L"Selection", state, buddyPath);
}
static void storeBuddy(Buddy *p) {
    wchar_t state[180];
    swprintf(state, 180, L"%d %d %d %d %d %d %d %d %d", p->parts, p->stage, p->look, p->zoom, p->pass, p->x,
             p->y, p->art.scarf, p->art.face);
    WritePrivateProfileStringW(L"Buddy", slotNames[p - family], state, buddyPath);
    if (!quitting)
        buddyStatus();
}
static void releaseBuddy(Buddy *pal) {
    if (pal->old && pal->dc)
        SelectObject(pal->dc, pal->old);
    if (pal->bmp)
        DeleteObject(pal->bmp);
    if (pal->dc)
        DeleteDC(pal->dc);
    pal->dc = NULL;
    pal->old = NULL;
    pal->bmp = NULL;
    pal->art.px = NULL;
}
static void putBuddy(Buddy *pal) {
    if (!pal->window)
        return;
    HMONITOR monitor = buddyScreen(pal);
    if (!pal->stage || (onStage & (1 << (pal - family))) || tucked || wide || locked || fullOn(monitor)) {
        stopWalk(pal);
        ShowWindow(pal->window, SW_HIDE);
        return;
    }
    RECT area;
    if (!workArea(monitor, &area))
        return;
    int n = MulDiv(180 * pal->zoom, monitorDpi(monitor), 9600);
    n = max(64, min(n, min(768, min(area.right - area.left, area.bottom - area.top))));
    if (!pal->dc || n != pal->art.size) {
        releaseBuddy(pal);
        BITMAPINFO info = {0};
        info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), n, -n, 1, 32, BI_RGB};
        pal->dc = CreateCompatibleDC(NULL);
        pal->bmp = CreateDIBSection(pal->dc, &info, DIB_RGB_COLORS, (void **)&pal->art.px, NULL, 0);
        if (!pal->dc || !pal->bmp || !pal->art.px) {
            releaseBuddy(pal);
            return;
        }
        pal->old = SelectObject(pal->dc, pal->bmp);
        pal->art.size = n;
        pal->art.scale = n / 180.f;
    }
    pal->x = max(area.left, min(area.right - n, pal->x));
    pal->y = max(area.top, min(area.bottom - n, pal->y));
    ULONGLONG now = GetTickCount64();
    float t = pal->cheer ? clamp01((now - pal->cheer) / 650.f) : 0;
    float fall = pal->fallen ? clamp01((now - pal->fallen) / 740.f) : 0;
    drawSculpt(&pal->art, pal->parts, pal->stage, pal->look, pal->roll, sinf(t * 3.14159265f), fall);
    POINT pos = {pal->x + pal->offset, max(area.top, pal->y - pal->hop)}, zero = {0};
    SIZE wh = {n, n};
    BLENDFUNCTION bf = {AC_SRC_OVER, 0, (BYTE)(255 * clamp01((1 - fall) * 3)), AC_SRC_ALPHA};
    LONG_PTR ex = GetWindowLongPtrW(pal->window, GWL_EXSTYLE);
    LONG_PTR next = pal->pass || pal->fallen ? (ex | WS_EX_TRANSPARENT) : (ex & ~(LONG_PTR)WS_EX_TRANSPARENT);
    if (next != ex)
        SetWindowLongPtrW(pal->window, GWL_EXSTYLE, next);
    if (UpdateLayeredWindow(pal->window, NULL, &pos, &wh, pal->dc, &zero, 0, &bf, ULW_ALPHA) &&
        !IsWindowVisible(pal->window))
        SetWindowPos(pal->window, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void redrawFamily(void) {
    for (int i = 0; i < BUDDY_COUNT; i++)
        putBuddy(&family[i]);
}
// Only poll at a higher rate while the pointer is near a completed figure.
// No global hook. At a distance the regular heartbeat is sufficient.
static void lookAround(void) {
    POINT cursor;
    int active = 0;
    if (!GetCursorPos(&cursor))
        return;
    for (int i = 0; i < BUDDY_COUNT; i++) {
        Buddy *p = &family[i];
        if (!p->window || !IsWindowVisible(p->window) || !p->art.size || p->held || p->fallen ||
            p->stage != p->parts)
            continue;
        float dx = (cursor.x - p->x - p->offset) / p->art.scale - 90,
              dy = (cursor.y - p->y + p->hop) / p->art.scale - (p->parts == 3 ? 45 : 77);
        float distance = hypotf(dx, dy);
        float proximity = lively ? clamp01((300.f - distance) / 115.f) : 0;
        float gx = proximity * dx / fmaxf(54.f, distance), gy = proximity * dy / fmaxf(54.f, distance);
        float x = gx - p->art.gazeX, y = gy - p->art.gazeY;
        if (proximity > 0)
            active = 1;
        if (fabsf(x) + fabsf(y) < .018f)
            continue;
        active = 1;
        p->art.gazeX += x * .56f;
        p->art.gazeY += y * .56f;
        putBuddy(p);
    }
    if (active)
        SetTimer(panel, GAZE_FRAME, 72, NULL);
    else
        KillTimer(panel, GAZE_FRAME);
}
static void greetNeighbours(Buddy *source, ULONGLONG now) {
    if (!lively || !source->stage || tucked || wide)
        return;
    for (int i = 0; i < BUDDY_COUNT; i++) {
        Buddy *other = &family[i];
        if (source == other || other->stage != other->parts || other->held || other->fallen)
            continue;
        float d = hypotf(other->x - source->x, other->y - source->y);
        if (d < 395 * source->art.scale)
            other->response = now + 280 + (ULONGLONG)(d * .85f);
    }
}
static void buddyPulse(void) {
    int hide = locked || wide || tucked;
    ULONGLONG now = GetTickCount64();
    for (int i = 0; i < BUDDY_COUNT; i++) {
        Buddy *p = &family[i];
        if (!p->stage || !p->window)
            continue;
        if (hide || (onStage & (1 << i)) || fullOn(buddyScreen(p))) {
            stopWalk(p);
            if (IsWindowVisible(p->window))
                ShowWindow(p->window, SW_HIDE);
        } else {
            if (!IsWindowVisible(p->window))
                putBuddy(p);
            if (!p->nextBlink)
                p->nextBlink = now + 3000 + rand() % 5000;
            if (lively && now >= p->nextBlink && !p->held && !p->fallen && !p->cheer &&
                p->stage == p->parts) {
                p->nextBlink = now + 4200 + rand() % 6500;
                p->blinking = now;
                SetTimer(panel, BUDDY_FRAME, 32, NULL);
            }
            if (!p->nextWave)
                p->nextWave = now + 45000 + rand() % 55000;
            if (now >= p->nextWave && !p->held && !p->fallen && !p->cheer && p->stage == p->parts) {
                p->nextWave = now + 65000 + rand() % 85000;
                if (lively && (!snow.phase || snow.phase == 3)) {
                    p->cheer = now;
                    SetTimer(panel, BUDDY_FRAME, 32, NULL);
                }
            }
        }
    }
    stroll(now);
}
static void chooseBuddy(int i) {
    if (i == selected)
        return;
    selected = i;
    saveSelection();
    buddyStatus();
}
static void actOn(Buddy *pal, int kind, int value) {
    if (!pal->window || pal->fallen)
        return;
    if (kind == 4 || kind == 5 || kind == 7)
        stopWalk(pal);
    // 1 starts another base, 2 adds one ball, 3 changes the outfit.
    if (kind == 1 && !pal->stage && (value == 2 || value == 3)) {
        RECT r = {0}, desk = {0};
        GetWindowRect(panel, &r);
        HMONITOR target = MonitorFromWindow(panel, MONITOR_DEFAULTTONEAREST);
        if (!workArea(target, &desk))
            return;
        int w = MulDiv(180 * pal->zoom, monitorDpi(target), 9600);
        // Score positions on either side of the panel. Empty floor space
        // wins over an existing figure or an area covered by the panel.
        int best = INT_MAX;
        for (int row = 0; row < 2; row++)
            for (int i = 0; i < BUDDY_COUNT + 1; i++)
                for (int side = 0; side < 2; side++) {
                    int x = side ? r.right + 12 + i * w : r.left - 12 - (i + 1) * w;
                    x = max(desk.left, min(desk.right - w, x));
                    int y = max(desk.top, desk.bottom - w - row * w);
                    RECT spot = {x, y, x + w, y + w}, shared;
                    int score = 0;
                    if (IntersectRect(&shared, &spot, &r))
                        score = w * w;
                    for (int k = 0; k < BUDDY_COUNT; k++) {
                        Buddy *other = &family[k];
                        if (!other->stage || other == pal)
                            continue;
                        int n = other->art.size ? other->art.size : w;
                        RECT box = {other->x, other->y, other->x + n, other->y + n};
                        if (IntersectRect(&shared, &spot, &box))
                            score += (shared.right - shared.left) * (shared.bottom - shared.top);
                    }
                    if (score < best) {
                        best = score;
                        pal->x = x;
                        pal->y = y;
                    }
                }
        if (tucked) {
            tucked = 0;
            saveSelection();
            redrawFamily();
        }
        pal->parts = value;
        pal->stage = 1;
        pal->roll = 0;

    } else if (kind == 2 && pal->stage) {
        if (pal->stage < pal->parts)
            pal->stage++;
        pal->roll = 0;
        pal->response = 0;
        pal->cheer = GetTickCount64();
        if (pal->parts == pal->stage)
            greetNeighbours(pal, pal->cheer);
        SetTimer(panel, BUDDY_FRAME, 32, NULL);
    } else if (kind == 3 && value >= 0 && value <= 2)
        pal->look = value;
    else if (kind == 4) {
        int old = pal->zoom;
        pal->zoom = max(60, min(170, pal->zoom + value));
        int d = MulDiv(180 * (pal->zoom - old), monitorDpi(buddyScreen(pal)), 9600);
        pal->x -= d / 2;
        pal->y -= d;
    } else if (kind == 5 && pal->stage) {
        pal->response = 0;
        pal->fallen = GetTickCount64();
        pal->cheer = 0;
        SetTimer(panel, BUDDY_FRAME, 32, NULL);
    } else if (kind == 11 && value >= 0 && value <= 3)
        pal->art.scarf = value;
    else if (kind == 12 && value >= 0 && value <= 2)
        pal->art.face = value;
    else if (kind == 6)
        pal->pass = !pal->pass;
    else if (kind == 8 && pal->stage == 0 && (value == 2 || value == 3))
        pal->parts = value;
    else if (kind == 7) {
        pal->stage = 0;
        forgetResident((int)(pal - family));
        pal->roll = 0;
    } else
        return;
    putBuddy(pal);
    storeBuddy(pal);
}
static void buddyAction(int kind, int value) {
    endMatch();
    if (kind == 9 && value >= 0 && value < BUDDY_COUNT) {
        chooseBuddy(value);
        return;
    }
    if (kind == 10) {
        tucked = !tucked;
        saveSelection();
        redrawFamily();
        buddyStatus();
        return;
    }
    actOn(&family[selected], kind, value);
}
static void buddyFrame(void) {
    ULONGLONG now = GetTickCount64();
    int running = 0;
    for (int k = 0; k < BUDDY_COUNT; k++) {
        Buddy *pal = &family[k];
        if (pal->response) {
            if (now >= pal->response) {
                pal->response = 0;
                if (lively && !pal->held && !pal->fallen && pal->stage == pal->parts)
                    pal->cheer = now;
            } else
                running = 1;
        }
        int wasWalking = !!pal->walking;
        if (pal->walking) {
            float t = (now - pal->walking) / 5100.f;
            if (t >= 1 || pal->fallen || pal->held || !canStroll() || !pathFree(pal, pal->excursion)) {
                stopWalk(pal);
            } else {
                // Six small arcs. Land before turning, then retrace the path.
                float step = fabsf(sinf(6 * 3.14159265f * t));
                pal->offset = (int)roundf(pal->excursion * (.5f - .5f * cosf(6.2831853f * t)));
                pal->hop = (int)roundf(pal->art.scale * 8 * step * step);
                if (t > .46f && t < .49f && !pal->cheer)
                    pal->cheer = now;
                running = 1;
            }
        }
        if (!wasWalking && !pal->fallen && !pal->cheer && !pal->blinking)
            continue;
        if (pal->blinking) {
            float age = (now - pal->blinking) / 185.f;
            pal->art.blink = age < 1 ? sinf(age * 3.14159265f) : 0;
            if (age >= 1)
                pal->blinking = 0;
            else
                running = 1;
        }
        if (pal->fallen && now - pal->fallen >= 740) {
            pal->fallen = 0;
            pal->stage = 0;
            forgetResident((int)(pal - family));
            pal->roll = 0;
            pal->pass = 0;
            storeBuddy(pal);
        }
        if (pal->cheer && now - pal->cheer >= 650)
            pal->cheer = 0;
        if (pal->cheer || pal->fallen)
            running = 1;
        putBuddy(pal);
    }
    if (!running)
        KillTimer(panel, BUDDY_FRAME);
}
static LRESULT CALLBACK buddyProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NCCREATE)
        SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW *)b)->lpCreateParams);
    Buddy *pal = (Buddy *)GetWindowLongPtrW(w, GWLP_USERDATA);
    if (!pal)
        return DefWindowProcW(w, m, a, b);
    if (m == WM_LBUTTONDOWN || m == WM_RBUTTONUP || m == WM_MOUSEWHEEL)
        chooseBuddy((int)(pal - family));
    POINT p;
    switch (m) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_NCHITTEST: {
        if (pal->pass || pal->fallen || !pal->art.px)
            return HTTRANSPARENT;
        POINT t = {(short)LOWORD(b), (short)HIWORD(b)};
        ScreenToClient(w, &t);
        if (t.x < 0 || t.y < 0 || t.x >= pal->art.size || t.y >= pal->art.size)
            return HTTRANSPARENT;
        return (pal->art.px[t.y * pal->art.size + t.x] >> 24) > 55 ? HTCLIENT : HTTRANSPARENT;
    }
    case WM_LBUTTONDOWN:
        pal->grabbedX = pal->x;
        pal->grabbedY = pal->y;
        if (pal->walking) {
            pal->x += pal->offset;
            pal->y -= pal->hop;
            stopWalk(pal);
            pal->nextWalk = GetTickCount64() + 32000;
        }
        GetCursorPos(&pal->anchor);
        pal->held = 1;
        pal->dragged = 0;
        pal->dx = pal->anchor.x - pal->x;
        pal->dy = pal->anchor.y - pal->y;
        SetCapture(w);
        return 0;
    case WM_MOUSEMOVE:
        if (pal->held && (a & MK_LBUTTON)) {
            GetCursorPos(&p);
            float d = hypotf(p.x - pal->anchor.x, p.y - pal->anchor.y);
            if (!pal->dragged && d < 3)
                return 0;
            pal->dragged = 1;
            pal->x = p.x - pal->dx;
            pal->y = p.y - pal->dy;
            pal->anchor = p;
            if (pal->stage < pal->parts) {
                pal->roll += d / (108.f * pal->art.scale);
                if (pal->roll >= 1) {
                    pal->roll -= 1;
                    pal->stage++;
                    buddyStatus();
                }
            }
            putBuddy(pal);
        }
        return 0;
    case WM_LBUTTONUP:
        if (pal->held) {
            int moved = pal->dragged;
            pal->held = 0;
            ReleaseCapture();
            if (moved)
                storeBuddy(pal);
            else {
                pal->x = pal->grabbedX;
                pal->y = pal->grabbedY;
                actOn(pal, 2, 0);
            }
        }
        return 0;
    case WM_CAPTURECHANGED:
        if (pal->held && pal->dragged)
            storeBuddy(pal);
        else if (pal->held) {
            pal->x = pal->grabbedX;
            pal->y = pal->grabbedY;
            putBuddy(pal);
        }
        pal->held = 0;
        return 0;
    case WM_MOUSEWHEEL:
        actOn(pal, 4, (short)HIWORD(a) > 0 ? 10 : -10);
        return 0;
    case WM_RBUTTONUP: {
        HMENU menu = CreatePopupMenu();
        GetCursorPos(&p);
        AppendMenuW(menu, MF_STRING, 2, pal->stage == pal->parts ? L"打招呼" : L"再堆一层");
        if (pal->parts == pal->stage && (!snow.phase || snow.phase == 3)) {
            AppendMenuW(menu, MF_STRING, 21, L"打雪仗");
            AppendMenuW(menu, MF_STRING, 22, L"滚雪球");
            AppendMenuW(menu, MF_STRING, 23, L"围炉取暖");
            AppendMenuW(menu, MF_STRING, 24, L"森林漫游");
        }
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
        if (k >= 21 && k <= 24) {
            startOnScreen(k - 20, buddyScreen(pal));
            showPanel(TRUE);
            post(L"park");
        } else if (k == 8 || k == 9)
            actOn(pal, 4, k == 8 ? 10 : -10);
        else if (k)
            actOn(pal, k, (pal->look + 1) % 3);
        return 0;
    }
    case WM_CLOSE:
        actOn(pal, 7, 0);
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
    swprintf(buddyPath, 4096, L"%ls\\Snowman.ini", folder);
    wchar_t state[180] = {0};
    GetPrivateProfileStringW(L"Buddy", L"Selection", L"0 0", state, 180, buddyPath);
    if (swscanf(state, L"%d %d", &selected, &tucked) != 2 || selected < 0 || selected >= BUDDY_COUNT)
        selected = tucked = 0;
    for (int i = 0; i < BUDDY_COUNT; i++) {
        Buddy *pal = &family[i];
        pal->window = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
                                      wc.lpszClassName, L"雪间 · 雪人", WS_POPUP, 0, 0, 1, 1, NULL, NULL,
                                      instance, pal);
        pal->zoom = 100;
        pal->parts = 3;
        pal->look = i % 3;
        GetPrivateProfileStringW(L"Buddy", slotNames[i], L"", state, 180, buddyPath);
        int n, b, k, z, pass, x, y, scarf = 0, face = 0;
        // The original seven-value record remains a valid first slot.
        if (swscanf(state, L"%d %d %d %d %d %d %d %d %d", &n, &b, &k, &z, &pass, &x, &y, &scarf, &face) >=
                7 &&
            n >= 2 && n <= 3 && b >= 0 && b <= n && k >= 0 && k <= 2 && z >= 60 && z <= 170) {
            pal->parts = n;
            pal->stage = b;
            pal->look = k;
            pal->zoom = z;
            pal->pass = !!pass;
            pal->x = x;
            pal->y = y;
            pal->art.scarf = scarf >= 0 && scarf <= 3 ? scarf : 0;
            pal->art.face = face >= 0 && face <= 2 ? face : 0;
            putBuddy(pal);
        }
    }
}
static void closeFamily(void) {
    for (int i = 0; i < BUDDY_COUNT; i++) {
        Buddy *pal = &family[i];
        if (pal->fallen) {
            pal->stage = 0;
            forgetResident((int)(pal - family));
            pal->pass = 0;
            storeBuddy(pal);
        } else if (pal->held)
            storeBuddy(pal);
        if (pal->window)
            DestroyWindow(pal->window);
        releaseBuddy(pal);
    }
}
