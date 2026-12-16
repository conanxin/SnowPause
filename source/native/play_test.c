// Run without Win32. Exercise real game clocks and the layered-window pixel format.
#include <assert.h>
#include <stdio.h>
#include "play.h"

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
    free(base);
    free(ref);
    free(c.px);
    free(actor.px);
}
int main(void) {
    catches();
    rolling();
    int widths[] = {128, 496, 720, 1080, 1584};
    for (unsigned i = 0; i < sizeof(widths) / sizeof(widths[0]); i++)
        images(widths[i]);
    puts("OK: catches, assists, relay, fire, 90 frames across 5 sizes");
    return 0;
}
