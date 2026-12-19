// Village weather, night and moon. Platform independent: the desktop, the panel
// previews and the tests share one state machine. The panel decides the weather
// from the local date and period; this file only animates and draws it.
// Weather never touches timers, reminders, friendships, gifts or the desktop snow.
#pragma once
enum { WX_CLEAR, WX_RAIN, WX_STORM, WX_FOG, WX_SNOW, WX_KINDS };
typedef struct {
    int kind, target; // drawn kind, requested kind
    float level;      // intensity of the drawn kind, 0..1
    float shelter[4]; // 0 outdoors, .82 at the door, 1 inside
    float brolly[4];  // umbrella opened
    int host[4];      // the house a resident walks into
    int awake[4];
    int calm, ready;
} Climate;
#define WX_RISE 2.5f   // seconds for weather to set in
#define WX_FALL 2.0f   // seconds for it to clear
#define WX_WALK 3.6f   // seconds from the path to the hearth
#define WX_BROLLY .7f  // seconds to open an umbrella
#define WX_DOOR .82f   // shelter value at the doorstep
static int wxHeavy(int kind) { return kind == WX_STORM || kind == WX_SNOW; }
// Hysteresis: a resident who is inside waits until the weather is nearly gone.
static int wxWantsIn(const Climate *w, int i, int light) {
    if (!w->awake[i] || light == 3)
        return 1;
    if (!wxHeavy(w->kind))
        return 0;
    return w->level > (w->shelter[i] > .5f ? .12f : .35f);
}
static float wxToward(float v, float goal, float step) {
    return v < goal ? fminf(goal, v + step) : fmaxf(goal, v - step);
}
static void wxSettle(Climate *w, int light, int a, int b);
// dt in seconds. A long gap (focus, lock, hidden) or reduced motion jumps to
// the present instead of replaying what happened while nobody was watching.
static void climateStep(Climate *w, float dt, int light, int a, int b) {
    if (w->target < 0 || w->target >= WX_KINDS)
        w->target = WX_CLEAR;
    if (!w->ready || w->calm || dt > 1.5f || dt < 0) {
        wxSettle(w, light, a, b);
        return;
    }
    if (w->kind != w->target) {
        w->level -= dt / WX_FALL;
        if (w->level <= 0 || w->kind == WX_CLEAR) {
            w->level = 0;
            w->kind = w->target;
        }
    } else if (w->kind != WX_CLEAR)
        w->level = fminf(1, w->level + dt / WX_RISE);
    else
        w->level = 0;
    for (int i = 0; i < 4; i++) {
        int in = wxWantsIn(w, i, light);
        // A guest who is fully outdoors may pick a friend's hearth for a blizzard.
        if (w->shelter[i] <= 0)
            w->host[i] = (w->kind == WX_SNOW && i == b && a >= 0 && a != b) ? a : i;
        w->shelter[i] = wxToward(w->shelter[i], in ? 1 : 0, dt / WX_WALK);
        int open = !in ? w->kind == WX_RAIN && w->level > .2f
                       : w->shelter[i] < WX_DOOR && (w->kind == WX_RAIN || w->kind == WX_STORM) && w->level > .2f;
        w->brolly[i] = wxToward(w->brolly[i], open, dt / WX_BROLLY);
    }
}
static void wxSettle(Climate *w, int light, int a, int b) {
    w->kind = w->target;
    w->level = w->kind == WX_CLEAR ? 0 : 1;
    for (int i = 0; i < 4; i++) {
        w->host[i] = (w->kind == WX_SNOW && i == b && a >= 0 && a != b) ? a : i;
        int in = wxWantsIn(w, i, light);
        w->shelter[i] = in;
        w->brolly[i] = !in && w->kind == WX_RAIN;
    }
    w->ready = 1;
}
// 15-second desktop preview. Weather sets in at 1 s and clears from 8.5 s, so
// the whole cycle of going in and coming out fits. A clear night ends at dawn.
#define WX_PREVIEW_MS 15000
static int wxScript(int kind, float t, int *light) {
    if (kind == WX_CLEAR) {
        *light = t < 8 ? 3 : 2;
        return WX_CLEAR;
    }
    *light = 1;
    return t >= 1 && t < 8.5f ? kind : WX_CLEAR;
}
// How strongly seasonal particles (snow, petals, fireflies, leaves) still show.
static float wxAir(const Climate *w) {
    if (!w || w->kind == WX_CLEAR)
        return 1;
    return w->kind == WX_FOG ? 1 - .55f * w->level : 1 - w->level;
}

