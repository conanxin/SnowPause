// The date belongs to the local calendar. The renderer receives only a season
// and an occasion, so a preview cannot change any dates or earn anything.
#pragma once
#include "social.h"
enum { ORDINARY, CHRISTMAS, NEW_YEAR, SPRING_FESTIVAL, BIRTHDAY };
static void flower15(Art *c, float x, float y, float r, unsigned color) {
    for (int i = 0; i < 6; i++) {
        float a = 1.047198f * i;
        oval(c, x + cosf(a) * r, y + sinf(a) * r, .59f * r, .59f * r, color, 0xff9857, 1);
    }
    oval(c, x, y, r * .71f, r * .71f, 0xffd23d, 0xa9461f, 1);
}
static void redLantern(Art *c, float x, float y, float r, int lit) {
    stroke(c, x, y - 14 * r, x, y + 21 * r, 1.65f * r, 0xffb72c);
    if (lit)
        glow(c, x, y, 24 * r, 0xff7c24);
    oval(c, x, y, 12 * r, 10 * r, 0xff4623, 0xa40829, 1);
    oval(c, x, y, 8 * r, 10 * r, 0xff6927, 0xe4181d, 1);
    oval(c, x, y, 3.5f * r, 10 * r, 0xffac31, 0xe52417, 1);
    for (int side = -1; side <= 1; side += 2)
        stroke(c, x - 5 * r, y + 10 * r * side, x + 5 * r, y + 10 * r * side, 1.6f * r, 0xffdb52);
    for (int i = -2; i <= 2; i++)
        stroke(c, x + i * r, y + 14 * r, x + i * r, y + 22 * r, .63f * r, 0xf33123);
}
static void annualDecor(Art *c, int event, int lit) {
    for (int d = -1; d <= 1; d += 2) {
        if (c->season) {
            for (int i = 0; i < 51; i++) {
                unsigned v = hash7(154 + i + (d + 1) * 142);
                float x = 360 + d * (89 + v % 186), y = 197 + (v >> 8) % 36;
                float h = 3 + v % 5;
                stroke(c, x, y, x + 1, y - h, .72f, 0x4a7749);
                if (c->season == 3)
                    oval(c, x, y, 3, 1.4f, v % 2 ? 0xff8635 : 0xffc028, 0xb9481e, .89f);
                else if (v % 3 == 1)
                    flower15(c, x + 1, y - h, 1.6f, c->season == 1 ? 0xfff5fb : 0xffed62);
            }
            if (c->season == 2)
                for (int i = 0; i < 6; i++) {
                    float x = 360 + d * (190 + i * 20), y = 183 + 9 * sinf(3.7f * i);
                    stroke(c, x, 207, x, y, 1.4f, 0x3e7644);
                    oval(c, x + 4, y + 12, 5, 2.3f, 0x93ba3b, 0x527c3f, 1);
                    flower15(c, x, y, 5.5f, 0xffe121);
                    oval(c, x, y, 4.3f, 4.3f, 0xb55c20, 0x6a3418, 1);
                }
        }
        if (event == CHRISTMAS) {
            float x = 360 + d * 255;
            spruce(c, x, 204, 1.31f, lit, 1);
            for (int i = 0; i < 13; i++) {
                float u = i / 13.f, xx = x + (30 - 18 * u) * sinf(2.47f * i), yy = 188 - u * 104;
                oval(c, xx, yy, 4, 4, i % 2 ? 0xe52c40 : 0xffc924, 0x922235, 1);
                oval(c, xx - 1, yy - 1, 1.3f, 1.3f, 0xfff6cf, 0xffca76, 1);
            }
            for (int i = -1; i <= 1; i++)
                present13(c, x + i * 23, 201 + i * 2, i == 0, i == 0 ? 1.14f : .83f);
        }
        if (event == SPRING_FESTIVAL || event == BIRTHDAY || event == NEW_YEAR) {
            float px = 360 + d * 38, py = 34;
            for (int i = 1; i <= 80; i++) {
                float u = i / 80.f, x = 360 + d * (38 + 237 * u), y = 34 + 16 * u + 27 * arc7(u);
                stroke(c, px, py, x, y, 1.2f, 0x723541);
                if (i % 10 == 5 && event == SPRING_FESTIVAL) {
                    stroke(c, x, y, x, y + 11, .9f, 0xe83523);
                    redLantern(c, x, y + 17, .68f + .24f * (i % 20 == 5), lit);
                } else if (i % 5 == 3 && event != SPRING_FESTIVAL) {
                    unsigned cols[] = {0xe74353, 0x32ccba, 0xffb833, 0x9775eb};
                    for (int j = 0; j < 13; j++)
                        stroke(c, x - 6 + j * .47f, y + 1 + j, x + 6 - j * .47f, y + 1 + j, .9f,
                               cols[(i / 5) % 4]);
                }
                px = x;
                py = y;
            }
        }
        if (event == SPRING_FESTIVAL)
            for (int j = 0; j < 2; j++)
                redLantern(c, 360 + d * (151 + 76 * j), 157 + 6 * j, 1.03f, lit);
        if (event == BIRTHDAY) {
            for (int i = -1; i <= 1; i++) {
                float x = 360 + d * (131 + 18 * i), y = 134 + i * i * 13;
                stroke(c, x, y, 360 + d * 131, 203, .8f, 0x593d41);
                oval(c, x, y, 12, 15, i < 0 ? 0xff697d : i ? 0xffcc52 : 0x47dce0, 0x8b457b, 1);
                oval(c, x - 5, y - 5, 3, 4, 0xffffff, 0xffeec8, .8f);
            }
        }
    }
    if (event == BIRTHDAY) {
        float x = 558, y = 216;
        oval(c, x, y, 29, 5, 0xfcf6d9, 0x568dc5, 1);
        for (int j = 0; j < 16; j++)
            stroke(c, x - 18, y - j, x + 18, y - j, 1.4f, j < 5 ? 0xe93e65 : j < 10 ? 0xffce66 : 0xff8099);
        oval(c, x, y - 16, 20, 4, 0xfff5e1, 0xffbdbe, 1);
        for (int i = -1; i <= 1; i++) {
            float a = x + i * 9;
            stroke(c, a, y - 17, a, y - 26, 1.8f, i ? 0x2da2cc : 0xf24651);
            oval(c, a, y - 30, 2.1f, 3.7f, 0xffeb61, 0xff6831, 1);
        }
    }
}
// "show" fades seasonal particles out while rain, fog or a blizzard takes over.
static void annualAir(Art *c, int season, int event, float t, int lit, float show) {
    if (show <= .01f)
        season = -1;
    if (!season)
        flakes7(c, t * .55f, .64f * show);
    else if (season > 0)
        for (int i = 0; i < (int)(40 * show + .5f); i++) {
            unsigned v = hash7(i + 1);
            float x = 69 + v % 568 + 14 * sinf(.9f * t + i), a = t * 1.8f + i;
            if (season == 2) {
                float y = 147 + (v >> 8) % 78 + 10 * cosf(a * .51f);
                float bright = .5f + .49f * cosf(a);
                if (lit && bright > .45f)
                    glow(c, x, y, 7 * bright, 0xffea62);
                oval(c, x, y, 1.8f, 1.7f, 0xfffc8b, 0xffbb17, bright);
            } else {
                float p = fmodf(t * (.079f + (v % 33) * .0017f) + (v >> 16) * .0001f, 1);
                float y = 52 + p * 177;
                unsigned color = season == 1 ? 0xffc0d6 : (i % 2 ? 0xff611c : 0xffc72f);
                float r = season == 1 ? 1.68f : 2.5f;
                stroke(c, x, y, x + cosf(a) * r * 1.65f, y + sinf(a) * r, r * .85f, color);
            }
        }
    if (event == NEW_YEAR || event == SPRING_FESTIVAL) {
        for (int i = 0; i < 4; i++) {
            float p = fmodf(t * .55f + i * .25f, 1);
            float x = 135 + i * 149, y = 46 + 17 * (i % 2);
            unsigned color = i % 2 ? 0xffbf32 : 0xff617c;
            for (int j = 0; j < 18; j++) {
                float angle = j * .349066f, dist = 42 * ease(p) * (j % 2 ? .68f : 1);
                float dx = dist * cosf(angle), dy = dist * sinf(angle) + p * p * 14;
                oval(c, x + dx, y + dy, 2, 2, 0xfff7b1, color, 1 - p);
                oval(c, x + .85f * dx, y + .85f * dy, 1.35f, 1.35f, color, color, 1 - p);
            }
        }
    }
}
