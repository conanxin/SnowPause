// Run without Win32. Exercise real game clocks and the layered-window pixel format.
#include <assert.h>
#include <stdio.h>
#include "social.h"

static Outing game(int n) {
    return (Outing){.mode = n, .lastAction = -10, .guest = {{2, 1, 3, 1}, {3, 2, 2, 2}}};
}

static void catches(void) {
    assert(throwProgress(.52f) == 0 && throwProgress(1.68f) == 1);
    assert(arc7(.5f) == 1 && arc7(0) == 0 && arc7(1) == 0);
    Outing o = game(1);
    for (int i = 0; i < 6; i++) {
        assert(target7(&o) == i);
        assert(join7(&o));
        tick7(&o, .3f);
        assert(!join7(&o)); // Cannot score twice by pressing again.
        tick7(&o, impact7(i) - o.age - .03f);
        assert(o.catches == i);
        tick7(&o, .12f);
        assert(o.catches == i + 1 && armed7(&o, i));
        if (i)
            assert(armed7(&o, i - 1));
    }
    tick7(&o, .3f);
    assert(!join7(&o));
    tick7(&o, 3);
    assert(o.catches == 6 && !join7(&o));
    o = game(1);
    tick7(&o, 1.7f);
    assert(join7(&o) && !armed7(&o, 0) && armed7(&o, 1));
    tick7(&o, 5); // Missing frames must not skip or repeat a catch.
    assert(o.catches == 1);
}
static void rolling(void) {
    assert(roller7(0).radius == 14 && roller7(12).radius == 47);
    assert(roller7(4).x == 432 && roller7(8).x == 288);
    Ball prev = roller7(0);
    for (int i = 1; i <= 1200; i++) {
        Ball b = roller7(i * .01f);
        assert(b.radius >= prev.radius && fabsf(b.radius + b.y - 224) < .001f);
        assert(fabsf(b.angle - prev.angle) < .05f && fabsf(b.x - prev.x) < .6f);
        prev = b;
    }
    Outing a = game(2), b = game(2);
    assert(join7(&a) && join7(&b));
    tick7(&a, .05f);
    assert(!join7(&a));
    tick7(&a, 1.95f);
    for (int i = 0; i < 120; i++)
        tick7(&b, 1.f / 60);
    assert(a.path > 2.8f && fabsf(a.path - b.path) < .0001f);
    assert(join7(&a));
    tick7(&a, 9);
    assert(a.path > 12 && a.age < 12 && !join7(&a));
}
static void images(int width) {
    int h = (width * PARK_H + 360) / 720, w = (width * 160 + 360) / 720;
    size_t n = (size_t)width * h;
    Art c = {.size = width, .rows = h, .scale = width / 720.f, .px = calloc(n, 4)};
    Art actor = {.size = w, .scale = w / 180.f, .px = calloc(w * w, 4)};
    uint32_t *base = malloc(n * 4), *ref = malloc(n * 4);
    assert(c.px && actor.px && base && ref);
    for (int theme = 0; theme < 3; theme++) {
        grove(&c, theme, theme + 1, 1, 8);
        assert(c.px[0] == 0 && c.px[n - 1] == 0 && (c.px[width * (h / 2) + width / 2] >> 24) == 255);
        if (theme)
            assert(memcmp(base, c.px, n * 4));
        memcpy(base, c.px, n * 4);
        float sample[] = {.5f, 4.2f, 7.2f, 8.f, 10.4f, 12.8f, 16.4f, 20.9f, 21.8f, 32.7f};
        for (int j = 0; j < 10; j++) {
            memcpy(c.px, base, n * 4);
            Outing walk = game(WALK);
            walk.armed = 3;
            walk.extra = 2;
            walk.lastAction = sample[j] - .6f;
            tick7(&walk, sample[j]);
            winterSky(&c, theme, theme + 1, walk.age);
            playFrame(&c, &actor, &walk);
            assert(memcmp(base, c.px, n * 4));
            for (size_t i = 0; i < n; i++)
                for (int b = 0; b < 24; b += 8)
                    assert(((c.px[i] >> b) & 255) <= (c.px[i] >> 24));
        }
        for (int mode = 1; mode <= 3; mode++) {
            for (int action = 0; action < 2; action++) {
                memcpy(c.px, base, n * 4);
                Outing o = game(mode);
                tick7(&o, mode == 1 ? 1.46f : 4.5f);
                if (action)
                    assert(join7(&o));
                tick7(&o, .39f);
                playFrame(&c, &actor, &o);
                if (action)
                    assert(memcmp(ref, c.px, n * 4));
                else
                    memcpy(ref, c.px, n * 4);
                for (size_t i = 0; i < n; i++)
                    for (int j = 0; j < 24; j += 8)
                        assert(((c.px[i] >> j) & 255) <= (c.px[i] >> 24));
            }
        }
    }
    Guest users[] = {{3, 0, 0, 0}, {2, 1, 2, 0}, {3, 2, 1, 1}, {3, 1, 3, 2}};
    for (int light = 1; light <= 3; light++) {
        grove(&c, 3, light, 1, 8);
        villageBase(&c, 0, 1, light);
        memcpy(base, c.px, n * 4);
        for (int v = 0; v < 3; v++) {
            float time = 4 + 6 * v;
            memcpy(c.px, base, n * 4);
            hearthSmoke(&c, time, light);
            memcpy(ref, c.px, n * 4);
            residents(&c, &actor, users, 0, 3, v, light, time, 0);
            assert((memcmp(c.px, ref, n * 4) == 0) == (light == 3));
            memcpy(ref, c.px, n * 4);
            for (int count = 0; count <= 8; count++) {
                uint32_t *previous = malloc(n * 4);
                memcpy(previous, c.px, n * 4);
                memcpy(c.px, ref, n * 4);
                festivalSky(&c, count, 5.05f);
                assert((memcmp(ref, c.px, n * 4) != 0) == (count >= 4));
                iceLights(&c, count, time);
                assert((memcmp(previous, c.px, n * 4) != 0) == (count > 0));
                for (size_t i = 0; i < n; i++)
                    for (int b = 0; b < 24; b += 8)
                        assert(((c.px[i] >> b) & 255) <= (c.px[i] >> 24));
                free(previous);
            }
        }
    }
    // Each addition must visibly change a real frame at every zoom.
    for (int light = 1; light <= 3; light++) {
        for (int stage = 0; stage <= GROWTH_MAX; stage++) {
            grove(&c, 3, light, 1, 0);
            villageBase(&c, stage, 1, light);
            mailFlight(&c, 13, stage);
            if (stage)
                assert(memcmp(base, c.px, n * 4) != 0);
            memcpy(base, c.px, n * 4);
            for (int j = 0; j < 9; j++) {
                float times[] = {0, 5.6f, 7, 9, 13, 16, 18.6f, 22, 34};
                float t = times[j];
                memcpy(c.px, base, n * 4);
                residents(&c, &actor, users, 0, 3, 1, light, t, stage);
                mailFlight(&c, t, stage);
                for (size_t i = 0; i < n; i++)
                    for (int b = 0; b < 24; b += 8)
                        assert(((c.px[i] >> b) & 255) <= (c.px[i] >> 24));
            }
        }
    }
    for (int k = 1; k <= 3; k++)
        for (int pair = 0; pair < 2; pair++) {
            Encounter e = {.kind = k,
                           .slot = {pair ? 3 : 0, pair ? 1 : 3},
                           .nature = {k % 3, (k + 1) % 3},
                           .bond = pair ? 5 : 0,
                           .guest = {{pair ? 2 : 3, 0, 2, 1}, {3, 1, 1, 0}}};
            for (int j = 0; j <= 24; j++) {
                memset(c.px, 0, n * 4);
                encounterFrame(&c, &actor, &e, j * .5f);
                int covered = 0;
                for (size_t i = 0; i < n; i++) {
                    if (c.px[i])
                        covered++;
                    for (int ch = 0; ch < 24; ch += 8)
                        assert(((c.px[i] >> ch) & 255) <= (c.px[i] >> 24));
                }
                assert(covered > 8);
            }
        }
    free(base);
    free(ref);
    free(c.px);
    free(actor.px);
}
static void journey(void) {
    Outing o = game(WALK);
    assert(chapter(&o) == MEET && !join7(&o) && assist(&o, MEET));
    tick7(&o, 3.9f);
    assert(!assist(&o, MEET));
    tick7(&o, .2f);
    assert(chapter(&o) == INVITE && !assist(&o, MEET));
    assert(assist(&o, INVITE) && armed7(&o, 0));
    tick7(&o, 4.f);
    assert(chapter(&o) == VOLLEY && !assist(&o, INVITE) && !assist(&o, VOLLEY));
    tick7(&o, 1.8f);
    assert(o.catches == 1 && assist(&o, VOLLEY));
    tick7(&o, 3);
    assert(chapter(&o) == GATHER && o.catches == 2 && !assist(&o, VOLLEY));
    assert(firewood(&o) == 0 && assist(&o, GATHER) && !assist(&o, GATHER));
    tick7(&o, 3.2f);
    assert(firewood(&o) == 2 && assist(&o, GATHER));
    tick7(&o, 1);
    assert(firewood(&o) == 4 && assist(&o, GATHER));
    tick7(&o, 1);
    assert(firewood(&o) == 5 && !assist(&o, GATHER));
    tick7(&o, 4);
    assert(chapter(&o) == WARM && !assist(&o, GATHER));
    for (int i = 5; i > 0; i--) {
        assert(firewood(&o) == i && assist(&o, WARM));
        tick7(&o, .5f);
    }
    assert(!assist(&o, WARM) && firewood(&o) == 0);
    tick7(&o, 12);
    assert(!assist(&o, WARM) && elapsed7(&o) >= duration7(o.mode));
    o = game(WALK);
    tick7(&o, 22);
    assert(o.catches == 0 && firewood(&o) == 2 && assist(&o, WARM));
    tick7(&o, 11);
    assert(firewood(&o) == 1 && !assist(&o, WARM));
    o = game(WALK);
    tick7(&o, 22);
    assert(assist(&o, WARM));
    tick7(&o, .30f);
    assert(assist(&o, WARM) && lastLanding(&o) < 0);
    tick7(&o, .20f);
    assert(fabsf(lastLanding(&o) - 22.46f) < .0001f);
    tick7(&o, .3f);
    assert(fabsf(lastLanding(&o) - 22.76f) < .0001f && firewood(&o) == 0);
    o = game(WALK);
    tick7(&o, WALK_END - .20f);
    assert(!assist(&o, WARM) && firewood(&o) == 2);
}

