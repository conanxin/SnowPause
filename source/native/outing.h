// Win32 owner for the forest. There is only one interactive clearing. Its
// controls live in the panel, so every desktop pixel remains click-through.
#include "play.h"
#include "hamlet.h"
#define PARK_FRAME 79
#define FOREST_FRAME 80
static struct {
    HWND hwnd;
    HMONITOR monitor;
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ old;
    Art scene, actor;
    uint32_t *backdrop, *veiled; // veiled: the backdrop with today's clouds or fog, refreshed 4x a second
    Outing game;
    int theme, spot, autoRest, which, lastTenth, guestCount, dirty;
    ULONGLONG last, nextWalk, previewUntil;
    int autoWalk, autoStarted, animated;
    // Zero means no tour. Values 1..6 preview stages 0..5 independently of saved progress.
    int growth, tour, tourLight;
    int season, holiday, tourSeason, tourHoliday;
    // Village weather: the live climate and a separate one for the 15-second preview.
    Climate sky, peek;
    int wxTour, wxMoon, wxLight, veilKind;
    float veilLevel;
    ULONGLONG wxClock, veilAt;
} park;
#include "neighbors.h"
#include "almanac.h"
// The calendar only sends lantern counts, never dates, durations or personal settings.
// Replay uses the existing forest surface and clock, without changing park.theme or sceneRounds.
#define RECAP_DAY_MS 6000
static struct {
    int days[7], count, index;
    ULONGLONG start;
} recap;
static void endPreview(void) {
    if (!park.previewUntil)
        return;
    park.previewUntil = 0;
    park.dirty = 1;
    if (park.tour) {
        park.tour = 0;
        post(L"tour 0");
    }
    if (park.wxTour) {
        park.wxTour = 0;
        post(L"wxsight 0");
    }
}
// Preview choices 0..4 follow the weather kinds. Each shows its usual season.
static const int wxSeason[] = {-1, 1, 2, 3, 0};
static int tourLightAt(ULONGLONG age) { return age < 5000 ? 1 : age < 10000 ? 2 : 3; }
static void endRecap(void) {
    if (!recap.count)
        return;
    recap.count = 0;
    park.dirty = 1;
    post(L"recap 0");
}
static void recapStep(ULONGLONG now) {
    if (!recap.count)
        return;
    ULONGLONG elapsed = now - recap.start;
    if (elapsed >= (ULONGLONG)recap.count * RECAP_DAY_MS) {
        endRecap();
        return;
    }
    int index = (int)(elapsed / RECAP_DAY_MS);
    if (index != recap.index) {
        recap.index = index;
        wchar_t status[] = L"recap 1";
        status[6] += index;
        post(status);
    }
}
static void freePark(void) {
    if (park.dc && park.old)
        SelectObject(park.dc, park.old);
    if (park.bmp)
        DeleteObject(park.bmp);
    if (park.dc)
        DeleteDC(park.dc);
    free(park.backdrop);
    free(park.veiled);
    park.veiled = NULL;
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
    park.veiled = calloc((size_t)n * rows, 4);
    BITMAPINFO info = {0};
    info.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), n, -rows, 1, 32, BI_RGB};
    park.dc = CreateCompatibleDC(NULL);
    park.bmp = CreateDIBSection(park.dc, &info, DIB_RGB_COLORS, (void **)&park.scene.px, NULL, 0);
    if (!park.actor.px || !park.backdrop || !park.veiled || !park.dc || !park.bmp || !park.scene.px) {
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
    int step = chapter(g), done = g->mode == 1 && target7(g) >= 6;
    if (step) {
        if (step == MEET)
            primed = g->waved;
        if (step == INVITE || step == VOLLEY) {
            int next = trailTarget(g);
            primed = armed7(g, next);
            done = next >= 2;
        }
        if (step == GATHER)
            done = g->extra >= 3;
        if (step == WARM)
            done = firewood(g) <= 0 || g->age + LOG_FLIGHT > WALK_END;
    }
    wchar_t msg[100];
    swprintf(msg, 100, L"match %d %d %d %d %d %d 0 %d %d %d %d", g->mode, left,
             g->mode == 1 || step ? g->catches : g->boostCount, primed, park.guestCount, done, step,
             step ? firewood(g) : 0, g->burned, g->extra);
    post(msg);
}
static void hidePark(void) {
    if (park.hwnd && IsWindowVisible(park.hwnd))
        ShowWindow(park.hwnd, SW_HIDE);
}
static BOOL showPark(void) {
    HMONITOR mon = park.game.mode ? park.monitor : focusMonitor();
    if (!park.hwnd || wide || locked || fullOn(mon))
        return FALSE;
    RECT area, r, intersection;
    if (!workArea(mon, &area))
        return FALSE;
    int active = park.game.mode != 0;
    int social = neighbors.current.kind != 0;
    int preview = park.previewUntil != 0 || recap.count ||
                  (social && !(neighbors.automatic && park.spot && park.theme == 3));
    int theme = (social || recap.count || park.tour || park.wxTour) ? 3 : park.theme;
    int light = preview && !social ? 3 : illumination;
    // Weather belongs to the resident village and its weather preview, not to the
    // season or lantern previews, the calendar replay or the forest themes.
    ULONGLONG now = GetTickCount64();
    float wxAge = 0;
    Climate *w = NULL;
    if (park.wxTour) {
        w = &park.peek;
        wxAge = (now - (park.previewUntil - WX_PREVIEW_MS)) * .001f;
        w->target = wxScript(park.wxTour - 1, wxAge, &light);
    } else if (theme == 3 && !recap.count && !park.previewUntil)
        w = &park.sky;
    if (park.wxTour && light != park.wxLight) {
        park.wxLight = light;
        park.dirty = 1;
    }
    int level = park.tour ? park.tour - 1 : recap.count ? 0 : park.growth;
    ULONGLONG age = 0;
    if (park.tour) {
        age = GetTickCount64() - (park.previewUntil - TOUR_MS);
        light = tourLightAt(age);
        if (park.tourLight != light) {
            park.tourLight = light;
            park.dirty = 1;
            wchar_t msg[] = L"tour 1";
            msg[5] += light - 1;
            post(msg);
        }
    }
    int n = min(1584, MulDiv(((active || preview) ? 720 : 496) * sceneZoom, monitorDpi(mon), 9600));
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
    POINT pos = {(active || preview) ? (lo + hi - n) / 2
                 : spot == 1         ? lo
                                     : hi - n,
                 area.bottom - s->rows},
          zero = {0};
    int seasonal = theme == 3 && !recap.count;
    int season = seasonal ? (park.tour ? park.tourSeason : park.season) : 0;
    int event = seasonal ? (park.tour ? park.tourHoliday : park.holiday) : 0;
    if (park.wxTour) {
        int shown = wxSeason[park.wxTour - 1];
        if (shown >= 0) {
            season = shown;
            event = 0;
        }
    }
    if (park.dirty) {
        Art cache = *s;
        cache.px = park.backdrop;
        cache.season = season;
        cache.moon = theme == 3 && !recap.count ? park.wxMoon : 0;
        grove(&cache, theme, light, sceneLights, recap.count ? 0 : sceneRounds);
        if (theme == 3)
            villageBase(&cache, level, sceneLights, light);
        if (seasonal)
            annualDecor(&cache, event, sceneLights);
        park.dirty = 0;
        park.veilAt = 0;
    }
    memcpy(s->px, park.backdrop, (size_t)n * s->rows * 4);
    // Reduced motion keeps a still composition, except for previews the user asked for.
    int moving = (!snow.phase || snow.phase == 3) &&
                 !(park.sky.calm && !park.previewUntil && !recap.count && !social);
    float t = active ? park.game.age : moving ? (GetTickCount64() % 3600000) * .001f : 6.5f;
    int bulbs = sceneRounds;
    if (recap.count) {
        t = (GetTickCount64() - recap.start - (ULONGLONG)recap.index * RECAP_DAY_MS) * .001f;
        int goal = recap.days[recap.index];
        bulbs = min(goal, previewLights(t * 1.5f));
    } else if (park.tour) {
        t = age * .0015f;
    } else if (park.wxTour) {
        t = wxAge; // The weather preview keeps today's lanterns.
    } else if (park.previewUntil) {
        t = (GetTickCount64() - (park.previewUntil - 10000)) * .001f;
        bulbs = previewLights(t);
    }
    float dt = park.wxClock ? (now - park.wxClock) * .001f : 99;
    park.wxClock = now;
    if (w && (social || active))
        w = park.sky.ready ? w : NULL; // An outing keeps its course; weather only sets the mood.
    // Clouds and fog drift slowly, so they are baked into a copy of the backdrop a few
    // times a second instead of being painted on every frame.
    if (w && w->ready && w->kind != WX_CLEAR && w->level > 0) {
        if (!park.veilAt || now - park.veilAt >= 250 || park.veilKind != w->kind ||
            fabsf(park.veilLevel - w->level) > .03f || w->calm) {
            Art veil = *s;
            veil.px = park.veiled;
            memcpy(park.veiled, park.backdrop, (size_t)n * s->rows * 4);
            skyVeil(&veil, w, light, t);
            park.veilAt = now;
            park.veilKind = w->kind;
            park.veilLevel = w->level;
        }
        memcpy(s->px, park.veiled, (size_t)n * s->rows * 4);
    } else
        park.veilAt = 0;
    winterSky(s, theme, light, t);
    if (theme == 3 && sceneLights) {
        hearthSmoke(s, t, light);
        festivalSky(s, bulbs, t);
    }
    if (active)
        playFrame(s, &park.actor, &park.game);
    else {
        if (social)
            encounterFrame(s, &park.actor, &neighbors.current, (GetTickCount64() - neighbors.start) * .001f);
        else if (theme == 3)
            villageLife(s, &park.actor, t, light, level, w, dt, park.wxTour ? park.wxTour - 1 : -1);
        if (theme == 3)
            mailFlight(s, t, level);
        if (theme == 3 && sceneLights)
            iceLights(s, bulbs, t);
        creatures(s, t, theme != 3);
        annualAir(s, season, event, t, sceneLights, wxAir(w));
    }
    precipitation(s, w, light, t);
    SIZE size = {n, s->rows};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    if (!UpdateLayeredWindow(park.hwnd, NULL, &pos, &size, park.dc, &zero, 0, &blend, ULW_ALPHA))
        return FALSE;
    if (!IsWindowVisible(park.hwnd))
        SetWindowPos(park.hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    return TRUE;
}
static void meetingStep(ULONGLONG now) {
    Encounter *e = &neighbors.current;
    if (!e->kind)
        return;
    if (locked || wide || park.game.mode || park.previewUntil || recap.count ||
        (snow.phase && snow.phase != 3) || fullOn(focusMonitor()) ||
        (!neighbors.demo && (tucked || !resident(e->slot[0]) || !resident(e->slot[1])))) {
        finishMeeting(0);
    } else if (now - neighbors.start >= MEETING_MS)
        finishMeeting(1);
    else if (neighbors.lastSecond != 12 - (int)((now - neighbors.start) / 1000))
        meetingReport(now);
}
static void scenePulse(int force) {
    if (neighbors.current.kind) {
        meetingStep(GetTickCount64());
        if (!neighbors.current.kind)
            force = 1;
    }
    if (recap.count) {
        if (locked || wide || park.game.mode || !sceneLights || (snow.phase && snow.phase != 3) ||
            fullOn(focusMonitor()))
            endRecap();
        else
            recapStep(GetTickCount64());
        if (!recap.count)
            force = 1;
    }
    if (park.previewUntil &&
        (GetTickCount64() >= park.previewUntil ||
         (!park.tour && !park.wxTour && (park.theme != 3 || !sceneLights)) ||
         park.game.mode || locked || wide || (snow.phase && snow.phase != 3) || fullOn(focusMonitor()))) {
        endPreview();
        force = 1;
    }
    if (force)
        park.dirty = 1;
    if (park.spot || park.game.mode || park.previewUntil || recap.count || neighbors.current.kind) {
        if (scenery && IsWindowVisible(scenery))
            ShowWindow(scenery, SW_HIDE);
        if (!showPark()) {
            hidePark();
            if (neighbors.current.kind) {
                finishMeeting(0);
                park.dirty = 1;
            }
        }
    } else {
        hidePark();
        if (park.scene.px)
            freePark();
        cabinPulse(force);
    }
    // Keep the background still during focus. No extra timer when the grove is hidden.
    int animate = (park.spot || park.previewUntil || recap.count || neighbors.current.kind) &&
                  !park.game.mode && (!snow.phase || snow.phase == 3) && park.hwnd &&
                  IsWindowVisible(park.hwnd) &&
                  !(park.sky.calm && !park.previewUntil && !recap.count && !neighbors.current.kind);
    if (animate != park.animated) {
        if (animate)
            park.animated = !!SetTimer(panel, FOREST_FRAME, park.scene.size > 880 ? 125 : 83, NULL);
        else {
            KillTimer(panel, FOREST_FRAME);
            park.animated = 0;
        }
    }
}
static void endMatch(void) {
    if (!park.game.mode)
        return;
    KillTimer(panel, PARK_FRAME);
    Outing *g = &park.game;
    int finished = elapsed7(g) >= duration7(g->mode) ? g->mode : 0;
    if (finished == WALK && park.guestCount == 2)
        visitTogether();
    g->mode = 0;
    park.autoStarted = 0;
    park.nextWalk = GetTickCount64() + 120000;
    onStage = 0;
    if (finished) {
        wchar_t msg[90];
        swprintf(msg, 90, L"match 0 0 %d 0 %d 0 %d 0 0 %d %d",
                 finished == 1 || finished == WALK ? g->catches : g->boostCount, park.guestCount, finished,
                 g->burned, g->extra);
        park.lastTenth = 0;
        post(msg);
    } else
        matchReport(1);
    scenePulse(1);
    redrawFamily();
}
static int allowedOn(HMONITOR monitor) {
    return !wide && !locked && (!snow.phase || snow.phase == 3) && !fullOn(monitor);
}
static int playAllowed(void) { return allowedOn(focusMonitor()); }
#include "invitations.h"
static void startTour(int level, int season, int holiday) {
    if (level < 0 || level > GROWTH_MAX || !park.hwnd || !playAllowed() || park.game.mode) {
        post(L"tour -1");
        return;
    }
    endPreview();
    endRecap();
    park.tourSeason = season;
    park.tourHoliday = holiday;
    park.tour = level + 1;
    park.tourLight = 0;
    park.previewUntil = GetTickCount64() + TOUR_MS;
    scenePulse(1);
    if (!park.animated) {
        endPreview();
        scenePulse(1);
        post(L"tour -1");
    }
}
// The weather preview borrows the village for 15 seconds with its own climate,
// so the resident village, its progress and its settings are untouched.
static void startWeather(int kind) {
    if (kind < 0 || kind >= WX_KINDS || !park.hwnd || !playAllowed() || park.game.mode ||
        neighbors.current.kind) {
        post(L"wxsight -1");
        return;
    }
    endPreview();
    endRecap();
    park.peek = (Climate){0};
    park.wxTour = kind + 1;
    park.wxLight = 0;
    park.previewUntil = GetTickCount64() + WX_PREVIEW_MS;
    post(L"wxsight 1");
    scenePulse(1);
    if (!park.animated) {
        endPreview();
        scenePulse(1);
        post(L"wxsight -1");
    }
}
static void beginRecap(LPCWSTR sequence) {
    int n = lstrlenW(sequence);
    if (n < 1 || n > 7 || !park.hwnd || !playAllowed() || park.game.mode || !sceneLights) {
        post(L"recap -1");
        return;
    }
    for (int i = 0; i < n; i++) {
        if (sequence[i] < L'1' || sequence[i] > L'8') {
            post(L"recap -1");
            return;
        }
    }
    endPreview();
    recap.count = n;
    recap.index = -1;
    for (int i = 0; i < n; i++)
        recap.days[i] = sequence[i] - L'0';
    recap.start = GetTickCount64();
    scenePulse(1);
    if (!park.animated) {
        endRecap();
        scenePulse(1);
        post(L"recap -1");
    }
}
static void matchFrame(void) {
    Outing *g = &park.game;
    if (!g->mode)
        return;
    ULONGLONG now = GetTickCount64();
    tick7(g, (now - park.last) * .001f);
    park.last = now;
    if (!allowedOn(park.monitor) || elapsed7(g) >= duration7(g->mode) || !showPark()) {
        endMatch();
        return;
    }
    matchReport(0);
}
// The selected snowman leads. Invite the nearest finished neighbour in the same work area.
static void startOnScreen(int mode, HMONITOR monitor) {
    if (!allowedOn(monitor) || mode < 1 || mode > WALK || !park.hwnd) {
        post(L"parkBlocked");
        return;
    }
    for (int i = 0; i < BUDDY_COUNT; i++)
        if (family[i].held) {
            post(L"parkBlocked");
            return;
        }
    // Release the previous participants before constructing the outing mask.
    if (neighbors.current.kind)
        finishMeeting(0);
    Outing game = {.mode = mode, .lastAction = -10, .guest = {{3, 0, 0, 0}, {3, 1, 0, 0}}};
    int count = 0, lead = -1, mate = -1;
    long long best = 0;
    onStage = 0;
    for (int j = 0; j < BUDDY_COUNT && !tucked; j++) {
        int i = (j + selected) % BUDDY_COUNT;
        Buddy *p = &family[i];
        if (!p->stage || p->fallen || buddyScreen(p) != monitor)
            continue;
        if (p->stage == p->parts) {
            if (lead < 0)
                lead = i;
            else {
                Buddy *first = &family[lead];
                // Compare centres, even for neighbours with different zoom factors.
                long long dr = (p->art.size - first->art.size) / 2;
                long long dx = (long long)p->x - first->x + dr, dy = (long long)p->y - first->y + dr;
                long long distance = dx * dx + dy * dy;
                if (mate < 0 || distance < best) {
                    best = distance;
                    mate = i;
                }
            }
        }
        // Hide the independent windows on this screen only for the outing.
        onStage |= 1 << i;
        stopWalk(p);
        p->response = 0;
        p->nextWalk = GetTickCount64() + 24000;
    }
    for (int k = 0; k < 2; k++) {
        int slot = k ? mate : lead;
        if (slot < 0)
            break;
        Buddy *p = &family[slot];
        game.guest[count++] = (Guest){p->parts, p->look, p->art.scarf, p->art.face};
    }
    if (count == 1 && game.guest[0].look == 1)
        game.guest[1].look = 2;
    if (park.animated) {
        KillTimer(panel, FOREST_FRAME);
        park.animated = 0;
    }
    park.autoStarted = 0;
    friends.leader = lead;
    friends.partner = mate;
    park.guestCount = count;
    park.monitor = monitor;
    endPreview();
    endRecap();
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
static void startMatch(int mode) { startOnScreen(mode, park.game.mode ? park.monitor : focusMonitor()); }
static void autoWalkPulse(void) {
    if (!park.autoWalk || park.game.mode || park.previewUntil || recap.count || neighbors.current.kind)
        return;
    ULONGLONG now = GetTickCount64();
    if (snow.phase || tucked || !playAllowed()) {
        park.nextWalk = max(park.nextWalk, now + 30000);
        return;
    }
    if (now < park.nextWalk)
        return;
    for (int i = 0; i < BUDDY_COUNT; i++)
        if (family[i].held || family[i].fallen || family[i].walking)
            return;
    startMatch(WALK);
    park.autoStarted = park.game.mode == WALK;
    park.nextWalk = now + 120000;
}
static void makePark(void) {
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = DefWindowProcW;
    wc.lpszClassName = L"SnowPause.Park.01";
    RegisterClassW(&wc);
    parkWindow = park.hwnd = makeSurface(wc.lpszClassName);
}
