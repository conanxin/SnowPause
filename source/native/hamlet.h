// The winter village shares the park's 720 x 260 coordinate system.
#pragma once
#include "play.h"
static const float homeX[] = {207, 304, 412, 510};
static const float homeY[] = {176, 156, 160, 180};
static const float homeScale[] = {.94f, 1.11f, .89f, 1.f};
static void winterHomes(Art *c, int lights, int light) {
    const unsigned color[] = {0xb84732, 0x177576, 0xa86b30, 0x64529b};
    unsigned snow = light == 1 ? 0xf8fdff : light == 2 ? 0xffe4d7 : 0xd9eeff;
    for (int i = 1; i < 4; i += 2)
        spruce(c, homeX[i] - 49, 166, .74f, 0, 0);
    spruce(c, 361, 166, .91f, lights, 1);
    for (int i = 0; i < 4; i++) {
        float x = homeX[i], y = homeY[i], k = homeScale[i];
        unsigned wood = color[i], edge = mixRGB(wood, 0x131931, .51f);
        int lit = lights && (light != 1 || i % 2 == 0);
        oval(c, x + 5, y, 51 * k, 7 * k, snow, 0x799ac0, 1);
        stroke(c, x + 21 * k, y - 65 * k, x + 21 * k, y - 39 * k, 5 * k, 0x71393a);
        stroke(c, x + 16 * k, y - 66 * k, x + 26 * k, y - 66 * k, 2.7f * k, snow);
        for (int j = 0; j < 8; j++) {
            float yy = y - k * (3 + 4 * j);
            stroke(c, x - 31 * k, yy, x + 38 * k, yy, 2.65f * k, edge);
            stroke(c, x - 32 * k, yy - k, x + 29 * k, yy - k, 1.45f * k, wood);
        }
        for (int j = 0; j <= 31; j++) {
            float yy = y - k * (63 - j);
            stroke(c, x - j * k, yy, x + j * k, yy, 1.35f * k, j % 5 ? wood : edge);
        }
        for (int j = 0; j < 16; j++)
            stroke(c, x + j * k, y - 63 * k, x + (33 + j) * k, y - 30 * k, 2.1f * k,
                   mixRGB(snow, 0x5281bd, .25f));
        for (int d = -1; d <= 1; d += 2) {
            stroke(c, x, y - 61 * k, x + 35 * k * d, y - 26 * k, 4 * k, edge);
            stroke(c, x, y - 66 * k, x + 36 * k * d, y - 31 * k, 4.8f * k, snow);
            for (int j = 0; j < 8; j++)
                oval(c, x + d * j * 5 * k, y - (66 - j * 5) * k, 5 * k, (4.4f + 1.3f * sinf(j + i)) * k,
                     0xffffff, snow, 1);
            float wx = x + 20 * k * d, wy = y - 17 * k;
            stroke(c, wx, wy - 2 * k, wx, wy + 2 * k, 8 * k, edge);
            stroke(c, wx, wy - 2 * k, wx, wy + 2 * k, 6 * k, lit ? 0xffca5c : 0x89bed7);
            if (lit)
                glow(c, wx, wy, 15 * k, 0xffb244);
            stroke(c, wx, wy - 7 * k, wx, wy + 7 * k, .86f * k, edge);
            stroke(c, wx - 6 * k, wy, wx + 6 * k, wy, .86f * k, edge);
            stroke(c, wx - 7 * k, wy + 9 * k, wx + 7 * k, wy + 9 * k, 1.6f * k, snow);
        }
        oval(c, x, y - 41 * k, 7 * k, 7 * k, edge, edge, 1);
        oval(c, x, y - 41 * k, 5 * k, 5 * k, lit ? 0xfff8ac : snow, lit ? 0xff9229 : 0x638eb8, 1);
        stroke(c, x, y - 5 * k, x, y - 18 * k, 8 * k, edge);
        stroke(c, x, y - 5 * k, x, y - 18 * k, 6 * k, 0x24394a);
        oval(c, x + 3 * k, y - 10 * k, 1.5f * k, 1.5f * k, 0xffda69, 0xeab26c, 1);
        stroke(c, x - 11 * k, y, x + 11 * k, y, 1.8f * k, snow);
        if (lit)
            oval(c, x, y + 3, 18, 4, 0xffc477, 0xf5b364, .48f);
        for (int j = 0; j < 6; j++)
            oval(c, x + (j % 2 ? 3 : -3), y + 8 + j * 4, 1.5f, 1, 0x7393bb, 0x97b6ce, .83f);
    }
}
static void hearthSmoke(Art *c, float t, int light) {
    for (int i = 0; i < 4; i++) {
        if (light == 1 && (i % 2))
            continue;
        for (int j = 0; j < 7; j++) {
            float p = fmodf((t + i) * .22f + j / 7.f, 1);
            float x = homeX[i] + 21 * homeScale[i] + 13 * p + 3 * sinf(7 * p + t + i);
            float y = homeY[i] - 70 * homeScale[i] - 34 * p;
            oval(c, x, y, 3 + p * 6, 3 + p * 5, 0xfff5e9, 0xaac9e9, .48f * (1 - p));
        }
    }
}
// Use a smaller view into an existing actor buffer for village residents.
static void residents(Art *c, Art *buffer, const Guest guests[4], int a, int b, int walks, int light,
                      float t) {
    if (light == 3)
        return;
    Art mini = {.px = buffer->px, .size = (int)fmaxf(6, roundf(c->scale * 68))};
    mini.scale = mini.size / 180.f;
    float phase = fmodf(t, 24.f);
    float meet = ease((phase - 2) / 6) - ease((phase - 14) / 7);
    float together = ease((phase - 8) / .7f) - ease((phase - 13) / .7f);
    if (light == 2) {
        meet *= .22f;
        together = 0;
    }
    for (int i = 0; i < 4; i++) {
        if (!guests[i].parts)
            continue;
        int partner = i == a || i == b, side = i == a ? 1 : -1;
        float y = homeY[i] + 19, x = homeX[i];
        if (partner) {
            x += (360 - side * 41 - x) * meet;
            y += (222 - y) * meet;
        } else
            x += 9 * sinf(t * .75f + i);
        float hopping = partner ? hop8(6 * meet) : .28f * fabsf(cosf(t * .75f + i));
        mini.scarf = guests[i].scarf;
        mini.face = guests[i].face;
        mini.gazeX = partner ? side * .89f : sinf(t);
        mini.reach = partner ? side : i < 2 ? 1 : -1;
        mini.blink = fmodf(t + 1.73f * i, 4.3f) < .16f;
        mini.arm = (partner ? together : light == 2 ? .8f : 0) * (12 + 18 * sinf(t * 7 + i));
        mini.lean = partner ? side * 6 * together : 0;
        oval(c, x, y, 21, 3, 0x516880, 0x7699b6, .44f);
        drawSculpt(&mini, guests[i].parts, guests[i].parts, guests[i].look, 0, together * .52f, 0);
        paste7(c, &mini, x, y - 5 * hopping);
    }
    if (together > 0 && a >= 0 && b >= 0) {
        if (walks)
            invitation(c, 360, 150 + 3 * sinf(t * 3), .74f * together, 1);
        else {
            float p = (sinf(t * 3) + 1) * .5f;
            snowOrb(c, 342 + 36 * p, 193 - 23 * arc7(p), 6 * together, 6 * together);
        }
    }
}
