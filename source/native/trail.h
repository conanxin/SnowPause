// A short walk runs on the same elapsed clock as a normal outing.
// Commands carry the phase seen by the user, so a late click cannot spend wood.
#pragma once
#include "wildlife.h"
enum { WALK = 4, MEET = 1, INVITE = 2, VOLLEY = 3, GATHER = 4, WARM = 5 };
#define WALK_FIGHT 8.f
#define WALK_WOOD 12.8f
#define WALK_FIRE 21.8f
#define WALK_END 32.8f
#define LOG_FLIGHT .46f
static int chapter(const Outing *o) {
    if (o->mode != WALK)
        return 0;
    return o->age < 4            ? MEET
           : o->age < WALK_FIGHT ? INVITE
           : o->age < WALK_WOOD  ? VOLLEY
           : o->age < WALK_FIRE  ? GATHER
                                 : WARM;
}
static Outing fragment(const Outing *o, int mode, float start) {
    Outing child = *o;
    child.mode = mode;
    child.age -= start;
    child.path = child.age;
    child.lastAction -= start;
    return child;
}
static int trailTarget(const Outing *o) {
    Outing f = fragment(o, 1, WALK_FIGHT);
    return chapter(o) == INVITE ? 0 : target7(&f);
}
static int firewood(const Outing *o) {
    return (o->age >= WALK_WOOD + 3.1f) + (o->age >= WALK_WOOD + 4.1f) + o->extra - o->burned;
}
static int assist(Outing *o, int phase) {
    if (o->mode != WALK || chapter(o) != phase || o->age >= WALK_END || o->age - o->lastAction < .25f)
        return 0;
    switch (phase) {
    case MEET:
        if (o->waved)
            return 0;
        o->waved = 1;
        o->wavedAt = o->age;
        break;
    case INVITE:
    case VOLLEY: {
        int next = trailTarget(o);
        if (next >= 2 || armed7(o, next))
            return 0;
        o->armed |= 1u << next;
        break;
    }
    case GATHER:
        if (o->extra >= 3)
            return 0;
        o->extra++;
        break;
    case WARM:
        if (firewood(o) <= 0 || o->burned >= 5 || o->age + LOG_FLIGHT > WALK_END)
            return 0;
        o->tossed[o->burned++] = o->age;
        break;
    default:
        return 0;
    }
    o->lastAction = o->age;
    return 1;
}
// A second click may arrive before the first bundle lands. Keep both flights
// visible, and light the fire only when the first one actually reaches it.
static float lastLanding(const Outing *o) {
    for (int i = o->burned - 1; i >= 0; i--) {
        float at = o->tossed[i] + LOG_FLIGHT;
        if (at <= o->age)
            return at;
    }
    return -10;
}
static float pileX(int slot) { return 306 + (slot % 2) * 16; }
static float pileY(int slot) { return 229 - 8 * (slot / 2); }
static void log8(Art *c, float x, float y, float k, int side) {
    for (int n = 0; n < 3; n++) {
        float dy = (n - 1) * 5.4f * k, dx = (n % 2) * 3 * k;
        stroke(c, x - 15 * k + dx, y + dy + side * 3 * k, x + 14 * k + dx, y + dy - side * 3 * k, 3.55f * k,
               0x683123);
        stroke(c, x - 14 * k + dx, y + dy + side * 3 * k - k, x + 14 * k + dx, y + dy - side * 3 * k - k,
               1.38f * k, 0xc07636);
        oval(c, x + side * 14 * k + dx, y + dy - 3 * k, 3.6f * k, 3.62f * k, 0xffce83, 0xb4572e, 1);
        oval(c, x + side * 14 * k + dx, y + dy - 3 * k, 1.64f * k, 1.8f * k, 0xa3502c, 0xffcb8e, 1);
    }
    for (int d = -1; d <= 1; d += 2)
        stroke(c, x + (6 * d + 1) * k, y - 7 * k, x + 6 * d * k, y + 7 * k, 1.46f * k, 0xf2bf73);
}
static void invitation(Art *c, float x, float y, float size, int yes) {
    if (size < .04f)
        return;
    int d = yes ? -1 : 1;
    stroke(c, x - 8 * d * size, y + 9 * size, x - 19 * d * size, y + 21 * size, 4 * size, 0xfffcf1);
    oval(c, x, y, 26 * size, 20 * size, 0xffffff, 0xadc6ed, .97f);
    oval(c, x, y, 24 * size, 18.2f * size, 0xfffef9, 0xfff2d9, 1);
    if (yes) {
        for (int j = -1; j <= 1; j += 2) {
            oval(c, x + j * 5.2f * size, y - 3 * size, 6.6f * size, 6.7f * size, 0xff7064, 0xe44c50, 1);
            for (int i = 0; i < 11; i++)
                stroke(c, x + size * j * (9 - i * .9f), y + size * i, x, y + size * i, 1.25f * size,
                       0xe64c50);
        }
    } else {
        for (int j = 0; j < 6; j++) {
            float a = 1.0472f * j, dx = cosf(a) * size, dy = sinf(a) * size;
            stroke(c, x, y, x + 12 * dx, y + 12 * dy, 1.64f * size, 0x277fbd);
            for (int n = -1; n <= 1; n += 2)
                stroke(c, x + 6 * dx, y + 6 * dy, x + 9 * dx + n * 3 * dy, y + 9 * dy - n * 3 * dx,
                       1.13f * size, 0x277fbd);
        }
    }
}
static void pathFrame(Art *c, Art *actor, const Outing *o) {
    float t = o->age, boost = pulse7(o);
    int part = chapter(o);
    float z = actor->scale / c->scale;
    if (part == VOLLEY) {
        Outing fight = fragment(o, 1, WALK_FIGHT);
        playRound(c, actor, &fight);
        return;
    }
    if (part == WARM) {
        Outing fire = fragment(o, 3, WALK_FIRE - 2.25f);
        fire.lastAction = lastLanding(o) - (WALK_FIRE - 2.25f);
        playRound(c, actor, &fire);
        for (int i = 0; i < firewood(o); i++)
            log8(c, pileX(i), pileY(i), .61f, 1);
        for (int i = 0; i < o->burned; i++) {
            float u = (t - o->tossed[i]) / LOG_FLIGHT;
            if (u < 0 || u >= 1)
                continue;
            int slot = 1 + o->extra - i;
            float x = pileX(slot) + (360 - pileX(slot)) * u;
            float y = pileY(slot) + (205 - pileY(slot)) * u - 45 * arc7(u);
            log8(c, x, y, .61f * (1 - .78f * ease((u - .72f) / .28f)), 1);
        }
        return;
    }
    for (int i = 0; i < 2; i++) {
        int d = i ? -1 : 1;
        Guest g = o->guest[i];
        float s = t - .74f * i, p = ease(s / 3), x = 206 + 308 * i - d * 112 * (1 - p);
        float wave = ease((s - 2.9f) / .62f) * (1 - ease((s - 6.4f) / .77f));
        float cheer = part == MEET && o->waved ? boost : 0;
        float lift = (wave + .67f * cheer) * (9 + 13 * sinf(s * 9));
        float foot = 222 - 8 * hop8(4 * p) - 8 * cheer, lean = 4 * sinf(s * 4) * (wave + cheer),
              joy = .62f * wave + .36f * cheer;
        float pickup = 0, putdown = 0, bend = 0;
        if (part == GATHER) {
            float a = t - WALK_WOOD - i;
            float outward = ease(a / 2.2f), back = ease((a - 3.45f) / 3.3f);
            x += d * (-33 * outward + 92 * back);
            foot = 222 - 5 * hop8(2 * outward) - 7 * hop8(4 * back);
            pickup = ease((a - 2.75f) / .95f);
            putdown = ease((a - 6.6f) / .89f);
            bend = ease((a - 2) / .8f) * (1 - pickup) + .78f * putdown * (1 - ease((a - 7.45f) / .55f));
            lift = -(g.parts == 2 ? 34 : 77) * bend - 10 * pickup * (1 - putdown);
            lean = 11 * bend;
            joy = 0;
        }
        actor->scarf = g.scarf;
        actor->face = g.face;
        actor->reach = d;
        actor->arm = lift;
        actor->lean = lean * d;
        actor->gazeX = .87f * d;
        actor->gazeY = bend - .26f * wave;
        actor->blink = fmodf(t + 2.62f * i, 4.25f) < .13f;
        oval(c, x, 224, 45, 5, 0x284a75, 0x49648b, .34f);
        drawSculpt(actor, g.parts, g.parts, g.look, 0, joy, 0);
        paste7(c, actor, x, foot);
        if (part == GATHER) {
            float handX = x + d * 56 * z, handY = foot - z * ((g.parts == 2 ? 49.1f : 91.68f) + lift);
            float ground = 220 + 280 * i, bx = ground + (handX - ground) * pickup,
                  by = 214 + (handY - 214) * pickup;
            bx += (pileX(i) - bx) * putdown;
            by += (pileY(i) - by) * putdown - 14 * arc7(putdown);
            log8(c, bx, by, 1 - .39f * putdown, d);
        } else {
            float signal = i ? (o->armed ? 4.15f : 5.72f) : 3.8f;
            float amount = ease((t - signal) / .37f) * (1 - ease((t - 7.48f) / .47f));
            invitation(c, x + 73 * d, 92 + 4 * sinf(t * 3 + i), amount, i);
        }
    }
    if (part == GATHER) {
        for (int i = 0; i < o->extra; i++) {
            float movement = i + 1 == o->extra ? boost : 0;
            log8(c, pileX(i + 2), pileY(i + 2) - movement * 52, .61f, 1);
        }
        if (o->extra && boost > .02f)
            powder7(c, 314, 221, 1 - boost, 12, 0x9ac5ea, 39);
    }
    flakes7(c, t, .8f);
}
static void playFrame(Art *c, Art *actor, const Outing *o) {
    if (o->mode == WALK)
        pathFrame(c, actor, o);
    else
        playRound(c, actor, o);
    float nod = o->waved ? arc7(clamp01((o->age - o->wavedAt - .18f) / .92f)) : 0;
    float bounce = 0;
    if (o->mode == 1 || o->mode == WALK) {
        float t = o->age - (o->mode == WALK ? WALK_FIGHT : 0);
        for (int i = 0; i < (o->mode == WALK ? 2 : 6); i++) {
            float delay = t - impact7(i) - .09f;
            bounce += arc7(clamp01(delay / .56f)) * (armed7(o, i) ? .44f : 1);
        }
    }
    float spark = o->mode == WALK ? lastLanding(o) : o->mode == 3 ? o->lastAction : -10;
    visitors(c, o->age, 0, 0, nod, bounce, arc7(clamp01((o->age - spark - .12f) / .56f)));
}
