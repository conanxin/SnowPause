// Additions use village coordinates. The back layer is cached with the houses.
// A day in the village alternates a mail run with the original meeting.
#pragma once
#include "play.h"
#define GROWTH_MAX 5
#define TOUR_MS 15000
#define BOX_X 259.f
static void envelope(Art *c, float x, float y, float s) {
    stroke(c, x - 5 * s, y, x + 5 * s, y, 5.4f * s, 0x91412d);
    stroke(c, x - 5 * s, y, x + 5 * s, y, 4.4f * s, 0xfff3cf);
    for (int d = -1; d <= 1; d += 2)
        stroke(c, x + d * 7 * s, y - 3 * s, x, y + 1 * s, .8f * s, 0xbc7a50);
    oval(c, x, y + 1 * s, 1.65f * s, 1.65f * s, 0xf64629, 0x9f2924, 1);
}
static void mailbox(Art *c) {
    float x = BOX_X;
    oval(c, x + 2, 202, 19, 3, 0x668abf, 0x638cbf, .6f);
    stroke(c, x, 199, x, 171, 6, 0x762835);
    stroke(c, x - 1, 198, x - 1, 173, 4, 0xde4236);
    stroke(c, x - 9, 199, x + 9, 199, 3, 0x872938);
    stroke(c, x - 8, 196, x + 8, 196, 1.4f, 0xffc451);
    stroke(c, x - 4, 175, x + 5, 175, 12, 0x762835);
    stroke(c, x - 5, 174, x + 4, 174, 10, 0xd9362f);
    stroke(c, x - 8, 170, x + 6, 170, 1.85f, 0x4f2031);
    envelope(c, x - 1, 179, .75f);
    stroke(c, x - 13, 165, x + 12, 165, 2.7f, 0xbcd9ff);
    oval(c, x, 163, 15, 4, 0xffffff, 0xc8e0f6, 1);
    oval(c, x - 10, 166, 3, 4, 0xffffff, 0xd3e4f7, 1);
    oval(c, x, 202, 13, 2, 0xffffff, 0xacc7e3, 1);
}
static void postTower(Art *c, int lit, int light) {
    const float x = 460;
    int warm = lit && light != 1;
    unsigned roof = 0x263a59, edge = 0x712f32, wall = light == 1 ? 0xe26b43 : 0xb23a29;
    for (int j = 0; j < 17; j++) {
        float y = 161 - 5 * j;
        stroke(c, x - 18, y, x + 18, y, 3.2f, edge);
        stroke(c, x - 16, y - 1, x + 16, y - 1, 2.1f, wall);
    }
    for (int d = -1; d <= 1; d += 2) {
        stroke(c, x + d * 17, 154, x + d * 17, 86, 1.6f, 0xffce82);
        stroke(c, x + d * 9, 134, x + d * 9, 119, 6, edge);
        stroke(c, x + d * 9, 134, x + d * 9, 119, 4, warm ? 0xffdd74 : 0x87bed2);
        stroke(c, x + d * 13, 126, x + d * 5, 126, 1, edge);
    }
    for (int i = 0; i < 29; i++) {
        float w = 2 + i * .78f;
        stroke(c, x - w, 52 + i, x + w, 52 + i, 1.5f, i % 5 ? roof : 0x446787);
    }
    stroke(c, x, 52, x, 35, 1.3f, 0x513b33);
    for (int j = 0; j < 13; j++)
        stroke(c, x + 1 + j, 36 + j * .10f, x + 1 + j, 45 - j * .38f, 1, 0xe74b34);
    oval(c, x, 35, 2, 2, 0xffee8c, 0xf5a73a, 1);
    for (int d = -1; d <= 1; d += 2)
        stroke(c, x, 49, x + d * 25, 78, 3.6f, 0xf2faff);
    stroke(c, x - 22, 81, x + 22, 81, 2.8f, edge);
    stroke(c, x - 21, 79, x + 21, 79, 2.4f, 0xf1f6ff);
    if (warm)
        glow(c, x, 98, 28, 0xffad47);
    oval(c, x, 98, 14, 14, 0xfbd179, edge, 1);
    oval(c, x, 98, 11, 11, warm ? 0xfff6aa : 0xfff8e4, 0xc88740, 1);
    for (int d = -1; d <= 1; d += 2) {
        oval(c, x + 9 * d, 98, 1, 1, roof, roof, 1);
        oval(c, x, 98 + 9 * d, 1, 1, roof, roof, 1);
    }
    stroke(c, x - 4, 94, x, 98, 1.3f, roof);
    stroke(c, x, 98, x + 6, 95, 1.1f, roof);
    envelope(c, x, 65, .77f);
}
static void hangingLights(Art *c, int lit) {
    for (int d = -1; d <= 1; d += 2) {
        float x = 360 + 209 * d;
        stroke(c, x, 161, x, 99, 2.5f, 0x433142);
        oval(c, x, 99, 5, 3, 0xffffff, 0xbdcff0, 1);
        float u = x, v = 103;
        for (int i = 1; i <= 40; i++) {
            float p = i / 40.f, xx = x - (d == 1 ? 91 : 103) * d * p, yy = 103 - 15 * p + 14 * arc7(p);
            stroke(c, u, v, xx, yy, 1, 0x443648);
            if (i % 6 == 2) {
                float drop = (i == 8 || i == 32) ? 8 : 3;
                stroke(c, xx, yy, xx, yy + drop, 1, 0x58403c);
                unsigned col = i % 12 == 2 ? 0xff9b45 : 0xe74731;
                if (lit)
                    glow(c, xx, yy + drop + 2, 13, 0xffb248);
                oval(c, xx, yy + drop + 2, drop * .4f + 1, drop * .54f + 1, lit ? 0xfffaaa : 0xed6546, col,
                     1);
            }
            u = xx;
            v = yy;
        }
        stroke(c, u, 158, u, v - 4, 2, 0x41354a);
        oval(c, u, v - 4, 4, 3, 0xf5fcff, 0xcbe4ff, 1);
    }
}
static void extensions(Art *c, int level, int lit, int light) {
    if (level >= 3) {
        spruce(c, 127, 173, 1.02f, lit, 1);
        spruce(c, 593, 178, 1.06f, lit, 2);
    }
    if (level >= 4)
        postTower(c, lit, light);
    if (level >= 2)
        hangingLights(c, lit);
}
// The robin collects mail after the snowman drops it, then returns to the clock.
static void robin(Art *c, float t) {
    float p = fmodf(t, 24), out = ease((p - 8) / 4.0f), back = ease((p - 16) / 4.5f);
    float x = 460 - (460 - BOX_X) * (out - back);
    float y = 35 + (159 - 35) * (out - back) - 42 * (arc7(out) + arc7(back));
    int flying = (p > 8 && p < 12) || (p > 16 && p < 20.5f);
    int d = p >= 14 && p < 21 ? 1 : -1;
    float flap = flying ? sinf(t * 26) : 0;
    if (!flying) {
        for (int i = -1; i <= 1; i += 2)
            stroke(c, x + i * 3, y, x + i * 2, y - 5, 1, 0x443534);
        y -= .55f * (1 + sinf(5 * t));
    }
    stroke(c, x - 7 * d, y - 9, x - 19 * d, y - 14, 2.6f, 0x273350);
    oval(c, x, y - 10, 10, 8, 0xefa451, 0xb53025, 1);
    oval(c, x + 3 * d, y - 8, 6, 5, 0xffdfb3, 0xff5b31, 1);
    oval(c, x + 6 * d, y - 17, 7, 7, 0x4b4a60, 0x283353, 1);
    oval(c, x + 8 * d, y - 15, 5.3f, 5.6f, 0xff9c46, 0xe64931, 1);
    stroke(c, x + 12 * d, y - 15, x + 16 * d, y - 14, 1.45f, 0xffc541);
    oval(c, x + 9 * d, y - 18, 1.65f, 1.65f, 0x131d2f, 0x132738, 1);
    oval(c, x + 9 * d, y - 19, .62f, .62f, 0xffffff, 0xffffff, 1);
    float wingY = y - 12 - (flying ? 5 + 11 * flap : 0);
    stroke(c, x - 2 * d, y - 11, x - 13 * d, wingY, 4.6f, 0x334765);
    stroke(c, x - 4 * d, y - 10, x - 11 * d, wingY + 1, 1.2f, 0xbddaf6);
    if (p >= 15 && p < 20.45f)
        envelope(c, x + 16 * d, y - 10, .75f);
}
