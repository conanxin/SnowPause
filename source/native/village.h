// Winter vignette in the top half of a 352 x 352 Art surface.
// Uses the snowman renderer's antialiased, premultiplied primitives.
#pragma once
#include "sculpt.h"

static void glow(Art *c, float x, float y, float r, unsigned rgb) {
    for (int i = 1; i <= 6; i++) {
        float t = i / 6.f;
        oval(c, x, y, r * t, r * t, rgb, rgb, .155f * (1 - .69f * t));
    }
}
// Group foliage around the ends of the branches, leaving a gap below the crown.
static void broadleaf(Art *c, float x, float y, float k, unsigned seed) {
    const int s = c->season;
    const unsigned shade[] = {0, 0x9c4562, 0x105548, 0xa1342d}, mid[] = {0, 0xf18cae, 0x269865, 0xf36a24},
                   sun[] = {0, 0xffe8ea, 0xa8df60, 0xffd157};
    stroke(c, x, y, x, y - 76 * k, 4 * k, 0x64384a);
    stroke(c, x - 1, y, x - 1, y - 70 * k, 1.35f * k, 0xb76c4d);
    for (int j = 0; j < 7; j++) {
        float side = j % 2 ? -1 : 1;
        float u = x + side * (j == 6 ? 0 : (24 - 2 * j)) * k, v = y - (48 + 8 * j) * k;
        stroke(c, x, y - (23 + 7 * j) * k, u, v, 2.3f * k, 0x683843);
        stroke(c, x, y - (26 + 7 * j) * k, u, v - 4 * k, 1 * k, 0xbd754e);
        unsigned highlight = (s == 3 && ((int)x + j) % 3 == 1) ? 0xff8a31 : sun[s];
        oval(c, u, v, 21 * k, 18 * k, mid[s], shade[s], 1);
        for (int i = 0; i < 15; i++) {
            float a = i * 2.4f + seed + j * 1.8f;
            float dx = cosf(a) * (12 + (i % 4) * 1.8f), dy = sinf(a) * 13;
            float r = (7 + 2 * cosf(2 * a)) * k;
            unsigned tint =
                mixRGB(mid[s], highlight, clamp01(.42f - .025f * (dy + dx * .50f) + .15f * sinf(i * 4)));
            oval(c, u + dx * k, v + dy * k, r, r * .94f, tint, dy > 7 ? shade[s] : mid[s], 1);
            oval(c, u + (dx - 1) * k, v + (dy - 3) * k, 1.8f * k, 1.3f * k, highlight, mid[s], .9f);
        }
    }
}
static void spruce(Art *c, float x, float y, float k, int lights, unsigned tick) {
    if (c->season) {
        broadleaf(c, x, y, k, tick);
        return;
    }
    stroke(c, x, y, x, y - 82 * k, 4 * k, 0x694734);
    for (int row = 0; row < 5; row++) {
        float cy = y - (15 + row * 17) * k, w = (39 - row * 5.9f) * k;
        for (int side = -1; side <= 1; side += 2) {
            for (int i = 0; i <= 23; i++) {
                float t = i / 23.f;
                float xx = x + side * w * t, yy = cy - (1 - t) * (1 - t) * 18 * k;
                stroke(c, xx, yy - 4 * k, xx, yy + (10 - 6 * t + 1.8f * cosf(i * 2.f)) * k, k * 2.7f,
                       mixRGB(0x0b3951, 0x1b6a6a, t * .7f + (side < 0 ? .23f : 0)));
            }
            for (int i = 0; i <= 14; i++) {
                float t = i / 14.f, xx = x + side * w * t, yy = cy - (1 - t) * (1 - t) * 18 * k - 5 * k;
                oval(c, xx, yy, (5 - t * 2) * k, (4.7f + 1.2f * sinf(i * 1.64f) - 1.6f * t) * k, 0xffffff,
                     0xa1c7e4, 1);
            }
        }
        if (lights) {
            for (int i = 0; i < 7 - row; i++) {
                float t = i / (6.f - row), xx = x + (.81f - 1.62f * t) * w,
                      yy = cy + (sinf(t * 3.14f) * 4.9f - 2) * k;
                unsigned col = (i + row) % 4 == 1 ? 0xff896a : ((i + row) % 4 == 2 ? 0x83ebff : 0xffdf79);
                if ((i * 3 + row + tick) % 5 != 1)
                    glow(c, xx, yy, 7 * k, col);
                oval(c, xx, yy, 1.82f * k, 1.82f * k, 0xfffcdc, col, 1);
            }
        }
    }
    if (lights) {
        float a = y - 116 * k;
        glow(c, x, a, 18 * k, 0xffdd70);
        for (int i = 0; i < 5; i++) {
            float angle = i * 1.256637f;
            stroke(c, x, a, x + 7 * k * sinf(angle), a - 7 * k * cosf(angle), 2 * k, 0xffc65f);
        }
        oval(c, x, a, 4.7f * k, 4.7f * k, 0xffffff, 0xffdf7d, 1);
    }
}
static void cottageWindow(Art *c, float x, float y, int on) {
    stroke(c, x - 7, y, x + 7, y, 12, 0x4a2a2d);
    unsigned panes = on ? 0xffc45e : 0x6096b6;
    for (int i = -1; i <= 1; i += 2) {
        for (int j = -1; j <= 1; j += 2)
            stroke(c, x + 5 * i, y + 5 * j - 1.5f, x + 5 * i, y + 5 * j + 1.5f, 3.3f, panes);
    }
    if (on)
        glow(c, x, y, 19, 0xffcf70);
    stroke(c, x - 11, y + 11, x + 11, y + 11, 2, 0xcfebff);
}
static void renderVillage(Art *c, int on, int rounds, unsigned tick) {
    memset(c->px, 0, (size_t)c->size * c->size * 4);
    oval(c, 177, 153, 172, 18, 0x97bddc, 0x426488, .54f);
    oval(c, 174, 149, 170, 18, 0xffffff, 0xb1d1ef, 1);
    oval(c, 92, 147, 87, 13, 0xffffff, 0xd8e5fc, 1);
    spruce(c, 52, 144, .73f, 0, 0);
    spruce(c, 80, 147, .48f, 0, 0);
    spruce(c, 306, 148, .66f, 0, 0);
    // Logs, side wall, gable and brick chimney.
    for (int i = 0; i < 9; i++) {
        float y = 141 - 5 * i;
        stroke(c, 102, y, 187, y, 3.8f, 0x774336);
        stroke(c, 102, y - 1, 187, y - 1, 1.74f, 0xa8643c);
        stroke(c, 187, y, 216, y, 3.5f, i % 2 ? 0x573544 : 0x774337);
    }
    for (int i = 0; i <= 44; i++)
        stroke(c, 143 - i, 62 + i, 143 + i, 62 + i, 1.32f, i % 6 ? 0x925137 : 0x6c392e);
    stroke(c, 186, 56, 186, 87, 8, 0x5b3541);
    stroke(c, 179, 53, 193, 53, 3, 0x6d4553);
    stroke(c, 179, 50, 193, 50, 3, 0xf1fbff);
    if (on) {
        for (int i = 0; i < 7; i++) {
            float t = fmodf(i / 7.f + (tick % 32) * .0625f, 1.f);
            oval(c, 186 + 15 * t + 4 * sinf(8 * t), 45 - 38 * t, 4 + 8 * t, 4 + 5 * t, 0xfffffb, 0xc7dcf1,
                 .42f * (1 - t));
        }
    }
    for (int i = 0; i < 35; i++) {
        stroke(c, 143 + i, 61, 193 + i, 107, 3.9f, 0x5c738c);
        stroke(c, 143 + i, 56, 193 + i, 102, 3.2f, 0xc8e1fc);
    }
    for (int k = -1; k <= 1; k += 2) {
        stroke(c, 143, 65, 143 + k * 52, 109, 5, 0x512e34);
        stroke(c, 143, 61, 143 + k * 52, 105, 3, 0xb7734f);
        stroke(c, 143, 55, 143 + k * 53, 100, 6, 0xeaf8ff);
        for (int i = 0; i <= 17; i++)
            oval(c, 143 + k * 3.1f * i, 54 + i * 2.65f, 5, 4 + (i % 4) * .55f, 0xffffff, 0xd8ebfa, 1);
    }
    oval(c, 143, 87, 10, 10, 0x653635, 0x412f39, 1);
    oval(c, 143, 87, 7.9f, 7.9f, on ? 0xffefab : 0x7294b2, on ? 0xf9a349 : 0x355279, 1);
    stroke(c, 143, 80, 143, 94, 1.15f, 0x673630);
    stroke(c, 136, 87, 150, 87, 1.15f, 0x673630);
    if (on)
        glow(c, 143, 87, 16, 0xffdf70);
    cottageWindow(c, 117, 123, on);
    cottageWindow(c, 170, 123, on);
    stroke(c, 143, 119, 143, 138, 12, 0x502f36);
    stroke(c, 143, 120, 143, 139, 9, 0x245268);
    oval(c, 143, 123, 5.5f, 5.5f, 0x108176, 0x095351, 1);
    oval(c, 143, 123, 2.5f, 2.5f, 0x203750, 0x203750, 1);
    oval(c, 143, 128, 1.9f, 1.9f, 0xff6347, 0xe93721, 1);
    oval(c, 148, 137, 1.5f, 1.5f, 0xffd986, 0xbd7140, 1);
    for (int i = 0; i < 3; i++)
        stroke(c, 131 - i * 3, 143 + i * 3, 155 + i * 3, 143 + i * 3, 1.6f, i == 2 ? 0x7a9abb : 0xc3dbef);
    oval(c, 86, 146, 43, 6, 0xf4fbff, 0xb6cfeb, 1);
    oval(c, 207, 148, 45, 7, 0xfcfeff, 0xbfd8ef, 1);
    spruce(c, 260, 149, 1.15f, on, tick);
    oval(c, 269, 150, 42, 5, 0xfafcff, 0xb6d2ef, 1);
    if (on)
        oval(c, 160, 153, 38, 6, 0xffdb8e, 0xffedb2, .4f);
    // A pair of tracks per completed round, up to the snowy foreground.
    for (int i = 0; i < rounds * 2 && i < 16; i++) {
        float x = 145 + 5.7f * i, y = 151 + 1.08f * i + (i % 2 ? 2.4f : -1.4f);
        oval(c, x, y, 2.1f, 1.2f, 0x688db4, 0x9cb6d5, .96f);
        oval(c, x + .3f, y + .7f, 1.7f, .54f, 0xffffff, 0xd0efff, .92f);
    }
}

