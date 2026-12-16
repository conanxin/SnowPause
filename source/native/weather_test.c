#include <assert.h>
#include <stdio.h>
#include "weather.h"
int main(void) {
    Weather s = {.width = 720, .height = 420, .scale = 1, .count = 2, .phase = 1, .level = .86f};
    s.edges[0] = (Edge){121, 80, 440, 420, 123};
    s.edges[1] = (Edge){212, 170, 609, 381, 515};
    s.pixels = calloc(720 * 420, 4);
    seedSnow(&s);
    for (int j = 0; j < 4; j++) {
        s.style = j;
        for (int i = 0; i < 18; i++)
            drawSnow(&s, .047f);
        for (int y = 80; y < 420; y++)
            for (int x = 121; x < 440; x++)
                assert(s.pixels[y * 720 + x] == 0);
        assert(s.pixels[79 * 720 + 220] != 0);
        assert(s.pixels[169 * 720 + 531] != 0);
    }
    s.mode = 1;
    drawSnow(&s, .1f);
    for (int i = 0; i < 720 * 320; i++)
        assert(s.pixels[i] == 0);
    s.mode = 3;
    drawSnow(&s, .1f);
    for (int i = 0; i < 720 * 420; i++)
        assert(s.pixels[i] == 0);
    for (int i = 0; i < 180; i++) {
        s.mode = i % 4;
        s.phase = i % 5;
        s.style = i % 4;
        s.scale = 1 + i % 3;
        s.level = (i % 10) * .1f;
        s.edges[0] = (Edge){-140, i % 26, 400 + 3 * i, 380, i};
        drawSnow(&s, .045f);
    }
    // A white desktop needs a darker rim. A dark desktop needs a bright core.
    int previous = 0;
    for (int i = 0; i < 3; i++) {
        uint32_t px = flakeColor(2.5f, 2.f, 1.f, 1.f, i, 1.f);
        int drop = (int)(px >> 24) - (int)((px >> 16) & 255);
        assert(drop > previous + 20);
        previous = drop;
        assert((flakeColor(0.f, 2.f, 1.f, 1.f, i, 1.f) & 255) > 230);
        for (int j = 0; j <= 200; j++) {
            px = flakeColor(j * .03f, 2.25f, .75f, 1.5f, i, .84f);
            for (int k = 0; k < 3; k++)
                assert(((px >> (8 * k)) & 255) <= (px >> 24));
        }
    }
    s = (Weather){.pixels = s.pixels,
                  .width = 72,
                  .height = 400,
                  .phase = 1,
                  .count = 1,
                  .side = -1,
                  .scale = 1,
                  .contrast = 1};
    s.edges[0] = (Edge){0, 50, 72, 300, 17};
    seedSnow(&s);
    for (int i = 0; i < 36; i++) {
        drawSnow(&s, .06f);
        for (int j = 72 * 50; j < 72 * 300; j++)
            assert(!s.pixels[j]);
    }
    s.phase = 3;
    s.level = 1;
    drawSnow(&s, .06f);
    for (int i = 0; i < 72 * 400; i++)
        assert(!s.pixels[i]);
    free(s.pixels);
    puts("OK: 4 types, occlusion, overlapping edges, bottom-only, hidden, bounds, contrast, premultiplied "
         "pixels, side masks");
}
