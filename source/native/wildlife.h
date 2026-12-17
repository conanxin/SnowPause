// Animals share the clearing's 720 x 260 logical coordinates.
// Each gait is evaluated from time. Feet lift only during the swing.
#pragma once
#include "grove.h"

static void fawn(Art *c, float x, float y, int dir, float k, float t, float gait, float dip) {
    float walk = t * 5.6f;
    oval(c, x, y, 31 * k, 4 * k, 0x516b8e, 0x355481, .34f);
    float body = y - k * (26 + 1.0f * gait * fabsf(sinf(walk)));
    for (int i = 0; i < 4; i++) {
        int nearSide = i > 1;
        float a = walk + ((i == 0 || i == 3) ? 0 : 3.141593f),
              hip = x + dir * k * ((i % 2 ? 12 : -12) + (nearSide ? -1.8f : 1.8f));
        float swing = (nearSide ? -3 : 3) + gait * 7 * cosf(a), h = 4.6f * gait * fmaxf(0, sinf(a));
        float knee = hip + dir * k * (swing * .42f + (i % 2 ? 1 : -3)), ankle = hip + dir * k * swing;
        unsigned fur = nearSide ? 0xae572e : 0x774334;
        stroke(c, hip, body, knee, y - k * (10 + h * .3f), 3.0f * k, fur);
        stroke(c, knee, y - k * (10 + h * .3f), ankle, y - k * (2 + h), 1.84f * k, fur);
        stroke(c, ankle, y - k * (1 + h), ankle + dir * 1.6f * k, y - k * h, 1.8f * k, 0x493542);
    }
    stroke(c, x - dir * 17 * k, body - 1 * k, x - dir * 24 * k, body - (6 + 1.6f * sinf(t * 4)) * k, 3.6f * k,
           0xffead0);
    oval(c, x, body, 21 * k, 11 * k, 0xf7ac58, 0x8b3723, 1);
    oval(c, x, body + 6 * k, 16 * k, 5.5f * k, 0xffedcb, 0xebb477, 1);
    for (int i = 0; i < 7; i++)
        oval(c, x + dir * k * (-14 + 3.4f * i), body + k * (-5 + 3.7f * (i % 2)), 1.4f * k, 1.14f * k,
             0xfffbe2, 0xffdcc4, .97f);
    float hx = x + dir * (21 + 10 * dip) * k, hy = body - (20 - 26 * dip + 1.4f * sinf(2.2f * t)) * k;
    stroke(c, x + dir * 13 * k, body, hx, hy, 6.7f * k, 0xb85e30);
    stroke(c, x + dir * 17 * k, body + 2 * k, hx + dir * 4 * k, hy + 2 * k, 2.9f * k, 0xffdea9);
    for (int d = -1; d <= 1; d += 2) {
        float ex = hx + dir * d * k * (10 + 1.1f * sinf(6 * t + d)), ey = hy - k * (12 + 1.7f * d);
        stroke(c, hx + dir * d * 4 * k, hy - 4 * k, ex, ey, 3.45f * k, 0x87422c);
        stroke(c, hx + dir * d * 4 * k, hy - 4 * k, ex, ey, 1.8f * k, 0xffbc91);
    }
    oval(c, hx, hy, 10.5f * k, 10.1f * k, 0xffb55d, 0x9a4625, 1);
    oval(c, hx + dir * 7 * k, hy + 4 * k, 8 * k, 5.7f * k, 0xffefda, 0xf1bb80, 1);
    oval(c, hx + dir * 14 * k, hy + 2.5f * k, 2.9f * k, 2.35f * k, 0x4c3541, 0x281933, 1);
    int blink = fmodf(t, 4.1f) < .13f;
    oval(c, hx + dir * 1.5f * k, hy - 1.5f * k, 2.35f * k, (blink ? .55f : 2.82f) * k, 0x4a2922, 0x25142e, 1);
    if (!blink)
        oval(c, hx + dir * 2.1f * k, hy - 2.6f * k, .85f * k, .85f * k, 0xffffff, 0xffffff, 1);
}
static void squirrel(Art *c, float x, float y, int dir, float k, float t, float lift) {
    oval(c, x, y, 18 * k, 3 * k, 0x5a698e, 0x344f72, .36f);
    y -= lift * k;
    // Tail curls up behind the animal. Comb the bright edge along the arc.
    for (int i = 0; i < 23; i++) {
        float s = i / 22.f, a = s * 4.25f - 1.37f,
              px = x + dir * (14 + 8 * cosf(a) + s * 2.5f * sinf(3 * t)) * k,
              py = y - (14 + 11 * sinf(a) + s * 10) * k;
        float r = (2.8f + 5.5f * sinf(3.141593f * s)) * k;
        oval(c, px, py, r, r, 0xfeaf4d, 0xac4324, 1);
        oval(c, px + .54f * r, py - .38f * r, .39f * r, .47f * r, 0xffdb9c, 0xffae4a, .9f);
    }
    oval(c, x, y - 10 * k, 8.4f * k, 10.4f * k, 0xffa83b, 0xab4325, 1);
    oval(c, x - dir * 4 * k, y - 9 * k, 5 * k, 8 * k, 0xffedd3, 0xfbc08f, 1);
    oval(c, x - dir * 4 * k, y - 1 * k, 6 * k, 2 * k, 0xe78839, 0x873524, 1);
    float hx = x - dir * 7 * k, hy = y - (19 + 1.24f * sinf(5 * t)) * k;
    for (int i = 0; i < 2; i++)
        stroke(c, hx + dir * (i * 6 - 3) * k, hy - 2 * k, hx + dir * (i * 8 - 3) * k, hy - 9 * k, 2.35f * k,
               0xad4226);
    oval(c, hx, hy, 8.2f * k, 7 * k, 0xffb340, 0xb3481d, 1);
    oval(c, hx - dir * 3 * k, hy + 3 * k, 6.7f * k, 3.7f * k, 0xffefd8, 0xffb675, 1);
    oval(c, hx - dir * 9 * k, hy + k, 1.68f * k, 1.4f * k, 0x533128, 0x472326, 1);
    oval(c, hx - dir * 2 * k, hy - 1.8f * k, 1.76f * k, 2 * k, 0x271933, 0x48251a, 1);
    oval(c, hx - dir * 2.5f * k, hy - 2.5f * k, .6f * k, .67f * k, 0xffffff, 0xffffff, 1);
    oval(c, hx - dir * 5 * k, hy + 8 * k, 3.52f * k, 4.4f * k, 0xffc85d, 0x94441c, 1);
    stroke(c, hx - dir * 8 * k, hy + 5 * k, hx - dir * 2 * k, hy + 5 * k, 1.48f * k, 0x7b401e);
    stroke(c, x - dir * 3 * k, y - 11 * k, hx - dir * 2 * k, hy + 9 * k, 2.1f * k, 0xaf4b23);
}
static void winterSky(Art *c, int theme, int light, float t) {
    if (theme == 2) {
        for (int i = 0; i < 92; i++) {
            float x = 143 + 4.65f * i, a = x * .03f + .62f * t;
            float center =
                54 + 16 * sinf(.018f * x) + 7 * cosf(.037f * x + t * .52f) + 5 * sinf(.08f * x + t);
            float l = .5f + .5f * cosf(a);
            oval(c, x, center - 9, 3, 12 + 11 * l, 0x72f8ed, 0x988bee, .06f + .22f * l);
            oval(c, x, center + 2, 4.2f, 3.4f, 0xa4fff5, 0x62e9bd, .05f + .28f * l);
        }
    } else if (light == 1 || light == 2) {
        for (int j = 0; j < 3; j++) {
            float x = 190 + 124 * j + 46 * sinf(t * .073f + j * 1.45f);
            for (int i = -4; i <= 4; i++)
                oval(c, x + 9 * i, 64 - j * 8, 21, 2 + 2.6f * (1 + cosf(i * 1.4f + j)), 0xfff9e6, 0xffffff,
                     .073f);
        }
    } else {
        for (int i = 0; i < 14; i++) {
            float x = 145 + hash7(i + 78) % 423, y = 36 + hash7(i + 54) % 42;
            float f = powf(fmaxf(0, cosf(1.9f * t + 3.71f * i)), 8);
            oval(c, x, y, .75f, 4.0f, 0xffffff, 0xb5e3ff, .88f * f);
            oval(c, x, y, 3, .64f, 0xfffdcc, 0xe6f4ff, .94f * f);
        }
    }
    if (theme == 1)
        for (int i = 0; i < 18; i++) {
            float wave = sinf(t * 1.8f + i * 2.6f);
            oval(c, 193 + hash7(162 + i) % 325 + wave * 4, 180 + hash7(i + 77) % 35, 7 + 4 * wave, .83f,
                 0xffffff, 0xcbf8ff, .34f + .27f * wave);
        }
}
static float hop8(float n) {
    float v = n - floorf(n);
    return 4 * v * (1 - v);
}
static void visitors(Art *c, float t, int open, int path, float nod, float bounce, float spark) {
    // Wider walks on an empty stage. The three visitors stay off the fire pit.
    float cycle = fmodf(t, 20.f), u = ease((cycle - 1) / 5) - ease((cycle - 11) / 6);
    float distance = open ? 128 : 43;
    float dip = ease((cycle - 6) / 1.1f) - ease((cycle - 9) / 1.1f);
    fawn(c, 76 + u * distance, 232, cycle >= 10.7f && cycle < 18 ? -1 : 1, 1.11f, t, 4 * u * (1 - u),
         dip + .63f * nod * (1 - dip));
    float n = fmodf(t + 1, 12), v = ease((n - 1.5f) / 2.9f) - ease((n - 8) / 2.9f);
    squirrel(c, 625 - v * (open ? 109 : 52), 234, n >= 7.7f && n < 11.36f ? -1 : 1, 1.14f, t,
             8 * hop8(4 * v) + 12 * spark);
    float b = fmodf(t + 2, 15), s = ease(b / 3.6f) - ease((b - 8) / 3.9f),
          x = (open ? 461 : 506) - (open ? 178 : 66) * s;
    if (path)
        x = 374 - 28 * s;
    float jump = hop8((path ? 2 : 5) * s);
    oval(c, x, 243, 13 - 4 * jump - 3 * bounce, 2.5f, 0x567795, 0x627492, .36f);
    rabbit7(c, x, 242 - 13 * jump - 17 * bounce, b > 8 ? 1 : -1, 1.06f);
}
static void creatures(Art *c, float t, int open) { visitors(c, t, open, !open, 0, 0, 0); }