// A small sky above the pines, on the same click-through surface.
static void paintSky(Art *c, int light) {
    float y = light == 2 ? 53 : 31;
    unsigned tint = light == 3 ? 0xbde4ff : (light == 2 ? 0xff9b68 : 0xffd261);
    glow(c, 86, y, 29, tint);
    if (light == 3) {
        for (int k = 0; k < 22; k++) {
            float x = 14 + (k * 47) % 151, v = 11 + (k * 23) % 41;
            if (hypotf(x - 86, v - y) < 23)
                continue;
            float r = k % 4 ? .9f : 1.55f;
            oval(c, x, v, r, r, 0xffffff, 0x9adaff, .94f);
        }
        for (int i = 0; i < 68; i++) {
            float t = i * .022f - 1.02f;
            oval(c, 89 - 12 * cosf(t), y + 12 * sinf(t), 2.1f + 1.94f * cosf(t * 2.3f), 2.9f, 0xfffbe0,
                 0xffe7a6, .97f);
        }
    } else {
        oval(c, 86, y, 14, 14, 0xffffcf, tint, 1);
        for (int i = 0; i < 8; i++) {
            float a = i * .785398f;
            stroke(c, 86 + 18 * cosf(a), y + 18 * sinf(a), 86 + 21 * cosf(a), y + 21 * sinf(a), 1.05f, tint);
        }
        oval(c, 104, y + 11, 19, 3.8f, 0xfffef5, 0xd8ecfa, .84f);
        oval(c, 101, y + 9, 8, 5.3f, 0xfffef5, 0xd8ecfa, .83f);
    }
}
