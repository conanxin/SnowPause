// The winter village shares the park's 720 x 260 coordinate system.
#pragma once
#include "growth.h"
static const float homeX[] = {207, 304, 412, 510};
static const float homeY[] = {176, 156, 160, 180};
static const float homeScale[] = {.94f, 1.11f, .89f, 1.f};
#include "climate.h"
static void winterHomes(Art *c, int lights, int light, int tower) {
    const unsigned color[] = {0xb84732, 0x177576, 0xa86b30, 0x64529b};
    unsigned snow = light == 1 ? 0xf8fdff : light == 2 ? 0xffe4d7 : 0xd9eeff;
    if (c->season)
        snow = light == 3 ? 0x97a8c2 : 0xffd094;
    for (int i = 1; i < (tower ? 3 : 4); i += 2)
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
        if (!c->season)
            for (int j = 0; j < 16; j++)
                stroke(c, x + j * k, y - 63 * k, x + (33 + j) * k, y - 30 * k, 2.1f * k,
                       mixRGB(snow, 0x5281bd, .25f));
        for (int d = -1; d <= 1; d += 2) {
            stroke(c, x, y - 61 * k, x + 35 * k * d, y - 26 * k, 4 * k, edge);
            stroke(c, x, y - 66 * k, x + 36 * k * d, y - 31 * k, 4.8f * k, snow);
            if (!c->season)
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
static void villageBase(Art *c, int level, int lit, int light) {
    extensions(c, level, lit, light);
    winterHomes(c, lit, light, level >= 4);
    if (level)
        mailbox(c);
}
static void mailFlight(Art *c, float t, int level) {
    if (level >= 5)
        robin(c, t);
}
// Premultiplied paste with an extra opacity, for residents stepping indoors.
static void pasteFaded(Art *dst, Art *src, float cx, float feet, float alpha) {
    if (alpha >= .999f) {
        paste7(dst, src, cx, feet);
        return;
    }
    unsigned k = (unsigned)(clamp01(alpha) * 256);
    if (!k)
        return;
    for (int i = 0; i < src->size * src->size; i++) {
        uint32_t v = src->px[i], z = 0;
        for (int j = 0; j < 32; j += 8)
            z |= (((v >> j) & 255) * k >> 8) << j;
        src->px[i] = z;
    }
    paste7(dst, src, cx, feet);
}
// Use a smaller view into an existing actor buffer for village residents.
// Without a climate the original timeline is kept (previews, tests, night = indoors).
static void residentsIn(Art *c, Art *buffer, const Guest guests[4], int a, int b, int walks, int light, float t,
                        int level, const Climate *w) {
    if (light == 3 && !w)
        return;
    int base = (int)fmaxf(6, roundf(c->scale * 68));
    Art mini = {.px = buffer->px, .size = base};
    mini.scale = mini.size / 180.f;
    float phase = fmodf(t, 24.f);
    float meet = ease((phase - 2) / 6) - ease((phase - 14) / 7);
    float together = ease((phase - 8) / .7f) - ease((phase - 13) / .7f);
    int courier = -1;
    if (level && fmodf(t, 48) < 24) {
        for (int i = 0; i < 4; i++)
            if (guests[i].parts) {
                courier = i;
                break;
            }
        meet = together = 0;
    }
    if (light == 2) {
        meet *= .22f;
        together = 0;
    }
    // Fog keeps everyone close to home and slows their steps.
    float mist = w && w->kind == WX_FOG ? ease(w->level) : 0, pace = 1 - .65f * mist;
    meet *= 1 - .75f * mist;
    together *= 1 - mist;
    float away = 0;
    if (w)
        for (int i = 0; i < 4; i++)
            if (guests[i].parts && (i == a || i == b))
                away = fmaxf(away, w->shelter[i]);
    together *= 1 - ease(away * 3);
    for (int i = 0; i < 4; i++) {
        if (!guests[i].parts)
            continue;
        int partner = i == a || i == b, side = i == a ? 1 : -1;
        float y = homeY[i] + 19, x = homeX[i];
        if (partner) {
            x += (360 - side * 41 - x) * meet;
            y += (222 - y) * meet;
        } else
            x += 9 * pace * sinf(t * .75f + i);
        float hopping = partner ? hop8(6 * meet) * pace : .28f * pace * fabsf(cosf(t * .75f + i));
        int delivering = i == courier;
        if (delivering) {
            float go = ease((phase - .8f) / 5), home = ease((phase - 9.4f) / 5), path = go - home;
            side = homeX[i] < BOX_X ? 1 : -1;
            float dx = BOX_X - side * 31 - homeX[i], dy = 204 - homeY[i] - 19;
            x = homeX[i] + dx * path;
            y = homeY[i] + 19 + dy * path + 8 * arc7(path);
            hopping = fabsf(sinf(phase * 5.2f)) * arc7(path) * pace;
            for (int j = 1; j <= 8; j++) {
                float amount = j * .11f;
                if (amount < go && phase < 17)
                    oval(c, homeX[i] + dx * amount + (j % 2 ? 2 : -2),
                         homeY[i] + 19 + dy * amount + 8 * arc7(amount), 1.9f, 1.15f, 0x6282a4, 0x98c7de,
                         .8f * ease((17 - phase) / 4));
            }
        }
        // Walk from wherever the resident is now to the door, then step inside.
        float s = w ? w->shelter[i] : 0, walk = ease(s / WX_DOOR), enter = clamp01((s - WX_DOOR) / (1 - WX_DOOR));
        int house = w ? w->host[i] : i;
        float doorX = homeX[house], doorY = homeY[house] + 4;
        float heading = doorX - x;
        if (s > 0) {
            x += (doorX - x) * walk;
            y += (doorY - y) * walk;
            hopping = hopping * (1 - walk) + (s < WX_DOOR ? 2.2f * fabsf(sinf(t * 6.5f + i)) * pace : 0);
        }
        if (enter >= 1)
            continue;
        mini.size = (int)fmaxf(6, roundf(base * (1 - .18f * enter)));
        mini.scale = mini.size / 180.f;
        mini.scarf = guests[i].scarf;
        mini.face = guests[i].face;
        mini.gazeX = partner ? side * .89f : sinf(t * pace);
        mini.reach = partner ? side : i < 2 ? 1 : -1;
        mini.blink = fmodf(t + 1.73f * i, 4.3f) < .16f;
        mini.arm = (partner ? together : light == 2 ? .8f : 0) * (12 + 18 * sinf(t * 7 + i));
        if (delivering) {
            mini.reach = phase < 9.4f ? side : -side;
            mini.gazeX = mini.reach * .95f;
            mini.arm = phase < 7.5f ? 19 : 11 * sinf(phase * 6);
        }
        float open = w ? w->brolly[i] * (1 - enter) : 0;
        int hand = mini.reach < 0 ? -1 : 1;
        if (s > .02f && s < WX_DOOR && fabsf(heading) > 1) {
            mini.gazeX = heading > 0 ? .9f : -.9f;
            mini.reach = hand = heading > 0 ? 1 : -1;
        }
        if (open > .05f) {
            // The umbrella arm stays raised; it holds the handle.
            mini.arm = fmaxf(mini.arm, 14 * open);
            mini.reach = hand;
        }
        mini.lean = partner ? side * 6 * together : 0;
        float feet = y - 5 * hopping;
        oval(c, x, y, 21 * (1 - .3f * enter), 3, 0x516880, 0x7699b6, .44f * (1 - enter));
        drawSculpt(&mini, guests[i].parts, guests[i].parts, guests[i].look, 0, together * .52f, 0);
        pasteFaded(c, &mini, x, feet, 1 - enter);
        if (open > .02f)
            umbrella(c, x, feet - (guests[i].parts == 3 ? 55 : 40), open, hand, brollyColor[i]);
        if (delivering && phase < 7.6f && s <= 0) {
            float p = ease((phase - 6) / 1.6f);
            float px = x + 16 * side, py = y - 23 - 5 * hopping;
            envelope(c, px + (BOX_X - px) * p, py + (170 - py) * p - 10 * arc7(p), 1.05f - .8f * p);
        }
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
static inline void residents(Art *c, Art *buffer, const Guest guests[4], int a, int b, int walks, int light, float t,
                      int level) {
    residentsIn(c, buffer, guests, a, b, walks, light, t, level, NULL);
}

// One ice lantern per completed session, filling the two sides of the snowy path.
static void iceLights(Art *c, int count, float t) {
    for (int i = 0; i < count && i < 8; i++) {
        int side = (i % 2) ? 1 : -1;
        int pair = i / 2;
        float x = 360 + side * (155 - 39 * pair);
        float y = 220 + pair * (8 - pair * .92f);
        float flicker = .5f + .23f * sinf(4.7f * t + i) + .2f * sinf(6.4f * t + 2 * i);
        unsigned rim = pair % 2 ? 0xe2b8fb : 0x9cdfff;
        oval(c, x, y + 1, 17, 3.6f, 0x6a8fbd, 0x6384ae, .56f);
        oval(c, x, y + 1, 13, 2.9f, 0xffd182, 0xffbc82, .82f);
        glow(c, x, y - 8, 19 + 3 * flicker, 0xffb356);
        // A translucent, bevelled cup, wax, a warm flame and a snow rim.
        stroke(c, x, y - 6, x, y - 11, 7.8f, 0x49789b);
        stroke(c, x, y - 6, x, y - 11, 6.6f, rim);
        stroke(c, x, y - 6, x, y - 11, 5, 0xffac4b);
        oval(c, x, y - 6, 4.4f, 3.5f, 0xffffbb, 0xff8b35, 1);
        oval(c, x + .75f * sinf(5 * t + i), y - 10, 2.1f, 2 + 2.2f * flicker, 0xffffff, 0xfff7a4, 1);
        stroke(c, x - 5, y - 11, x - 5, y - 6, .85f, 0xf8ffff);
        oval(c, x, y - 15, 7.3f, 2.55f, 0xfffdfb, rim, 1);
        oval(c, x, y - 15, 4.25f, 1.1f, 0xffedbe, 0xe5a485, 1);
        oval(c, x, y, 8.1f, 1.9f, 0xfffded, 0xd6edff, .91f);
    }
}
// The preview has its own clock. It cannot alter the local history.
static int previewLights(float seconds) { return (int)fminf(8, 1 + floorf(fmaxf(0, seconds) * 1.55f)); }
static void festivalSky(Art *c, int count, float t) {
    if (count >= 8) {
        for (int i = 0; i < 141; i++) {
            float u = i / 140.f, x = 172 + u * 380;
            float f = sinf(3.141593f * u);
            float v = .5f + .5f * sinf(32 * u - t * .93f + cosf(14 * u + t * .35f));
            float y = 44 + 12 * sinf(7 * u + t * .39f) + 6 * sinf(16 * u + t * .55f);
            unsigned hue = mixRGB(0x6bffdb, 0xaf98ff, .5f + .5f * cosf(9 * u + .43f * t));
            oval(c, x, y - 3, 2.9f, 10 + v * 12, hue, 0x7ab5fe, f * (.16f + .18f * v));
            oval(c, x, y + 6, 3.3f, 2.1f, 0xd6ffff, hue, f * (.18f + .32f * v));
        }
    }
    if (count >= 4) {
        float p = fmodf(t + 1.6f, 5.8f) / 1.5f;
        if (p >= 1)
            return;
        float x = 514 - 173 * p, y = 23 + 43 * p + 7 * p * p, a = ease(7 * p) * ease(5 * (1 - p));
        for (int j = 1; j < 40; j++) {
            float q = j / 40.f;
            oval(c, x + j * 1.48f, y - j * (.38f + .10f * p), 1.6f, 1.3f - q, 0xfffbee, 0xffda87,
                 a * (1 - q) * .78f);
        }
        glow(c, x, y, 11 * a + .2f, 0xffcc61);
        oval(c, x, y, 1.6f, 6, 0xfffef9, 0xffdf81, a);
        oval(c, x, y, 5, 1.25f, 0xffffff, 0xffe486, a);
    }
}