// Drawing. Everything respects the alpha of the scene, so rain and fog stay
// inside the landscape instead of streaking across the transparent desktop.
static void wxDab(Art *c, int i, int j, unsigned col, float a) {
    if (i < 0 || j < 0 || i >= c->size || j >= artRows(c))
        return;
    uint32_t *d = c->px + j * c->size + i;
    float m = (*d >> 24) / 255.f;
    if (m > 0)
        dotOver(d, col, fminf(1, a) * m);
}
static void veil(Art *c, float x, float y, float w, float h, unsigned col, float alpha) {
    if (alpha <= .004f)
        return;
    // Only visit pixels inside the ellipse whose contribution is still visible.
    float reach = 1 - sqrtf(.004f / alpha), k = c->scale;
    int t = (int)fmaxf(0, (y - h) * k), b = (int)fminf(artRows(c), (y + h) * k + 1);
    for (int j = t; j < b; j++) {
        float v = ((j + .5f) / k - y) / h, room = reach - v * v;
        if (room <= 0)
            continue;
        float span = w * sqrtf(room);
        int l = (int)fmaxf(0, (x - span) * k), r = (int)fminf(c->size, (x + span) * k + 1);
        uint32_t *row = c->px + j * c->size;
        for (int i = l; i < r; i++) {
            if (!(row[i] >> 24))
                continue;
            float u = ((i + .5f) / k - x) / w, q = 1 - u * u - v * v;
            if (q > 0)
                dotOver(row + i, col, alpha * q * q * (row[i] >> 24) / 255.f);
        }
    }
}
static void wxLine(Art *c, float x, float y, float dx, float dy, unsigned col, float alpha) {
    float k = c->scale;
    int n = (int)(fmaxf(fabsf(dx), fabsf(dy)) * k) + 1, thick = k > 1.4f;
    for (int s = 0; s <= n; s++) {
        float u = s / (float)n;
        int i = (int)((x + dx * u) * k), j = (int)((y + dy * u) * k);
        float a = alpha * (.35f + .65f * u);
        wxDab(c, i, j, col, a);
        if (thick)
            wxDab(c, i + 1, j, col, a * .6f);
    }
}
static void clouds(Art *c, float t, float amount, unsigned col, float alpha) {
    for (int i = 0; i < 9; i++) {
        unsigned v = hash7(400 + i);
        float x = fmodf(90 + (v % 560) + t * (2.2f + (v >> 9) % 3), 600) + 60, y = 26 + (v >> 12) % 40;
        float w = 46 + (v >> 4) % 40;
        for (int j = -1; j <= 1; j++)
            veil(c, x + j * w * .55f, y + (j ? 5 : 0), w * (j ? .62f : .8f), 14 + 5 * (j == 0), col,
                 alpha * amount);
    }
}
// Overcast skies and fog sit behind the residents. Fog fades the distance first.
static void skyVeil(Art *c, const Climate *w, int light, float t) {
    if (!w || w->kind == WX_CLEAR || w->level <= 0)
        return;
    float a = ease(w->level);
    int night = light == 3;
    if (w->kind == WX_FOG) {
        unsigned col = night ? 0x56637d : light == 2 ? 0xe9d8d6 : 0xe4edf3;
        veil(c, 360, 118, 420, 46, col, .62f * a);
        for (int i = 0; i < 7; i++) {
            float x = 110 + i * 85 + 14 * sinf(t * .09f + i * 1.7f), y = 132 + 9 * sinf(i * 2.3f);
            veil(c, x, y, 96, 8, col, .45f * a);
        }
        veil(c, 360, 64, 380, 40, col, .38f * a);
        return;
    }
    unsigned col = w->kind == WX_STORM ? (night ? 0x1d2536 : 0x46546b)
                   : w->kind == WX_SNOW ? (night ? 0x47546d : 0xb3bfce)
                                        : (night ? 0x2d3a52 : 0x9eacbe);
    float depth = w->kind == WX_STORM ? .66f : w->kind == WX_SNOW ? .52f : .36f;
    veil(c, 360, 40, 400, 70, col, depth * .8f * a);
    veil(c, 229, 53, 62, 42, mixRGB(col, 0xffffff, .12f), fminf(.92f, depth * 1.6f) * a);
    clouds(c, t, a, mixRGB(col, 0xffffff, w->kind == WX_STORM ? .08f : .22f), depth);
    if (w->kind == WX_STORM && !w->calm) {
        // A distant cloud warms up slowly now and then. No flash, no sound.
        float cycle = fmodf(t, 13), u = cycle / 2.2f;
        if (u < 1) {
            unsigned v = hash7(900 + (unsigned)(t / 13));
            float glowing = sinf(3.14159f * u);
            veil(c, 190 + v % 340, 42 + (v >> 8) % 18, 80, 26, 0xe7ecff, .2f * glowing * glowing * a);
        }
    }
}
static void ringRipples(Art *c, float t, float amount) {
    for (int i = 0; i < 16; i++) {
        float clock = t * .95f + (hash7(i + 70) % 100) * .01f, life = clock - floorf(clock);
        unsigned v = hash7(i * 131 + (unsigned)clock * 7 + 5);
        float x = 120 + v % 480, y = 206 + (v >> 10) % 36, r = 1.5f + 6 * life;
        float a = .6f * (1 - life) * amount;
        for (int s = 0; s < 20; s++) {
            float p = s * .31416f;
            wxDab(c, (int)((x + r * cosf(p)) * c->scale), (int)((y + .34f * r * sinf(p)) * c->scale), 0xe8f5ff, a);
        }
    }
}
// Rain, a storm or a blizzard, in front of the village.
static void precipitation(Art *c, const Climate *w, int light, float t) {
    if (!w || w->level <= 0 || w->kind == WX_CLEAR || w->kind == WX_FOG)
        return;
    float a = ease(w->level);
    int night = light == 3;
    if (w->kind == WX_SNOW) {
        int n = (int)(175 * a);
        for (int i = 0; i < n; i++) {
            unsigned v = hash7(1200 + i);
            float speed = 46 + (v % 40), y = fmodf((v >> 8) % 240 + t * speed, 240) + 8;
            float x = fmodf((v >> 3) % 700 + t * (58 + (v % 23)) + .75f * y, 700) + 10;
            float r = .9f + ((v >> 20) % 10) * .14f;
            // A short wind streak behind each flake keeps it readable over white snow.
            wxLine(c, x - 7 * r, y - 3.4f * r, 6 * r, 2.9f * r, night ? 0x8ea3c4 : 0x9fb6cf, .45f);
            veil(c, x, y, r * 1.45f, r * 1.45f, night ? 0xd6e4f7 : 0xffffff, 1);
        }
        return;
    }
    int storm = w->kind == WX_STORM, n = (int)((storm ? 180 : 125) * a);
    float len = storm ? 14 : 10, slant = storm ? .34f : .2f, speed = storm ? 330 : 230;
    unsigned col = night ? 0x9fb4d2 : storm ? 0xd6e2f1 : 0xe3f0fb;
    for (int i = 0; i < n; i++) {
        unsigned v = hash7(700 + i);
        float end = 200 + (v >> 6) % 44, span = end - 6;
        float p = fmodf(t * speed / span + (v % 1000) * .001f, 1), y = 6 + p * span;
        float x = 40 + (v >> 11) % 640 + slant * y - slant * 120;
        wxLine(c, x, y, slant * len, len, col, (storm ? .72f : .6f) * (.6f + .4f * ((v >> 3) % 10) * .1f));
    }
    ringRipples(c, t, a * (storm ? 1 : .8f));
}
static const unsigned brollyColor[] = {0xe5505f, 0x3d9bd6, 0xf1b23b, 0x8a6fd6};
// An umbrella held in the snowman's arm. "top" is the crown of the head.
static void umbrella(Art *c, float x, float top, float open, int side, unsigned color) {
    if (open <= .02f)
        return;
    float w = 23 * ease(open), h = 10 * (.35f + .65f * open);
    float cx = x + side * 3, cy = top - 6;
    unsigned edge = mixRGB(color, 0x1b2236, .38f), lit = mixRGB(color, 0xffffff, .28f);
    stroke(c, x + side * 11, top + 27, cx, cy - h + 1, .95f, 0x5a3b2d);
    stroke(c, x + side * 11, top + 27, x + side * 11 - side * 2.4f, top + 29.5f, .95f, 0x5a3b2d);
    for (int j = 0; j <= 14; j++) {
        float v = j / 14.f, yy = cy - h + v * h, half = w * sqrtf(fmaxf(0, 1 - (1 - v) * (1 - v)));
        stroke(c, cx - half, yy, cx + half, yy, 1.05f, mixRGB(lit, color, v));
    }
    for (int k = -2; k <= 2; k++) {
        float rx = cx + k * w * .42f;
        stroke(c, cx, cy - h, rx, cy - .7f * (k == -2 || k == 2), .55f, edge);
    }
    for (int k = 0; k < 4; k++) {
        float rx = cx - w + w * .5f * (k + .5f);
        oval(c, rx, cy, w * .26f, 2.1f, color, edge, 1);
    }
    oval(c, cx, cy - h - 1.4f, 1.3f, 1.6f, 0xfff4d6, edge, 1);
}
// Warm windows for residents by the hearth, dim panes for residents asleep.
static void homeGlow(Art *c, const Climate *w, const int present[4], int light, int lights, float t) {
    if (!w)
        return;
    const unsigned wood[] = {0xb84732, 0x177576, 0xa86b30, 0x64529b};
    for (int h = 0; h < 4; h++) {
        int inside[4], n = 0, awake = 0;
        for (int i = 0; i < 4; i++)
            if (present[i] && w->host[i] == h && w->shelter[i] >= .98f) {
                inside[n++] = i;
                awake |= w->awake[i];
            }
        // Fog veils the houses; windows that were already lit shine through it.
        int lamp = !n && lights && (light != 1 || h % 2 == 0) && w->kind == WX_FOG && w->level > 0;
        if (!n && !lamp)
            continue;
        if (lamp)
            awake = 1;
        float x = homeX[h], y = homeY[h], k = homeScale[h];
        unsigned edge = mixRGB(wood[h], 0x131931, .51f);
        float flicker = .82f + .12f * sinf(t * 7.3f + h) + .06f * sinf(t * 12.1f + 2 * h);
        for (int d = -1; d <= 1; d += 2) {
            float wx = x + 20 * k * d, wy = y - 17 * k;
            if (awake) {
                stroke(c, wx, wy - 2 * k, wx, wy + 2 * k, 6 * k, mixRGB(0xffb84a, 0xffe08a, flicker - .7f));
                glow(c, wx, wy, 15 * k * flicker, 0xffa13d);
                int who = d < 0 ? 0 : 1;
                if (who < n) {
                    float sx = wx + (who ? -1.5f : 1.5f) * k, sway = .5f * k * sinf(t * 1.3f + inside[who]);
                    oval(c, sx + sway, wy + 4.6f * k, 4.2f * k, 3.6f * k, 0x6b3a22, 0x4a2618, .8f);
                    oval(c, sx + sway, wy - 1.4f * k, 2.9f * k, 2.7f * k, 0x6b3a22, 0x4a2618, .8f);
                } else
                    oval(c, wx, wy + 5 * k, 4 * k, 2 * k, 0xffe9a6, 0xff7a2a, flicker);
            } else
                stroke(c, wx, wy - 2 * k, wx, wy + 2 * k, 6 * k, light == 3 ? 0x2c3d5d : 0x7aa2bd);
            stroke(c, wx, wy - 7 * k, wx, wy + 7 * k, .86f * k, edge);
            stroke(c, wx - 6 * k, wy, wx + 6 * k, wy, .86f * k, edge);
        }
    }
}
