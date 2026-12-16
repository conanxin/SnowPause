// Win32 owner for the forest. There is only one interactive clearing. Its
// controls live in the panel, so every desktop pixel remains click-through.
#include "play.h"
#define PARK_FRAME 79
static struct {
    HWND hwnd;
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ old;
    Art scene, actor;
    uint32_t *backdrop;
    Outing game;
    int theme, spot, autoRest, which, lastTenth, guestCount, dirty;
    ULONGLONG last;
} park;
static void freePark(void) {
    if (park.dc && park.old)
        SelectObject(park.dc, park.old);
    if (park.bmp)
        DeleteObject(park.bmp);
    if (park.dc)
        DeleteDC(park.dc);
    free(park.backdrop);
    free(park.actor.px);
    park.dc = NULL;
    park.old = NULL;
    park.bmp = NULL;
    park.backdrop = NULL;
    park.scene = (Art){0};
    park.actor = (Art){0};
}
static BOOL sizePark(int n) {
    if (park.scene.px && park.scene.size == n)
        return TRUE;
    freePark();
    int rows = MulDiv(n, PARK_H, PARK_W), actor = MulDiv(160, n, PARK_W);
    park.scene = (Art){.size = n, .rows = rows, .scale = n / (float)PARK_W};
    park.actor = (Art){.size = actor, .scale = actor / 180.f};
    park.actor.px = calloc((size_t)actor * actor, 4);
    park.backdrop = calloc((size_t)n * rows, 4);
    BITMAPINFO info = {0};
    info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), n, -rows, 1, 32, BI_RGB};
    park.dc = CreateCompatibleDC(NULL);
    park.bmp = CreateDIBSection(park.dc, &info, DIB_RGB_COLORS, (void **)&park.scene.px, NULL, 0);
    if (!park.actor.px || !park.backdrop || !park.dc || !park.bmp || !park.scene.px) {
        freePark();
        return FALSE;
    }
    park.old = SelectObject(park.dc, park.bmp);
    park.dirty = 1;
    return TRUE;
}
static void matchReport(int force) {
    Outing *g = &park.game;
    int left = g->mode ? max(0, (int)ceilf((duration7(g->mode) - elapsed7(g)) * 10)) : 0;
    if (!force && left == park.lastTenth)
        return;
    park.lastTenth = left;
    int primed = g->mode == 1 && armed7(g, target7(g));
    wchar_t msg[100];
    swprintf(msg, 100, L"match %d %d %d %d %d %d", g->mode, left, g->mode == 1 ? g->catches : g->boostCount,
             primed, park.guestCount, g->mode == 1 && target7(g) >= 6);
    post(msg);
}
static void hidePark(void) {
    if (park.hwnd && IsWindowVisible(park.hwnd))
        ShowWindow(park.hwnd, SW_HIDE);
}
static BOOL showPark(void) {
    if (!park.hwnd || wide || locked || inFullScreen())
        return FALSE;
    HMONITOR mon = focusMonitor();
    RECT area, r, intersection;
    if (!workArea(mon, &area))
        return FALSE;
    int active = park.game.mode != 0;
    int n = min(1584, MulDiv((active ? 720 : 496) * sceneZoom, monitorDpi(mon), 9600));
    n = min(n, min(area.right - area.left, MulDiv(area.bottom - area.top, PARK_W, PARK_H)));
    int spot = park.spot ? park.spot : 1, lo = area.left, hi = area.right;
    if (IsWindowVisible(panel) && !IsIconic(panel) && GetWindowRect(panel, &r) &&
        IntersectRect(&intersection, &area, &r) && r.bottom > area.bottom - MulDiv(n, PARK_H, PARK_W)) {
        int left = r.left - area.left - 6, right = area.right - r.right - 6;
        if (left >= n && (spot == 1 || right < n))
            hi = r.left - 6;
        else if (right >= n || right > left)
            lo = r.right + 6;
        else
            hi = r.left - 6;
        if (hi - lo >= 245)
            n = min(n, hi - lo);
        else {
            lo = area.left;
            hi = area.right;
        }
    }
    if (n < 128 || !sizePark(n))
        return FALSE;
    Art *s = &park.scene;
    POINT pos = {active ? (lo + hi - n) / 2 : spot == 1 ? lo : hi - n, area.bottom - s->rows}, zero = {0};
    if (park.dirty) {
        Art cache = *s;
        cache.px = park.backdrop;
        grove(&cache, park.theme, illumination, sceneLights, sceneRounds);
        park.dirty = 0;
    }
    memcpy(s->px, park.backdrop, (size_t)n * s->rows * 4);
    if (active)
        playFrame(s, &park.actor, &park.game);
    else
        flakes7(s, 0, .65f + .1f * sinf((GetTickCount64() % 600000) * .0006283185f));
    SIZE size = {n, s->rows};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(park.hwnd, NULL, &pos, &size, park.dc, &zero, 0, &blend, ULW_ALPHA))
        return FALSE;
    if (!IsWindowVisible(park.hwnd))
        SetWindowPos(park.hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    return TRUE;
}
static void scenePulse(int force) {
    if (force)
        park.dirty = 1;
    if (park.spot || park.game.mode) {
        if (scenery && IsWindowVisible(scenery))
            ShowWindow(scenery, SW_HIDE);
        if (!showPark())
            hidePark();
    } else {
        hidePark();
        if (park.scene.px)
            freePark();
        cabinPulse(force);
    }
}
static void endMatch(void) {
    if (!park.game.mode)
        return;
    KillTimer(panel, PARK_FRAME);
    Outing *g = &park.game;
    int finished = elapsed7(g) >= duration7(g->mode) ? g->mode : 0;
    g->mode = 0;
    onStage = 0;
    if (finished) {
        wchar_t msg[90];
        swprintf(msg, 90, L"match 0 0 %d 0 %d 0 %d", finished == 1 ? g->catches : g->boostCount,
                 park.guestCount, finished);
        park.lastTenth = 0;
        post(msg);
    } else
        matchReport(1);
    scenePulse(1);
    redrawFamily();
}
static int playAllowed(void) {
    return !wide && !locked && (!snow.phase || snow.phase == 3) && !inFullScreen();
}
static void matchFrame(void) {
    Outing *g = &park.game;
    if (!g->mode)
        return;
    ULONGLONG now = GetTickCount64();
    tick7(g, (now - park.last) * .001f);
    park.last = now;
    if (!playAllowed() || elapsed7(g) >= duration7(g->mode) || !showPark()) {
        endMatch();
        return;
    }
    matchReport(0);
}
static void startMatch(int mode) {
    if (!playAllowed() || mode < 1 || mode > 3 || !park.hwnd) {
        post(L"parkBlocked");
        return;
    }
    for (int i = 0; i < BUDDY_COUNT; i++)
        if (family[i].held) {
            post(L"parkBlocked");
            return;
        }
    Outing game = {.mode = mode, .lastAction = -10, .guest = {{3, 0, 0, 0}, {3, 1, 0, 0}}};
    int count = 0;
    onStage = 0;
    for (int j = 0; j < BUDDY_COUNT && !tucked; j++) {
        int i = (j + selected) % BUDDY_COUNT;
        Buddy *p = &family[i];
        if (!p->stage || p->fallen || buddyScreen(p) != focusMonitor())
            continue;
        if (p->stage == p->parts && count < 2)
            game.guest[count++] = (Guest){p->parts, p->look, p->art.scarf, p->art.face};
        // Hide the independent windows on this screen only for the outing.
        onStage |= 1 << i;
        stopWalk(p);
        p->response = 0;
        p->nextWalk = GetTickCount64() + 24000;
    }
    if (count == 1 && game.guest[0].look == 1)
        game.guest[1].look = 2;
    park.guestCount = count;
    park.game = game;
    park.last = GetTickCount64();
    redrawFamily();
    if (scenery)
        ShowWindow(scenery, SW_HIDE);
    if (!showPark() || !SetTimer(panel, PARK_FRAME, park.scene.size > 1050 ? 48 : 33, NULL)) {
        endMatch();
        post(L"parkBlocked");
        return;
    }
    matchReport(1);
}
static void makePark(void) {
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = DefWindowProcW;
    wc.lpszClassName = L"SnowPause.Park.01";
    RegisterClassW(&wc);
    parkWindow = park.hwnd = makeSurface(wc.lpszClassName);
}
