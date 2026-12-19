// Desktop visits, shared between the live village and headless renderer.
#pragma once
#include "hamlet.h"
#define MEETING_MS 12000
enum { DROP_IN = 1, EXCHANGE, STROLL };
enum { SUNNY, KIND, QUIET };
typedef struct {
    int kind, slot[2], nature[2], bond;
    Guest guest[2];
} Encounter;
static int awakeAt(int shift, int hour) {
    if (shift == 0)
        return hour >= 6 && hour < 20;
    if (shift == 2)
        return hour >= 11 || hour < 1;
    return hour >= 8 && hour < 22;
}
static int preferredPlan(int nature, int turn) {
    // Every third invitation offers a different activity.
    int favorite = nature == KIND ? EXCHANGE : nature == QUIET ? STROLL : DROP_IN;
    return turn % 3 == 2 ? favorite % 3 + 1 : favorite;
}
static void present13(Art *c, float x, float y, int blue, float s) {
    unsigned ribbon = blue ? 0xffca59 : 0xffdb71, ink = blue ? 0x135071 : 0xa42544,
             paper = blue ? 0x1d9ba9 : 0xf14e59;
    for (int i = -7; i <= 7; i++) {
        stroke(c, x - 10 * s, y + i * s, x + 10 * s, y + i * s, 1.3f * s, i == 7 ? ink : paper);
    }
    stroke(c, x - 11 * s, y - 6 * s, x + 11 * s, y - 6 * s, 2.2f * s, ink);
    stroke(c, x - 11 * s, y - 8 * s, x + 11 * s, y - 8 * s, 2 * s, paper);
    stroke(c, x, y - 9 * s, x, y + 7 * s, 2 * s, ribbon);
    for (int d = -1; d <= 1; d += 2) {
        oval(c, x + d * 4.5f * s, y - 12 * s, 4.7f * s, 3.9f * s, ribbon, 0xee9840, 1);
        oval(c, x + d * 4.8f * s, y - 12 * s, 2.3f * s, 1.6f * s, ink, ink, 1);
        stroke(c, x, y - 10 * s, x + 5 * d * s, y - 6 * s, .9f * s, ribbon);
    }
    oval(c, x, y - 10 * s, 2.6f * s, 2.5f * s, 0xfff2ad, ribbon, 1);
}
static void cocoa13(Art *c, float x, float y, int side, float t) {
    unsigned color = side == 1 ? 0xbc3e49 : 0x147a84;
    oval(c, x - 7 * side, y, 5.5f, 5.5f, 0xfaf3db, color, 1);
    stroke(c, x - 3, y, x + 3, y, 6.5f, color);
    oval(c, x, y - 6, 9, 3, 0xfff8ce, 0xf2d6ac, 1);
    oval(c, x, y - 6, 7.4f, 1.9f, 0x683e2a, 0x9e5f3c, 1);
    oval(c, x + 2, y - 7, 2.2f, 1.65f, 0xfffdf0, 0xf7bb94, 1);
    for (int j = 0; j < 9; j++) {
        float p = fmodf(t * .8f + j / 9.f, 1);
        oval(c, x + 3 * sinf(6 * p + t * 2 + side), y - 10 - 16 * p, 1.6f + p, 2 + p, 0xfffef7, 0xc4e5ff,
             .8f * (1 - p));
    }
}
static void encounterFrame(Art *c, Art *buffer, const Encounter *e, float seconds) {
    const float t = fmaxf(0, fminf(12, seconds));
    float arrive = ease((t - .25f) / 3.35f), depart = ease((t - 8.6f) / 3.1f), gather = arrive - depart;
    float welcome = ease((t - 2.7f) / 1.1f) - ease((t - 7.7f) / 1.1f);
    int left = e->slot[0] < e->slot[1] ? 0 : 1;
    float mid = e->kind == DROP_IN ? fminf(474, fmaxf(250, homeX[e->slot[1]])) : 360;
    float walk =
        e->kind == STROLL ? 122 * (ease((t - 2.3f) / 4.5f) - ease((t - 7.7f) / 3.8f)) - 72 * gather : 0;
    float handX[2], handY[2], outsideX[2], outsideY[2];
    for (int i = 0; i < 2; i++) {
        Guest g = e->guest[i];
        int slot = e->slot[i], side = i == left ? 1 : -1, nature = e->nature[i];
        float x0 = homeX[slot], y0 = homeY[slot] + 17;
        float half = e->kind == DROP_IN ? 43 : 50;
        float x = x0 + (mid - half * side - x0) * gather + walk;
        float y = y0 + (216 - y0) * gather + 4 * arc7(gather);
        float stride = fminf(1, arc7(gather) + (e->kind == STROLL ? welcome : 0));
        float beat = nature == SUNNY ? 6.4f : nature == KIND ? 5.2f : 4.3f;
        float hop = (nature == SUNNY ? 7 : nature == KIND ? 5 : 3) * stride * fabsf(sinf(beat * t + slot));
        float wave = nature == SUNNY ? 21 : nature == KIND ? 12 : 6;
        float lift = welcome * (e->kind == DROP_IN    ? 7 + wave * sinf(5 * t + i)
                                : e->kind == EXCHANGE ? 12 + 3 * sinf(3 * t)
                                                      : 5);
        float size = 76 + 26 * gather;
        Art mini = {.px = buffer->px,
                    .size = (int)fmaxf(6, roundf(c->scale * size)),
                    .scarf = g.scarf,
                    .face = g.face};
        mini.scale = mini.size / 180.f;
        mini.gazeX = e->kind == STROLL && welcome > .65f ? (t < 7 ? .9f : -.9f) : side * .95f;
        mini.blink = fmodf(t + 1.17f * i, 3.75f) < .18f;
        mini.reach = side;
        mini.arm = lift;
        mini.lean = side * (nature == QUIET ? 4 : 8) * welcome + 3 * sinf(beat * t) * stride;
        if (e->kind == STROLL) {
            for (int j = 0; j < 12; j++) {
                float p = j / 12.f;
                if (t > 2.3f + 4.5f * p)
                    oval(c, 288 - half * side + 122 * ease(p), 217 + (j % 2) * 3, 2.6f, 1.4f, 0x6995bf,
                         0x93b9d5, .83f * gather);
            }
        }
        oval(c, x, y, 24, 3.8f, 0x6384a3, 0x759ec8, .44f);
        float smile = welcome * (.55f + .26f * sinf(4 * t + i));
        drawSculpt(&mini, g.parts, g.parts, g.look, 0, smile, 0);
        paste7(c, &mini, x, y - hop);
        handX[i] = x + side * (size * .30f + 4);
        handY[i] = y - hop - (g.parts == 3 ? 93 + lift : 50 + lift) * size / 180.f;
        if (e->kind == EXCHANGE) {
            // Follow the free hand, including its wave and the shrinking figure on the walk home.
            float wrist = (g.parts == 3 ? 91.f : 50.f) + (side < 0 ? 16 * smile : 0);
            outsideX[i] = x - side * (size * .29f + 3);
            outsideY[i] = y - hop - wrist * size / 180.f;
        }
        if (e->kind == DROP_IN && welcome > .4f)
            cocoa13(c, handX[i], handY[i], side, t);
    }
    if (e->kind == EXCHANGE) {
        // Toss to the free hand. A high arc clears hats and the other parcel, in either direction.
        for (int i = 0; i < 2; i++) {
            float u = ease((t - 3.75f - i * 1.72f) / 1.55f);
            int recipient = 1 - i;
            float x = handX[i] + (outsideX[recipient] - handX[i]) * u;
            float y = handY[i] + (outsideY[recipient] - handY[i]) * u - 72 * arc7(u);
            present13(c, x, y, i, .94f);
        }
    }
    float signal = ease((t - 6.85f) / .53f) - ease((t - 8.05f) / .75f);
    if (signal > 0) {
        invitation(c, mid + walk, 108 + 2 * sinf(6 * t), signal * (e->bond >= 5 ? 1.18f : .92f), 1);
        if (e->bond >= 2)
            for (int d = -1; d <= 1; d += 2)
                for (int j = 0; j < (e->bond >= 5 ? 3 : 1); j++) {
                    float x = mid + walk + d * (32 + j * 7), y = 105 + 10 * sinf(4 * t + j);
                    glow(c, x, y, 8 * signal, 0xffc467);
                    stroke(c, x - 3 * signal, y, x + 3 * signal, y, .9f, 0xffea9a);
                    stroke(c, x, y - 4 * signal, x, y + 4 * signal, .9f, 0xfff9c6);
                }
    }
}
