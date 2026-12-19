// Landscape shared by the desktop and the in-app activity previews.
// A soft skyline and tapered snow banks leave the rest of the desktop transparent.
#pragma once
#include "village.h"
#define PARK_W 720
#define PARK_H 260
static float ease(float t) {
    t = clamp01(t);
    return t * t * (3 - 2 * t);
}
static unsigned hash7(unsigned x) {
    x = (x ^ (x >> 16)) * 0x7feb352dU;
    x = (x ^ (x >> 15)) * 0x846ca68bU;
    return x ^ (x >> 16);
}
static void pine7(Art *c, float x, float y, float h, unsigned foliage, unsigned cap) {
    stroke(c, x, y, x, y - h * .73f, h * .023f, 0x374557);
    for (int k = 0; k < 5; k++) {
        float w = h * (.213f - .031f * k), base = y - h * (.10f + .169f * k);
        for (int d = -1; d <= 1; d += 2) {
            for (int n = 0; n < 17; n++) {
                float t = n / 16.f, x1 = x + d * t * w, y1 = base - h * .18f * (1 - t) * (1 - t);
                float length = h * (.134f - .063f * t + .016f * cosf(3 * n + k));
                stroke(c, x1, y1, x1, y1 + length, h * .019f, foliage);
                oval(c, x1, y1 + h * .021f, h * .032f, h * (.03f + .012f * sinf(1.2f * n + k)), cap, 0x81a4c8,
                     .81f);
            }
        }
    }
}
static void lantern7(Art *c, float x, float y, float s, int lit) {
    float t = y - 64 * s;
    stroke(c, x, y, x, t, 2.6f * s, 0x263c51);
    stroke(c, x, y, x, y - 9 * s, 4 * s, 0x3c5872);
    stroke(c, x - 6 * s, t, x + 6 * s, t, 2 * s, 0x253342);
    for (int d = -1; d <= 1; d += 2) {
        stroke(c, x + d * 5 * s, t, x + d * 7 * s, t - 14 * s, 1.6f * s, 0x203b54);
        stroke(c, x + d * 9 * s, t - 14 * s, x, t - 21 * s, 2.8f * s, 0x29425d);
        stroke(c, x + d * 8 * s, t - 17 * s, x, t - 22 * s, 1.8f * s, 0xf9fbff);
    }
    if (lit) {
        glow(c, x, t - 7 * s, 32 * s, 0xffb449);
        oval(c, x, y - 1, 29 * s, 5 * s, 0xffefd0, 0xffb250, .52f);
    }
    oval(c, x, t - 7 * s, 4.7f * s, 7 * s, lit ? 0xfff8bd : 0xc6dde3, lit ? 0xff962f : 0x6082ae, 1);
    oval(c, x + 1, y, 8 * s, 3 * s, 0xffffff, 0x90b7de, 1);
}
static void rabbit7(Art *c, float x, float y, int d, float k) {
    oval(c, x - 9 * d * k, y - 4 * k, k * 4, k * 4, 0xffffff, 0xb3cfea, 1);
    oval(c, x, y - 7 * k, k * 10, k * 8, 0xfefeff, 0x91b7d8, 1);
    for (int n = 0; n < 2; n++) {
        float u = x + (3 + n * 5) * k * d;
        stroke(c, u, y - 15 * k, u - (n ? 1 : 6) * k * d, y - 28 * k, 2.8f * k, 0xf0faff);
        stroke(c, u, y - 15 * k, u - (n ? 1 : 6) * k * d, y - 26 * k, 1.05f * k, 0xe5a6a8);
    }
    oval(c, x + 7 * k * d, y - 15 * k, 7.6f * k, 6.9f * k, 0xffffff, 0xc3daed, 1);
    oval(c, x + 10 * k * d, y - 16 * k, 1.55f * k, 1.6f * k, 0x17344a, 0x21354b, 1);
    oval(c, x + 14 * k * d, y - 14 * k, 1.55f * k, 1.2f * k, 0xff9090, 0xa66861, 1);
}
// Moon phase in 0..1: 0 new, .25 first quarter, .5 full. Decorative only.
static void moonDisc(Art *c, float mx, float my, float r, float phase, unsigned sky) {
    float k = c->scale, cosine = cosf(6.2831853f * phase);
    int l = (int)fmaxf(0, (mx - r) * k - 1), rr = (int)fminf(c->size, (mx + r) * k + 2);
    int t = (int)fmaxf(0, (my - r) * k - 1), b = (int)fminf(artRows(c), (my + r) * k + 2);
    for (int j = t; j < b; j++)
        for (int i = l; i < rr; i++) {
            float u = ((i + .5f) / k - mx) / r, v = ((j + .5f) / k - my) / r, q = u * u + v * v;
            float cover = clamp01(.5f + (1 - sqrtf(q)) * r * k);
            if (cover <= 0)
                continue;
            float rim = sqrtf(fmaxf(0, 1 - v * v)), edge = phase < .5f ? rim * cosine : -rim * cosine;
            float d = (phase < .5f ? u - edge : edge - u) * r * k;
            float lit = clamp01(.5f + d);
            unsigned col = mixRGB(mixRGB(sky, 0x8fa3c9, .45f), mixRGB(0xfffbe0, 0xffe8b3, clamp01(q)), lit);
            dotOver(c->px + j * c->size + i, col, cover * (.55f + .45f * lit));
        }
}
static void grove(Art *c, int theme, int light, int lit, int rounds) {
    int night = light == 3 || theme == 2, dusk = light == 2 && !night;
    unsigned top = theme == 2 ? 0x11153d : night ? 0x092052 : dusk ? 0x514578 : 0x3377b2;
    unsigned base = theme == 2 ? 0x4086a8 : night ? 0x548abe : dusk ? 0xffb28e : 0xc7edff;
    unsigned peak = night ? 0x294775 : dusk ? 0x806187 : 0x658cba;
    unsigned fir = night ? 0x102a48 : dusk ? 0x463858 : 0x204e6e;
    unsigned white = night ? 0xc5def7 : dusk ? 0xffddd0 : 0xf2fcff;
    unsigned shade = theme == 2 ? 0x81a6d0 : dusk ? 0xcc99ac : 0x89aed5;
    if (c->season) {
        const unsigned turf[] = {0, 0xb9e88d, 0x79d68c, 0xffcd69}, bed[] = {0, 0x47836a, 0x267776, 0xb45b3a};
        unsigned field = turf[c->season];
        white = mixRGB(field, night ? 0x224375 : 0xffab76, night ? .56f : dusk ? .24f : 0);
        shade = mixRGB(bed[c->season], 0x182954, night ? .53f : dusk ? .23f : 0);
        peak = mixRGB(peak, bed[c->season], .32f);
        if (!night && !dusk) {
            top = 0x218bb9;
            base = c->season == 3 ? 0xffdeaa : 0xd3fff3;
        }
    }
    float s = c->scale;
    memset(c->px, 0, (size_t)c->size * artRows(c) * 4);
    for (int i = 0; i < c->size; i++) {
        float x = (i + .5f) / s, u = (x - 360) / 360;
        float edge = 9 + 155 * u * u * u * u, ridgeline = 102 + 19 * sinf(x * .018f) + 9 * sinf(x * .042f) +
                                                          3 * cosf(x * .142f) + 1.2f * sinf(x * .4f);
        float farRidge = 139 + 10 * sinf(x * .022f) + 15 * sinf(.013f * x);
        float shore = 174 + 9 * sinf(x * .016f) - 19 * u * u;
        float ribbon = 60 + 20 * sinf(.018f * x) + 8 * cosf(x * .037f) + 7 * sinf(x * .077f);
        float intensity = .42f + .35f * sinf(.045f * x) + .17f * cosf(x * .81f);
        float span = sqrtf(fmaxf(0, 1 - u * u));
        float end = 206 + 49 * span;
        for (int j = (int)(edge * s); j < artRows(c); j++) {
            float y = (j + .5f) / s;
            if (y > end)
                break;
            unsigned col = mixRGB(top, base, ease(y / 155));
            if (theme == 2 && y < ridgeline) {
                float f = clamp01((y - ribbon + 66) / 72) * clamp01((ribbon + 5 - y) / 9);
                float g = clamp01((y - ribbon + 28) / 39) * clamp01((ribbon + 17 - y) / 9);
                col = mixRGB(col, 0x9779ef, .45f * f);
                col = mixRGB(col, 0x4affcb, clamp01((.48f * f + g * .69f) * intensity));
            }
            if (y >= ridgeline)
                col = mixRGB(peak, white,
                             (y - ridgeline < 4 + 4 * sinf(x * .087f) + 2 * cosf(x * .31f))
                                 ? .72f
                                 : .18f * ease((y - ridgeline) / 45));
            if (y > farRidge)
                col = mixRGB(peak, fir, .50f);
            if (y > shore)
                col = mixRGB(shade, white, .41f + .30f * ease((y - shore) / 34));
            if (y > 205 + 6 * cosf(x * .02f))
                col = mixRGB(white, shade, ease((y - 207) / 48) * .71f);
            if (y > end - 3)
                col = mixRGB(shade, 0x254877, .5f);
            float opacity = ease((y - edge) / 22) * ease((end - y) * .84f) * ease((1 - fabsf(u)) / .14f);
            dotOver(c->px + j * c->size + i, col, opacity);
        }
    }
    if (night)
        for (int i = 0; i < 112; i++) {
            unsigned a = hash7(33 + i);
            float x = 97 + (a % 531), y = 26 + (a >> 16) % 65;
            float r = (a % 7 == 0) ? 1.42f : .67f;
            if (r > 1)
                glow(c, x, y, 4.8f, 0xc0edff);
            oval(c, x, y, r, r, 0xfffce5, 0xddefff, .96f);
        }
    float mx = theme == 1 ? 490 : 229, my = dusk ? 79 : 53;
    if (night && c->moon) {
        // A phased moon: its glow follows the lit fraction, the dark limb stays faint.
        float phase = (c->moon - 1) / 100.f, lit = .5f - .5f * cosf(6.2831853f * phase);
        glow(c, mx, my, 22 + 27 * lit, 0xabcfff);
        moonDisc(c, mx, my, 14, phase, mixRGB(top, base, ease(my / 155)));
    } else {
        glow(c, mx, my, 49, night ? 0xabcfff : 0xffd275);
        oval(c, mx, my, 14, 14, 0xfffbe0, night ? 0xffe8b3 : 0xffb654, 1);
    }
    if (night && !c->moon) {
        oval(c, mx - 4, my + 4, 2, 2, 0xefcb99, 0xffd594, .6f);
        oval(c, mx + 6, my - 4, 3, 3, 0xf6d6a9, 0xf5cf9a, .66f);
    }
    for (int i = 0; i < 73; i++) {
        float x = 55 + i * 8.45f, k = sin(.021f * x);
        float h = 23 + (hash7(i) % 31) + 24 * fabsf((x - 360) / 360);
        float y = 172 + 9 * sinf(x * .016f) + 4 * k;
        pine7(c, x, y, h, mixRGB(fir, base, .20f), mixRGB(white, base, .67f));
    }
    oval(c, 360, 194, 319, 29, white, shade, .96f);
    if (theme == 1) {
        oval(c, 367, 197, 254, 31, 0xc8f2ff, 0x5689bd, 1);
        oval(c, 367, 197, 244, 29, 0x9ad6ee, 0x427fb2, 1);
        for (int k = 0; k < 42; k++) {
            float x = 172 + hash7(k) % 379, y = 180 + hash7(k + 42) % 32;
            oval(c, x, y, 4 + k % 12, .6f, 0xf1fbff, 0x80baf4, .8f);
        }
        for (int i = 0; i < 14; i++)
            oval(c, mx + 6 * cosf(i * 33), 180 + i * 2.1f, 16 - i * .5f, 1, 0xffedb7, 0xffbc97, .55f);
    }
    for (int j = 0; j < 2; j++) {
        float dir = j ? -1 : 1, o = j ? 720 : 0;
        spruce(c, o + dir * 141, 192, j ? .94f : .82f, 0, 0);
        spruce(c, o + dir * 86, 196, j ? 1.14f : 1.35f, lit && theme == 0, 2);
        spruce(c, o + dir * 46, 212, .85f, 0, 0);
        spruce(c, o + dir * 118, 209, .70f, 0, 0);
        oval(c, o + dir * 113, 214, 101, 12, c->season ? white : 0xffffff, shade, .99f);
        for (int i = 0; i < 4; i++) {
            float v = o + dir * (39 + i * 32);
            stroke(c, v, 207, v, 224, 3, 0x61433b);
            oval(c, v, 206, 4.5f, 2.2f, white, 0xbdd5ec, 1);
            if (i < 3) {
                stroke(c, v, 212, v + dir * 32, 212, 2, 0x925b46);
                stroke(c, v, 210, v + dir * 32, 210, 1.4f, white);
                stroke(c, v, 219, v + dir * 32, 219, 1.4f, 0x67413e);
            }
        }
        lantern7(c, o + dir * 149, 224, .88f, lit);
        oval(c, o + dir * 98, 227, 72, 7, c->season ? white : 0xffffff, shade, .94f);
    }
    for (int i = 0; i < rounds * 2 && i < 16; i++)
        oval(c, 297 + i * 8.4f, 234 + i * .78f + (i % 2) * 3, 2.7f, 1.35f, 0x7396bb, 0xb2c7e4, .9f);
}