// Village weather: one state machine for desktop, preview and tests.
static Climate weatherFor(int kind) {
    Climate w = {.target = kind};
    for (int i = 0; i < 4; i++)
        w.awake[i] = 1;
    return w;
}
static void run(Climate *w, float seconds, int light, float *largest) {
    for (int f = 0; f < (int)(seconds * 30 + .5f); f++) {
        float before[4];
        memcpy(before, w->shelter, sizeof before);
        climateStep(w, 1 / 30.f, light, 0, 3);
        for (int i = 0; i < 4; i++) {
            float d = fabsf(w->shelter[i] - before[i]);
            assert(w->shelter[i] >= 0 && w->shelter[i] <= 1 && w->brolly[i] >= 0 && w->brolly[i] <= 1);
            if (largest && d > *largest)
                *largest = d;
        }
        assert(w->level >= 0 && w->level <= 1);
    }
}
static void climates(void) {
    float jump = 0;
    // Spring rain: umbrellas open, nobody goes in, umbrellas close after it stops.
    Climate w = weatherFor(WX_CLEAR);
    climateStep(&w, 0, 1, 0, 3);
    assert(w.ready && w.kind == WX_CLEAR && w.level == 0 && !w.shelter[0] && !w.brolly[0]);
    w.target = WX_RAIN;
    run(&w, 5, 1, &jump);
    assert(w.kind == WX_RAIN && w.level == 1);
    for (int i = 0; i < 4; i++)
        assert(w.shelter[i] == 0 && w.brolly[i] == 1);
    w.target = WX_CLEAR;
    run(&w, .5f, 1, &jump);
    assert(w.kind == WX_RAIN && w.level < 1 && w.brolly[0] > 0);
    run(&w, 4, 1, &jump);
    assert(w.kind == WX_CLEAR && w.brolly[0] == 0 && w.shelter[0] == 0);
    // Summer storm: walk to the door with an umbrella, go in, wait, come out again.
    w.target = WX_STORM;
    run(&w, 1.5f, 1, &jump);
    assert(w.shelter[1] > 0 && w.shelter[1] < WX_DOOR && w.brolly[1] > 0);
    run(&w, 6, 1, &jump);
    for (int i = 0; i < 4; i++)
        assert(w.shelter[i] == 1 && w.brolly[i] == 0 && w.host[i] == i);
    w.target = WX_CLEAR;
    run(&w, .8f, 1, &jump);
    assert(w.shelter[0] == 1); // Still raining hard enough: wait inside.
    run(&w, 6, 1, &jump);
    for (int i = 0; i < 4; i++)
        assert(w.shelter[i] == 0);
    assert(jump <= 1 / (30 * WX_WALK) + 1e-5f); // No popping between frames.
    // Fog keeps people outdoors; it is drawn and slows them down, nothing more.
    w.target = WX_FOG;
    run(&w, 4, 1, NULL);
    assert(w.kind == WX_FOG && !w.shelter[2] && !w.brolly[2] && wxAir(&w) < .5f && wxAir(&w) > 0);
    // Winter blizzard: the guest joins the host by the host's hearth.
    w.target = WX_SNOW;
    run(&w, 2.3f, 1, NULL); // Fog clears first, then the snow sets in.
    assert(w.kind == WX_SNOW && w.host[3] == 0 && w.host[1] == 1);
    run(&w, 6, 1, NULL);
    assert(w.shelter[3] == 1 && w.host[3] == 0 && wxAir(&w) == 0);
    // The host only changes outdoors, so nobody is moved between houses mid-walk.
    w.target = WX_STORM;
    run(&w, 1.2f, 1, NULL);
    assert(w.host[3] == 0);
    w.target = WX_CLEAR;
    run(&w, 9, 1, NULL);
    assert(w.shelter[3] == 0);
    run(&w, .1f, 1, NULL);
    assert(w.host[3] == 3);
    // Night and morning: everyone indoors at night; at dawn the sleepers stay in.
    run(&w, 5, 3, NULL);
    for (int i = 0; i < 4; i++)
        assert(w.shelter[i] == 1);
    w.awake[1] = w.awake[2] = 0;
    run(&w, 5, 2, NULL);
    assert(w.shelter[0] == 0 && w.shelter[3] == 0 && w.shelter[1] == 1 && w.shelter[2] == 1);
    // A long gap (focus, lock, hidden village) or reduced motion jumps to the present.
    w = weatherFor(WX_CLEAR);
    climateStep(&w, 0, 1, 0, 3);
    w.target = WX_STORM;
    climateStep(&w, 40, 1, 0, 3);
    assert(w.level == 1 && w.shelter[0] == 1 && w.brolly[0] == 0);
    w.target = WX_RAIN;
    w.calm = 1;
    climateStep(&w, 1 / 30.f, 1, 0, 3);
    assert(w.kind == WX_RAIN && w.level == 1 && w.shelter[0] == 0 && w.brolly[0] == 1);
    w.target = 9; // Unknown kinds fall back to clear.
    climateStep(&w, 1 / 30.f, 1, 0, 3);
    assert(w.kind == WX_CLEAR && w.brolly[0] == 0);
    // Preview script: weather from 1 s to 8.5 s, a clear night turns to dawn at 8 s.
    int light = 0;
    assert(wxScript(WX_RAIN, .5f, &light) == WX_CLEAR && light == 1);
    assert(wxScript(WX_STORM, 4, &light) == WX_STORM && wxScript(WX_FOG, 9, &light) == WX_CLEAR);
    assert(wxScript(WX_CLEAR, 2, &light) == WX_CLEAR && light == 3);
    wxScript(WX_CLEAR, 9, &light);
    assert(light == 2);
    // The whole storm preview fits: in by about 6 s, out again before 15 s.
    for (int kind = WX_RAIN; kind < WX_KINDS; kind++) {
        Climate p = weatherFor(WX_CLEAR);
        float inside = -1, outside = -1;
        for (int f = 0; f <= 450; f++) {
            float t = f / 30.f;
            p.target = wxScript(kind, t, &light);
            climateStep(&p, f ? 1 / 30.f : 0, light, 0, 3);
            if (p.shelter[0] == 1 && inside < 0)
                inside = t;
            if (inside >= 0 && p.shelter[0] == 0 && outside < 0)
                outside = t;
        }
        if (wxHeavy(kind))
            assert(inside > 0 && inside < 7 && outside > inside && outside < 15);
        else
            assert(inside < 0 && p.shelter[0] == 0);
        assert(p.kind == WX_CLEAR && p.brolly[0] == 0);
    }
}
// Weather never paints outside the landscape, keeps premultiplied pixels and
// changes the picture for every kind at every zoom.
static void skies(int width) {
    int h = (width * PARK_H + 360) / 720, a = (width * 160 + 360) / 720;
    size_t n = (size_t)width * h;
    Art c = {.size = width, .rows = h, .scale = width / 720.f, .px = calloc(n, 4)};
    Art actor = {.size = a, .scale = a / 180.f, .px = calloc((size_t)a * a, 4)};
    uint32_t *base = malloc(n * 4), *plain = malloc(n * 4);
    Guest users[] = {{3, 0, 0, 0}, {2, 1, 2, 0}, {3, 2, 1, 1}, {3, 1, 3, 2}};
    int present[] = {1, 1, 1, 1};
    for (int season = 0; season < 4; season++)
        for (int light = 1; light <= 3; light++) {
            c.season = season;
            c.moon = light == 3 ? 1 + season * 25 : 0;
            grove(&c, 3, light, 1, 0);
            villageBase(&c, 5, 1, light);
            memcpy(base, c.px, n * 4);
            for (int kind = 0; kind < WX_KINDS; kind++) {
                Climate w = weatherFor(kind);
                if (light == 3)
                    w.awake[1] = 0;
                climateStep(&w, 0, light, 0, 3);
                for (int k = 0; k < 2; k++) {
                    float t = 3.3f + 7.1f * k;
                    memcpy(c.px, base, n * 4);
                    residents(&c, &actor, users, 0, 3, 1, light, t, 0);
                    memcpy(plain, c.px, n * 4);
                    memcpy(c.px, base, n * 4);
                    skyVeil(&c, &w, light, t);
                    homeGlow(&c, &w, present, light, 1, t);
                    residentsIn(&c, &actor, users, 0, 3, 1, light, t, 0, &w);
                    precipitation(&c, &w, light, t);
                    if (kind || light == 3)
                        assert(memcmp(plain, c.px, n * 4) != 0);
                    for (size_t i = 0; i < n; i++)
                        for (int ch = 0; ch < 24; ch += 8)
                            assert(((c.px[i] >> ch) & 255) <= (c.px[i] >> 24));
                    // Rain, fog and snow are masked by the scene: the transparent
                    // desktop around the landscape stays exactly as it was.
                    memcpy(c.px, base, n * 4);
                    skyVeil(&c, &w, light, t);
                    precipitation(&c, &w, light, t);
                    for (size_t i = 0; i < n; i++)
                        if (!(base[i] >> 24))
                            assert(!c.px[i]);
                }
            }
        }
    // A moon phase changes only the night sky.
    c.season = 0;
    c.moon = 1;
    grove(&c, 3, 3, 1, 0);
    memcpy(base, c.px, n * 4);
    c.moon = 51;
    grove(&c, 3, 3, 1, 0);
    assert(memcmp(base, c.px, n * 4) != 0);
    c.moon = 1;
    grove(&c, 3, 1, 1, 0);
    memcpy(base, c.px, n * 4);
    c.moon = 51;
    grove(&c, 3, 1, 1, 0);
    assert(memcmp(base, c.px, n * 4) == 0);
    free(base);
    free(plain);
    free(c.px);
    free(actor.px);
}
int main(void) {
    assert(previewLights(0) == 1 && previewLights(2) == 4 && previewLights(4.6f) == 8 &&
           previewLights(11) == 8);
    assert(awakeAt(0, 6) && !awakeAt(0, 20) && awakeAt(1, 8) && !awakeAt(1, 22) && awakeAt(2, 0) &&
           !awakeAt(2, 1) && awakeAt(2, 23));
    assert(preferredPlan(SUNNY, 0) == DROP_IN && preferredPlan(KIND, 0) == EXCHANGE &&
           preferredPlan(QUIET, 0) == STROLL);
    assert(preferredPlan(SUNNY, 2) != DROP_IN);
    puts("OK: independent hours, favorite invitations, 750 encounter frames including reversed pairs");
    journey();
    catches();
    rolling();
    int widths[] = {128, 496, 720, 1080, 1584};
    for (unsigned i = 0; i < sizeof(widths) / sizeof(widths[0]); i++)
        images(widths[i]);
    climates();
    for (unsigned i = 0; i < sizeof(widths) / sizeof(widths[0]); i++)
        skies(widths[i]);
    puts("OK: rain, storm, fog, blizzard, night and dawn climate; preview timeline; 600 weather frames "
         "masked to the landscape across 5 sizes");
    puts("OK: catches, assists, relay, fire, trail, wood limits, 240 activity + 405 village + 810 growth "
         "frames across 5 "
         "sizes");
    return 0;
}
