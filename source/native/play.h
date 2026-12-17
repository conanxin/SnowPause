// The outing renderer is independent of Win32. Time is measured in seconds.
#pragma once
#include "grove.h"
typedef struct {
    int parts, look, scarf, face;
} Guest;
typedef struct {
    int mode;
    Guest guest[2];
    float age, path, lastAction;
    int catches, boostCount;
    int waved, extra, burned;
    float wavedAt, tossed[5];
    unsigned armed; // Keep each turn independent while the previous catch sparkles.
} Outing;
static void playRound(Art *c, Art *actor, const Outing *o);
static void paste7(Art *dst, Art *src, float cx, float feet);
static void flakes7(Art *c, float t, float opacity);
static void powder7(Art *c, float x, float y, float t, int count, unsigned tint, float spread);
static float elapsed7(const Outing *o) { return o->mode == 2 ? o->path : o->age; }
static int turn7(const Outing *o) { return (int)(o->age / 2.4f); }
static float beat7(const Outing *o) { return o->age - 2.4f * turn7(o); }
static float impact7(int i) { return i * 2.4f + 1.67f; }
static int target7(const Outing *o) {
    int i = turn7(o);
    return i + (o->age >= impact7(i));
}
static int armed7(const Outing *o, int i) { return i >= 0 && i < 6 && (o->armed & (1u << i)); }
static float throwProgress(float t) { return clamp01((t - .52f) / 1.15f); }
static float arc7(float u) { return 4 * u * (1 - u); }
static float pulse7(const Outing *o) { return 1 - ease((o->age - o->lastAction) / 1.55f); }
#include "trail.h"
static float duration7(int game) {
    return game == WALK ? WALK_END : game == 1 ? 14.4f : game == 2 ? 12.f : 18.f;
}
static void tick7(Outing *o, float dt) {
    if (dt <= 0)
        return;
    float t = o->age;
    o->age += dt;
    o->path += dt;
    if (o->mode == 2) {
        // Integrate a decaying boost, even when the frame rate changes.
        float a = t - o->lastAction, b = o->age - o->lastAction;
        o->path += .88f * (expf(-2.2f * a) - expf(-2.2f * b));
    }
    if (o->mode == 1 || o->mode == WALK) {
        for (int i = 0; i < (o->mode == 1 ? 6 : 2); i++) {
            float impact = impact7(i) + (o->mode == 1 ? 0 : WALK_FIGHT);
            if (armed7(o, i) && t < impact && o->age >= impact)
                o->catches++;
        }
    }
}
static int join7(Outing *o) {
    if (!o->mode || o->mode == WALK || elapsed7(o) >= duration7(o->mode) || o->age - o->lastAction < .24f)
        return 0;
    if (o->mode == 1) {
        int next = target7(o);
        if (armed7(o, next) || next >= 6)
            return 0;
        o->armed |= 1u << next;
    }
    o->lastAction = o->age;
    o->boostCount++;
    return 1;
}
static void paste7(Art *dst, Art *src, float cx, float feet) {
    int dx = (int)roundf(cx * dst->scale - src->size * .5f),
        dy = (int)roundf(feet * dst->scale - src->scale * 160);
    for (int y = 0; y < src->size; y++) {
        int yy = y + dy;
        if (yy < 0 || yy >= artRows(dst))
            continue;
        for (int x = 0; x < src->size; x++) {
            int xx = dx + x;
            if (xx < 0 || xx >= dst->size)
                continue;
            uint32_t a = src->px[y * src->size + x];
            if (!a)
                continue;
            uint32_t *b = dst->px + yy * dst->size + xx;
            unsigned inv = 255 - (a >> 24);
            if (!inv)
                *b = a;
            else {
                unsigned z = 0;
                for (int j = 0; j < 32; j += 8)
                    z |= (((((*b >> j) & 255) * inv + 127) / 255) + ((a >> j) & 255)) << j;
                *b = z;
            }
        }
    }
}
typedef struct {
    float x, y, angle, radius;
} Ball;
static Ball roller7(float path) {
    float f = fminf(3.f, path / 4);
    int leg = (int)f;
    float phase = leg % 2 ? 1 - ease(f - leg) : ease(f - leg);
    float radius = 14 + 11 * (leg + ease(f - leg));
    // Integrate distance / radius for each direction of travel.
    float angle = 0;
    for (int k = 0; k <= leg; k++) {
        float start = 14 + 11 * k, end = k == leg ? radius : start + 11;
        angle += (k % 2 ? -1 : 1) * (144.f / 11) * logf(end / start);
    }
    return (Ball){288 + 144 * phase, 224 - radius, angle, radius};
}
static void flakes7(Art *c, float t, float opacity) {
    for (int i = 0; i < 66; i++) {
        float v = (hash7(37 + i) % 100) / 100.f, k = .64f + 1.26f * v;
        float x = 30 + (hash7(222 + i) % 655) + 9 * sinf(1.65f * t + i * 7);
        float y = fmodf(hash7(83 + i) % 227 + t * (13 + 23 * v), 227);
        float alpha = opacity * ease((y - 22) / 28) * ease((227 - y) / 15);
        oval(c, x, y, k + .04f, k + .04f, 0xffffff, 0xb9dffe, .87f * alpha);
    }
}
static void powder7(Art *c, float x, float y, float t, int count, unsigned tint, float spread) {
    if (t < 0 || t >= 1)
        return;
    for (int i = 0; i < count; i++) {
        float a = i * 2.399963f, r = spread * (.51f + .49f * sinf(i * 18.46f));
        float xx = x + t * cosf(a) * r, yy = y - t * (28 + sinf(a) * r) + 64 * t * t;
        float size = 1 + ((i * 23) % 5) * .56f;
        oval(c, xx, yy, size, size, 0xffffff, tint, 1 - t * t);
    }
}
static void flurry7(Art *c, Ball b) {
    oval(c, b.x, 224, b.radius * .95f, 5, 0x466b93, 0x274568, .36f);
    snowOrb(c, b.x, b.y, b.radius, b.radius);
    for (int i = 0; i < 20; i++) {
        float a = b.angle + i * 2.4f, r = b.radius * (.27f + .58f * (hash7(i) % 91) / 91);
        float x = b.x + r * cosf(a), y = b.y + r * sinf(a);
        float k = .4f + .031f * b.radius;
        oval(c, x, y, k, k, i % 3 ? 0xffffff : 0x99bedb, 0xa7cfe8, .98f);
    }
    for (int i = 0; i < 3; i++) {
        float a = b.angle + i * 2.094395f, r = b.radius * .75f;
        stroke(c, b.x + r * cosf(a), b.y + r * sinf(a), b.x + r * cosf(a + .29f), b.y + r * sinf(a + .29f),
               1.2f, 0xb1d5ef);
    }
}
static void camp7(Art *c, float t, float boost, int actors) {
    float x = 360, y = 218;
    float heat = 1 + .07f * sinf(9 * t) + .035f * cosf(14 * t) + .5f * boost;
    oval(c, x, y + 4, 93 * heat, 11, 0xffe4a8, 0xe79d49, .54f);
    oval(c, x, y + 5, 58, 7, 0x5b4552, 0x6a5872, .44f);
    for (int i = 0; i < 12; i++) {
        float a = i * 6.283185f / 12;
        oval(c, x + 42 * cosf(a), y + 7 * sinf(a), 9, 5.5f, 0xa3928b, 0x3e4357, 1);
    }
    glow(c, x, y - 25, 63 * heat, 0xff8829);
    for (int i = 0; i < 5; i++) {
        int d = i % 2 ? 1 : -1;
        float a = x + d * (27 - 4 * i), b = y + 3 - i * 3;
        stroke(c, a, b, x - d * 17, b - 12, 6, 0x622e22);
        stroke(c, a, b - 3, x - d * 17, b - 14, 1.6f, 0xb34c22);
        oval(c, a, b, 4.8f, 5.3f, 0xffb55d, 0x813921, 1);
        oval(c, a, b, 2.9f, 3.4f, 0x8c4021, 0x63311b, 1);
    }
    for (int i = 0; i < 6; i++) {
        float k = i * 6.28f / 6, xx = x + 17 * sinf(k),
              h = (37 + 12 * cosf(k) + 8 * sinf(5 * t + i * 5)) * heat;
        for (int j = 0; j < 20; j++) {
            float f = j / 20.f, w = (10 - 8 * f) * (.85f + .18f * sinf(5 * t + i + f * 6));
            oval(c, xx + f * 7 * sinf(5 * t + i + f * 4), y - 11 - f * h, w, 5.8f,
                 mixRGB(0xffe476, 0xff6c28, f), 0xff5522, .84f);
        }
    }
    for (int i = 0; i < 12; i++) {
        float f = i / 12.f;
        oval(c, x + 4 * sinf(t * 6 + f * 4), y - 10 - f * 34 * heat, 14 - 12 * f, 6, 0xffffc0, 0xffca46,
             .96f);
    }
    glow(c, x, y - 19, 29, 0xffd767);
    for (int i = 0; i < 23; i++) {
        float u = fmodf(t * (.48f + .043f * (i % 6)) + i * .38197f, 1.f);
        float xx = x + sin(i * 12.31f + t * 1.7f) * u * 35 + 15 * cosf(i * 17.53f);
        float yy = y - 24 - u * (64 + 36 * sinf(i * 7.f) + boost * 42);
        if (i < 5)
            glow(c, xx, yy, 5, 0xff9343);
        oval(c, xx, yy, 1.32f, 2.17f, 0xfff8aa, 0xff6c29, (1 - u) * .94f);
    }
    if (actors && boost > .03f) {
        // Fresh sparks rise as the new wood catches.
        for (int i = 0; i < 26; i++) {
            float f = 1 - boost;
            oval(c, x + f * 65 * sinf(i * 7.34f), y - 30 - f * (76 + 41 * cosf(i * 3.3f)), 1.45f, 2.75f,
                 0xffe263, 0xff9326, boost);
        }
    }
}
static void mug7(Art *c, float x, float y, int side, float t) {
    float handle = x - 9 * side;
    oval(c, handle, y + 5, 6, 5, 0x883a28, 0x673140, 1);
    oval(c, handle, y + 5, 3.5f, 3.1f, 0xfff5d5, 0xc48954, 1);
    stroke(c, x - 4, y + 6, x + 4, y + 6, 6, side == 1 ? 0xc1432d : 0x196869);
    stroke(c, x - 8, y, x + 8, y, 1.6f, 0xffecbe);
    oval(c, x, y + 5, 2, 2, 0xffe5af, 0xffcf85, 1);
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 10; i++) {
            float u = fmodf(i * .1f + t * .76f, 1);
            oval(c, x + (k ? 3 : -3) + 2.3f * sinf(u * 8 + t * 3 + k), y - 2 - 22 * u, 1.8f, 2, 0xfff6e1,
                 0xfff5e5, .65f * (1 - u));
        }
}
static void playRound(Art *c, Art *actor, const Outing *o) {
    float t = o->age, boost = pulse7(o), bt = beat7(o);
    int turn = turn7(o), caught = armed7(o, turn), from = turn % 2;
    float arm[2] = {0}, foot[2] = {222, 222}, lean[2] = {0}, joy[2] = {0}, look[2] = {0}, x[2] = {206, 514};
    float u = throwProgress(bt), cy[2] = {0};
    Ball ball = roller7(o->path);
    if (o->mode == 1) {
        float wind = ease(bt / .44f), toss = ease((bt - .32f) / .25f),
              hit = arc7(clamp01((bt - 1.64f) / .56f));
        int to = 1 - from;
        lean[from] = (-5 * wind + 14 * toss) * (1 - ease((bt - .57f) / .56f));
        arm[from] = (-17 * wind + 35 * toss) * (1 - ease((bt - .6f) / .44f));
        foot[from] -= 8 * arc7(clamp01((bt - .31f) / .56f));
        arm[to] = caught ? 18 * ease((bt - 1.08f) / .35f) * (1 - ease((bt - 1.82f) / .5f)) : 0;
        lean[to] = (caught ? 5 : -10) * hit;
        foot[to] -= (caught ? 12 : 5) * hit;
        joy[to] = hit;
        look[0] = look[1] = -arc7(u);
    } else if (o->mode == 2) {
        int leg = (int)(o->path / 4);
        float p = clamp01(o->path / 4 - leg), q = ease(p);
        float step = powf(sinf(3.14159265f * p * 5), 2);
        int a = leg % 2, b = 1 - a;
        float push = 144 * q;
        float offset = push - (ball.radius - 14);
        x[a] = a ? 504 - offset : 216 + offset;
        x[b] = b ? 504 + (ball.radius - 14) : 216 - (ball.radius - 14);
        // Meet the ball at the turn. Then the previous pusher backs away.
        float back = leg > 0 ? 144 * (1 - ease(p / .55f)) : 0;
        x[b] += b ? -back : back;
        foot[a] -= step * 5;
        lean[a] = 7 * arc7(q);
        arm[a] = o->guest[a].parts == 2 ? -9 : -37;
        arm[b] = -15;
        look[a] = look[b] = .8f;
        joy[b] = ease((p - .77f) / .23f);
    } else {
        float f = ease(t / 2.25f) * (1 - ease((t - 15.75f) / 2.25f));
        for (int i = 0; i < 2; i++) {
            x[i] += (i ? -1 : 1) * 59 * f;
            foot[i] -= 6 * powf(sinf(9.424778f * f), 2);
            lean[i] = (4 + 2 * sinf(2 * t + i)) * f;
            arm[i] = f * (4 + 9 * powf(fmaxf(0, sinf(t * 1.86f + i * 3)), 2));
            look[i] = .52f;
            joy[i] = .26f * boost;
        }
    }
    for (int i = 0; i < 2; i++) {
        Guest g = o->guest[i];
        int d = i ? -1 : 1;
        actor->face = g.face;
        actor->scarf = g.scarf;
        actor->reach = d;
        actor->lean = d * lean[i];
        actor->arm = arm[i];
        actor->gazeX = .91f * d;
        actor->gazeY = look[i];
        actor->blink = fmodf(t + i * 2.53f + .33f, 4.76f) < .14f;
        float z = actor->scale / c->scale;
        cy[i] = foot[i] - z * ((g.parts == 2 ? 49.1f : 91.68f) + arm[i]);
        oval(c, x[i], 224, 47, 5.4f, 0x39577d, 0x6e8eb7, .37f);
        drawSculpt(actor, g.parts, g.parts, g.look, 0, joy[i], 0);
        paste7(c, actor, x[i], foot[i]);
        if (o->mode == 3) {
            glow(c, x[i] + d * 25, 181, 44, 0xff9432);
            mug7(c, x[i] + d * 56 * z, cy[i] - 4, d, t + i);
        }
    }
    if (o->mode == 1) {
        int to = 1 - from, d = from ? -1 : 1;
        float k = actor->scale / c->scale;
        // Keep the flight continuous when a player reaches out in midair.
        float reach = caught ? ease((bt - 1.13f) / .53f) : 0;
        float startX = x[from] + d * 60 * k, endX = x[to] - d * (20 + 39 * reach) * k;
        float startY =
            bt < .52f ? cy[from] - 7 : 222 - ((o->guest[from].parts == 2 ? 49.1f : 91.68f) + 18) * k - 12;
        float endY = foot[to] - (o->guest[to].parts == 2 ? 65 : 87) * k;
        endY += reach * (cy[to] - 7 - endY);
        float bx = startX + (endX - startX) * u,
              by = startY + (endY - startY) * u - (turn % 3 == 0 ? 81 : 68) * arc7(u);
        if (bt < 1.67f || (caught && bt < 2.17f)) {
            float r = (9.7f + .9f * (turn % 3)) * ease(bt / .21f) * (1 - ease((bt - 1.92f) / .25f));
            if (u > 0 && u < 1)
                for (int i = 1; i <= 7; i++) {
                    float v = fmaxf(0, u - i * .018f);
                    oval(c, startX + (endX - startX) * v,
                         startY + (endY - startY) * v - (turn % 3 == 0 ? 81 : 68) * arc7(v), 4 - .42f * i,
                         3.8f - .4f * i, 0xffffff, 0xb5dbff, .8f - .08f * i);
                }
            if (r > .35f)
                snowOrb(c, bx, by, r, r);
        }
        if (caught && bt > 1.64f) {
            glow(c, bx, by, 26, 0xffcc50);
            for (int i = 0; i < 7; i++) {
                float a = i * 6.283f / 7, dist = 15 + 13 * ease((bt - 1.64f) / .57f);
                oval(c, bx + dist * cosf(a), by + dist * sinf(a), 2.3f, 2.4f, 0xfff9b6, 0xffae36,
                     1 - ease((bt - 1.98f) / .38f));
            }
        } else
            powder7(c, bx, by, (bt - 1.67f) / .65f, 34, 0xa6c3ea, 57);
    } else if (o->mode == 2) {
        oval(c, 360, 224, 96, 2, 0x87aacd, 0xd4e8ff, .47f);
        flurry7(c, ball);
        if (boost > .01f)
            powder7(c, ball.x, 215, 1 - boost, 24, 0xbbdefd, 60);
    } else
        camp7(c, t, boost, 1);
    flakes7(c, t, .87f);
}
