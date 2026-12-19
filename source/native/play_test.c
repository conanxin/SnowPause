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
    puts("OK: catches, assists, relay, fire, trail, wood limits, 240 activity + 405 village + 810 growth "
         "frames across 5 "
         "sizes");
    return 0;
}
