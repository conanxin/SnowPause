#include <assert.h>
#include <stdio.h>
#include "weather.h"
#include "sculpt.h"
#include "village.h"
int main(void) {
    Weather s = {.width = 720, .height = 420, .scale = 1, .count = 2, .phase = 1, .level = .86f};
    s.edges[0] = (Edge){121, 80, 440, 420, 123};
    s.edges[1] = (Edge){212, 170, 609, 381, 515};
    s.pixels = calloc(720 * 420, 4);
    seedSnow(&s);
    for (int j = 0; j < 5; j++) {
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
    s.puffs[0] = (Puff){220, 68, 0, 0, .65f, 1, 123};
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
        s.style = i % 5;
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
    // A single landing, a window move, a sweep, pause and a new session.
    memset(&s.drifts, 0, sizeof s.drifts);
    s.side = 0;
    s.phase = 1;
    s.width = 360;
    s.height = 280;
    s.count = 1;
    s.level = .85f;
    s.scale = 1;
    s.mode = 0;
    s.edges[0] = (Edge){40, 100, 240, 230, 213};
    resetDrifts(&s);
    seedSnow(&s);
    for (int i = 0; i < MAX_FLAKES; i++)
        s.flakes[i].y = -90;
    s.flakes[0] = (Particle){140, 89, .95f, .5f, 0, 0};
    drawSnow(&s, .16f);
    Shelf edge = shelf(&s, s.edges[0], 19);
    assert(edge.bank->excess[27] + edge.bank->excess[28] > 0);
    float before = snowHeight(&s, &edge, 140);
    s.edges[0].l += 20;
    s.edges[0].r += 20;
    edge = shelf(&s, s.edges[0], 19);
    assert(fabsf(snowHeight(&s, &edge, 160) - before) < .001f);
    pointerAt(&s, 10, 96, .05f);
    pointerAt(&s, 160, 96, .05f);
    drawSnow(&s, .045f);
    assert(snowHeight(&s, &edge, 160) < before * .5f && s.puffNext > 0);
    s.phase = 2;
    float paused = s.elapsed;
    drawSnow(&s, .16f);
    assert(s.elapsed == paused);
    resetDrifts(&s);
    assert(!s.drifts[0].seen);
    s.phase = 1;
    s.elapsed = 10;
    s.level = .92f;
    drawSnow(&s, .046f);
    unsigned n = s.chunkNext;
    s.edges[0].l += 3;
    s.edges[0].r += 3;
    drawSnow(&s, .046f);
    assert(s.chunkNext == n);
    s.edges[0].l += 96;
    s.edges[0].r += 96;
    drawSnow(&s, .046f);
    assert(s.chunkNext > n);
    s.phase = 2;
    s.count = 2;
    s.edges[0] = (Edge){180, 120, 360, 280, 13};
    s.edges[1] = (Edge){0, 0, 360, 280, 37};
    memset(s.puffs, 0, sizeof(s.puffs));
    s.puffs[0] = (Puff){80, 70, 0, 0, .65f, 1, 13};
    s.puffs[1] = (Puff){220, 170, 0, 0, .65f, 1, 13};
    drawSnow(&s, .02f);
    assert(s.pixels[70 * 360 + 80] != 0 && s.pixels[170 * 360 + 220] == 0);
    // An airborne chunk crosses two ledges in one update. Catch it at the
    // uppermost visible surface regardless of the window enumeration order.
    resetDrifts(&s);
    s.tick = 1;
    s.level = .46f;
    s.phase = 1;
    s.style = 0;
    s.edges[0] = (Edge){0, 206, 340, 280, 43};
    s.edges[1] = (Edge){10, 122, 258, 190, 27};
    Shelf shelves[] = {shelf(&s, s.edges[0], 19), shelf(&s, s.edges[1], 19)};
    Puff hit = {157, 220, 0, 0, 1, 1, 19, 4};
    assert(landChunk(&s, &hit, 123, 90, shelves, 2) && hit.life == 0);
    assert(snowHeight(&s, shelves + 1, 130) > snowHeight(&s, shelves + 1, 45) + 1);
    for (int i = 0; i < shelves[0].samples; i++)
        assert(!shelves[0].bank->excess[i]);
    hit = (Puff){157, 220, 0, 0, 1, 1, 27, 4};
    assert(landChunk(&s, &hit, 123, 90, shelves, 2));
    hit = (Puff){157, 142, 0, 0, 1, 1, 19, 4};
    s.edges[0].t = 55;
    assert(!landChunk(&s, &hit, 123, 90, shelves, 2)); // occluded
    s.edges[0].t = 206;
    s.phase = 2;
    assert(!landChunk(&s, &hit, 123, 90, shelves, 2));
    s.phase = 1;
    s.style = 3;
    float *a = shelves[0].bank->excess;
    a[4] = 3;
    a[5] = 0;
    windDrift(&s, shelves, .1f);
    assert(a[4] < 3 && a[5] > 0 && fabsf(a[4] + a[5] - 3) < .001f);
    // End-to-end gravity, no seeded flake, real time step and a lower shelf.
    resetDrifts(&s);
    s.style = 0;
    s.count = 2;
    s.mouseValid = 0;
    for (int i = 0; i < MAX_FLAKES; i++)
        s.flakes[i].y = -500;
    s.puffs[MAX_PUFFS / 2] = (Puff){120, 8, 0, 0, 2.75f, 1, 68, 4};
    for (int i = 0; i < 20; i++)
        drawSnow(&s, .042f);
    Shelf lower = shelf(&s, s.edges[1], 19);
    assert(!s.puffs[MAX_PUFFS / 2].life && lower.bank->excess[(int)sampleIndex(&lower, 120)] > 1);
    Art art = {.px = s.pixels, .size = 180, .scale = 1};
    for (int k = 0; k < 3; k++)
        for (int n = 2; n <= 3; n++) {
            drawSculpt(&art, n, n, k, 0, 0, 0);
            assert((art.px[125 * 180 + 90] >> 24) > 200);
            assert(!art.px[0]);
            drawSculpt(&art, n, n, k, 0, 0, .8f);
        }
    drawSculpt(&art, 3, 3, 0, 0, 0, 0);
    uint32_t baseArt[180 * 180];
    memcpy(baseArt, art.px, sizeof baseArt);
    art.scarf = 2;
    drawSculpt(&art, 3, 3, 0, 0, 0, 0);
    assert(memcmp(baseArt, art.px, sizeof baseArt));
    art.scarf = 0;
    art.face = 2;
    drawSculpt(&art, 3, 3, 0, 0, 0, 0);
    assert(memcmp(baseArt, art.px, sizeof baseArt));
    art.face = 0;
    art.gazeX = 1;
    drawSculpt(&art, 3, 3, 0, 0, 0, 0);
    assert(memcmp(baseArt, art.px, sizeof baseArt));
    art.gazeX = 0;
    art.blink = 1;
    drawSculpt(&art, 3, 3, 0, 0, 0, 0);
    assert(memcmp(baseArt, art.px, sizeof baseArt));
    assert(snowfall(0) < .2f && snowfall(.7f) > .99f && snowfall(1) < .3f);
    assert(gale(0) == 0 && gale(.72f) > .99f && gale(1) == 0);
    s.style = 4;
    s.level = .7f;
    s.front = 0;
    drawSnow(&s, .08f);
    float front = s.front;
    assert(front > 0 && front < s.level);
    s.phase = 2;
    drawSnow(&s, .15f);
    assert(s.front == front);
    Art scenery = {.px = s.pixels, .size = 352, .scale = 1};
    size_t bytes = 352 * 176 * sizeof(uint32_t);
    uint32_t *prev = malloc(bytes);
    renderVillage(&scenery, 0, 0, 1);
    memcpy(prev, scenery.px, bytes);
    renderVillage(&scenery, 1, 0, 1);
    assert(memcmp(prev, scenery.px, bytes));
    memcpy(prev, scenery.px, bytes);
    renderVillage(&scenery, 1, 1, 1);
    assert(memcmp(prev, scenery.px, bytes));
    renderVillage(&scenery, 1, 8, 1);
    memcpy(prev, scenery.px, bytes);
    renderVillage(&scenery, 1, 9, 1);
    assert(!memcmp(prev, scenery.px, bytes));
    free(prev);
    // An interior peak settles symmetrically, preserving the total residual.
    resetDrifts(&s);
    s.phase = 1;
    s.level = .86f;
    s.tick = 1;
    Shelf roof = shelf(&s, (Edge){22, 102, 382, 192, 83}, 19);
    float *ridge = roof.bank->excess;
    ridge[41] = 6;
    slump(&s, &roof, .045f);
    assert(ridge[41] < 6 && ridge[40] > 0 && fabsf(ridge[40] - ridge[42]) < 1e-5f);
    assert(fabsf(ridge[40] + ridge[41] + ridge[42] - 6) < 1e-5f);
    s.phase = 2;
    float stopped = ridge[41];
    slump(&s, &roof, .2f);
    assert(ridge[41] == stopped);
    // Preserve the entire profile in normalized coordinates, including dents.
    for (int i = 0; i < roof.samples; i++)
        ridge[i] = -2 + 5.f * i / (roof.samples - 1);
    Shelf resized = shelf(&s, (Edge){22, 102, 220, 192, 83}, 19);
    assert(resized.samples < roof.samples);
    for (int i = 0; i < resized.samples; i++)
        assert(fabsf(ridge[i] - (-2 + 5.f * i / (resized.samples - 1))) < .0001f);
    for (int i = 0; i < 4; i++)
        ridge[i] = 6;
    unsigned prevChunks = s.chunkNext;
    overhang(&s, &resized, 0);
    assert(s.chunkNext == prevChunks);
    s.phase = 1;
    s.edges[0] = (Edge){10, 45, 60, 110, 78};
    overhang(&s, &resized, 1);
    assert(s.chunkNext == prevChunks);
    overhang(&s, &resized, 0);
    assert(s.chunkNext == prevChunks + 1 && ridge[0] < 6);
    Puff *slide = &s.puffs[MAX_PUFFS / 2 + prevChunks % (MAX_PUFFS / 2)];
    assert(slide->chunk && slide->dx < 0 && slide->origin == 83);
    for (int i = 0; i < 4; i++)
        ridge[resized.samples - 1 - i] = 6;
    overhang(&s, &resized, 0);
    assert(s.chunkNext == prevChunks + 2);
    assert(s.puffs[MAX_PUFFS / 2 + (prevChunks + 1) % (MAX_PUFFS / 2)].dx > 0);
    for (int light = 1; light <= 3; light++) {
        renderVillage(&scenery, 1, 2, 1);
        paintSky(&scenery, light);
        assert(scenery.px[(light == 2 ? 53 : 31) * 352 + (light == 3 ? 77 : 86)] >> 24);
    }
    free(s.pixels);
    puts("OK: slope, resize, overhang, day/night, 5 types, gust, gaze, blink, lights, tracks, occlusion, "
         "overlapping edges, bottom-only, hidden, "
         "bounds, contrast, premultiplied "
         "pixels, side masks");
}
