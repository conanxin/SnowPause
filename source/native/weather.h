// SnowPause. Premultiplied BGRA desktop layer. Works in local physical pixels for each selected display.
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define MAX_EDGES 96
#define MAX_FLAKES 680
typedef struct {
    float x, y, z, angle, vx, spin;
} Particle;
typedef struct {
    int l, t, r, b;
    unsigned seed;
} Edge;
// Heights are stored in window-local coordinates, never screen coordinates.
#define DRIFT_SAMPLES 512
#define MAX_PUFFS 192
typedef struct {
    unsigned key, seen, measured;
    int x0, y0, lastWidth, samples;
    float excess[DRIFT_SAMPLES];
} Drift;
typedef struct {
    float x, y, dx, dy, life;
    int chunk;
    unsigned origin;
    float load; // snow carried to the next shelf, logical pixels
} Puff;
typedef struct {
    int width, height, count;
    float elapsed, mx, my, mouseSpeed, mouseDX;
    int mouseValid;
    unsigned tick, puffNext, chunkNext;
    Drift drifts[MAX_EDGES + 1];
    Puff puffs[MAX_PUFFS];
    uint32_t *pixels;
    int phase, style, mode, compact, contrast, side, light;
    float scale, level, front;
    Edge edges[MAX_EDGES];
    Particle flakes[MAX_FLAKES];
} Weather;
static float random01(void) { return (float)rand() / ((float)RAND_MAX + 1.0f); }
static void resetFlake(Weather *s, Particle *p, int start) {
    p->x = random01() * s->width;
    p->y = start ? random01() * s->height : -4;
    p->angle = random01() * 6.28f;
    p->z = random01();
    p->vx = 0;
    p->spin = (random01() - .5f) * 1.6f;
}
static void resetDrifts(Weather *s) {
    s->elapsed = 0;
    s->front = 0;
    s->mouseValid = 0;
    s->tick = 0;
    memset(s->drifts, 0, sizeof(s->drifts));
    memset(s->puffs, 0, sizeof(s->puffs));
}
static void seedSnow(Weather *s) {
    memset(s->puffs, 0, sizeof(s->puffs));
    s->mouseValid = 0;
    for (int i = 0; i < MAX_FLAKES; i++)
        resetFlake(s, s->flakes + i, 1);
}
static int hiddenAt(Weather *s, int x, int y, int count) {
    for (int i = 0; i < count; i++) {
        Edge r = s->edges[i];
        if (x >= r.l && x < r.r && y >= r.t && y < r.b)
            return 1;
    }
    return 0;
}
// Blue penumbra on light backgrounds, white core on dark backgrounds.
// Source-over in premultiplied BGRA. No screen sampling is needed.
static uint32_t flakeColor(float distance, float radius, float z, float scale, int contrast, float fade) {
    static const float edgeWidth[] = {.80f, 1.08f, 1.45f};
    static const float edgeStrength[] = {.25f, .55f, .80f};
    float d = radius - distance;
    float core = fminf(1.f, fmaxf(0.f, d + .48f)) * (.58f + .42f * z);
    float rim = fminf(1.f, fmaxf(0.f, d + .5f + edgeWidth[contrast] * scale));
    rim *= edgeStrength[contrast] * (.72f + .28f * z) * (1.f - core);
    if (core + rim <= 0)
        return 0;
    float a = core + rim;
    unsigned A = (unsigned)(255.f * a * fade + .5f);
    unsigned R = (unsigned)((242.f * core + 57.f * rim) * fade + .5f);
    unsigned G = (unsigned)((250.f * core + 111.f * rim) * fade + .5f);
    unsigned B = (unsigned)((255.f * core + 167.f * rim) * fade + .5f);
    return (A << 24) | (R << 16) | (G << 8) | B;
}
static float sat(float x) { return fminf(1, fmaxf(0, x)); }
static void pointerAt(Weather *s, float x, float y, float dt) {
    float d = s->mouseValid ? hypotf(x - s->mx, y - s->my) : 0;
    s->mouseSpeed = d / fmaxf(.01f, dt) / s->scale;
    s->mouseDX = s->mouseValid ? x - s->mx : 0;
    s->mx = x;
    s->my = y;
    s->mouseValid = 1;
}
static Drift *driftFor(Weather *s, unsigned key) {
    Drift *slot = s->drifts;
    for (int i = 0; i <= MAX_EDGES; i++) {
        Drift *b = &s->drifts[i];
        if (b->key == key && b->seen) {
            slot = b;
            break;
        }
        if (b->seen < slot->seen)
            slot = b;
    }
    if (slot->key != key || !slot->seen) {
        memset(slot, 0, sizeof(*slot));
        slot->key = key;
    }
    slot->seen = s->tick;
    return slot;
}
static void spray(Weather *s, float x, float y, int n, float strength, unsigned origin) {
    for (int j = 0; j < n; j++) {
        Puff *p = &s->puffs[s->puffNext++ % (MAX_PUFFS / 2)];
        *p = (Puff){x,
                    y,
                    (random01() - .5f) * strength * s->scale,
                    -(14 + random01() * strength * .6f) * s->scale,
                    .26f + .35f * random01(),
                    0,
                    origin,
                    0};
    }
}
typedef struct {
    Edge edge;
    Drift *bank;
    int samples;
    float depth;
} Shelf;
static Shelf shelf(Weather *s, Edge e, float depth) {
    int n = (int)fminf(DRIFT_SAMPLES, fmaxf(3, (e.r - e.l) / (3.6f * s->scale)));
    Drift *d = driftFor(s, e.seed);
    // Stretch the profile with the ledge. Truncating the old array made a
    // cleared patch disappear and then reappear when a window was resized.
    if (d->samples && d->samples != n) {
        float old[DRIFT_SAMPLES];
        memcpy(old, d->excess, d->samples * sizeof(float));
        for (int i = 0; i < n; i++) {
            float u = (float)i * (d->samples - 1) / (n - 1);
            int k = (int)u;
            d->excess[i] = old[k] + (k + 1 < d->samples ? (u - k) * (old[k + 1] - old[k]) : 0);
        }
    }
    d->samples = n;
    return (Shelf){e, d, n, depth};
}
static float sampleIndex(Shelf *b, float x) {
    return sat((x - b->edge.l) / (float)(b->edge.r - b->edge.l)) * (b->samples - 1);
}
static float snowHeight(Weather *s, Shelf *b, float x) {
    Edge r = b->edge;
    float q = sampleIndex(b, x);
    int i = (int)q;
    float t = q - i;
    float bump = b->bank->excess[i];
    if (i + 1 < b->samples)
        bump += t * (b->bank->excess[i + 1] - bump);
    float u = (x - r.l) / s->scale, k = (float)(r.seed % 159);
    float round = sat(fminf(u, (r.r - x) / s->scale) / 11.f);
    float noise =
        .82f + .117f * sinf(u * .042f + k) + .061f * sinf(u * .097f + k) + .028f * cosf(u * .391f + k);
    float soften = s->phase == 3 ? sat(1.5f * s->level) : 1.f;
    float base = b->depth * (.58f * s->level + .42f * s->level * s->level) * noise;
    return fminf(b->depth * 1.32f, fmaxf(0, base + bump * soften)) * s->scale * sqrtf(round);
}
static void addSnow(Shelf *b, float x, float amount) {
    int k = (int)(sampleIndex(b, x) + .5f);
    for (int i = k - 3; i <= k + 3; i++)
        if (i >= 0 && i < b->samples) {
            float *v = b->bank->excess + i;
            *v = fminf(b->depth * .34f, *v + amount * (1 - .24f * abs(k - i)));
        }
}
// Shear follows *changes* in the ledge location. Resizes, long absences and
// replacement windows re-anchor their profiles without simulating a throw.
static void shed(Weather *s, Shelf *b, int prior) {
    Drift *p = b->bank;
    Edge e = b->edge;
    int dx = e.l - p->x0, dy = e.t - p->y0, w = e.r - e.l;
    int continuous = p->measured && s->tick - p->measured <= 2 && abs(p->lastWidth - w) <= 3;
    p->measured = s->tick;
    p->x0 = e.l;
    p->y0 = e.t;
    p->lastWidth = w;
    if (!continuous || s->phase != 1 || e.seed == 0xffffffffu || e.t <= 0)
        return;
    float step = hypotf(dx, dy * 1.2f) / s->scale;
    if (step < 28 || step > 680)
        return;
    float force = sat((step - 28) / 110.f);
    for (int i = 2; i < b->samples - 2; i++) {
        float f = (float)i / (b->samples - 1), x = e.l + w * f;
        float h = snowHeight(s, b, x);
        if (h < 1.4f || hiddenAt(s, x, e.t - 1, prior))
            continue;
        float bend = .5f + .5f * sinf(i * .27f + (float)(e.seed % 123));
        float removed = h * force * (.14f + .38f * bend + .13f * (dx > 0 ? 1 - f : f));
        p->excess[i] -= removed / s->scale;
        if (removed > 1.1f * s->scale && i % 5 == 0) {
            Puff *bit = &s->puffs[MAX_PUFFS / 2 + s->chunkNext++ % (MAX_PUFFS / 2)];
            *bit = (Puff){x - dx,
                          e.t - dy - h,
                          dx * .083f + (random01() - .5f) * 28 * s->scale,
                          (random01() * 32 - 11) * s->scale,
                          2.75f,
                          1,
                          e.seed,
                          removed / s->scale};
        }
    }
}
// A gust moves loose grains downwind. Steep banks spill locally instead of
// flattening the whole ridge. Use the pre-transfer value of each sample.
static float smoothBand(float a, float b, float value) {
    float t = sat((value - a) / (b - a));
    return t * t * (3 - 2 * t);
}
// Style 4 uses the timer's progress, so a short trial and a long session both
// show the whole front. Fixed styles retain their original rates and speeds.
static float snowfall(float f) {
    return .17f + .49f * smoothBand(0, .43f, f) + .34f * smoothBand(.38f, .69f, f) -
           .73f * smoothBand(.79f, 1, f);
}
static float gale(float f) { return smoothBand(.34f, .65f, f) * (1 - smoothBand(.76f, .96f, f)); }
static void windDrift(Weather *s, Shelf *b, float dt) {
    if (s->phase != 1 || (s->style != 3 && s->style != 4) || s->level < .12f)
        return;
    float *a = b->bank->excess;
    float gust = sat(.55f + .45f * sinf(s->elapsed * 1.31f));
    float fraction = fminf(.18f, dt * (.35f + gust * .72f));
    if (s->style == 4)
        fraction *= gale(s->front);
    for (int i = b->samples - 2; i >= 1; i--) {
        float amount = fminf(fmaxf(0, a[i]) * fraction, fmaxf(0, b->depth * .34f - a[i + 1]));
        a[i] -= amount;
        a[i + 1] += amount;
    }
}
// Sweep the entire downward segment, including high-speed steps. The first
// exposed ridge below the source takes the load once. A puff can never spawn
// another chunk on impact and spray has a separate ring buffer.
static int landChunk(Weather *s, Puff *p, float lastX, float lastY, Shelf *ledges, int count) {
    if (!p->chunk || s->phase != 1 || p->y <= lastY)
        return 0;
    float nearest = 2, impactX = 0, impactY = 0;
    Shelf *hit = NULL;
    for (int j = 0; j < count; j++) {
        Shelf *b = ledges + j;
        Edge e = b->edge;
        if (e.seed == p->origin || e.t <= lastY || e.t > p->y + b->depth * 1.32f * s->scale ||
            e.t > s->height)
            continue;
        float u = sat((e.t - lastY) / (p->y - lastY)), x = lastX + (p->x - lastX) * u;
        for (int n = 0; n < 2; n++) {
            float y = e.t - snowHeight(s, b, x);
            u = sat((y - lastY) / (p->y - lastY));
            x = lastX + (p->x - lastX) * u;
        }
        if (x < e.l || x >= e.r || x < 0 || x >= s->width)
            continue;
        float y = e.t - snowHeight(s, b, x);
        if (y > p->y || y < lastY - 1.5f * s->scale || u >= nearest || hiddenAt(s, (int)x, e.t - 1, j) ||
            hiddenAt(s, (int)x, (int)y - 1, j))
            continue;
        nearest = u;
        impactX = x;
        impactY = y;
        hit = b;
    }
    if (!hit)
        return 0;
    float load = fminf(4.8f, fmaxf(.7f, p->load * .84f));
    addSnow(hit, impactX, load);
    p->life = 0;
    spray(s, impactX, impactY, 4, 48 + load * 6, hit->edge.seed);
    return 1;
}
// Flux is computed from the old profile, so a slide has no scan direction bias.
// Shallow snow settles gradually. A steep ridge slides much faster. Limit
// incoming and outgoing flux per side before applying the equal/opposite pair.
static void slump(Weather *s, Shelf *b, float dt) {
    if (dt <= 0 || s->phase != 1)
        return;
    Edge e = b->edge;
    float *a = b->bank->excess, change[DRIFT_SAMPLES] = {0};
    float spacing = (float)(e.r - e.l) / (b->samples - 1) / s->scale;
    float threshold = .52f * spacing;
    float slow = .5f * (1 - expf(-dt * .83f)), fast = .5f * (1 - expf(-dt * 13.f));
    for (int i = 1; i < b->samples; i++) {
        int hi = a[i] > a[i - 1] ? i : i - 1, lo = 2 * i - 1 - hi;
        float diff = a[hi] - a[lo];
        float amount = diff * slow + fmaxf(0, diff - threshold) * (fast - slow);
        amount = fminf(amount, fmaxf(0, b->depth * .34f - a[lo]) * .5f);
        change[hi] -= amount;
        change[lo] += amount;
    }
    for (int i = 0; i < b->samples; i++)
        a[i] += change[i];
}
// Overloaded shoulders spill from the ledge, not the desktop floor. Group
// neighbouring cells into a single clump that can land on a lower window.
static void overhang(Weather *s, Shelf *b, int prior) {
    Edge e = b->edge;
    if (e.seed == 0xffffffffu || s->phase != 1 || e.t < 1 || b->samples < 9 || s->level < .2f)
        return;
    for (int side = -1; side <= 1; side += 2) {
        float x = side < 0 ? e.l : e.r - 1;
        if (x < 0 || x >= s->width || hiddenAt(s, (int)x, e.t - 1, prior))
            continue;
        float *a = b->bank->excess, loose = 0;
        int edge = side < 0 ? 0 : b->samples - 1;
        for (int j = 0; j < 4; j++)
            loose += fmaxf(0, a[edge - j * side] - .085f * b->depth);
        if (loose < b->depth * .48f)
            continue;
        float weight = 0;
        for (int j = 0; j < 4; j++) {
            int k = edge - j * side;
            float take = fmaxf(0, a[k] - .085f * b->depth) * .68f;
            a[k] -= take;
            weight += take;
        }
        Puff *bit = &s->puffs[MAX_PUFFS / 2 + s->chunkNext++ % (MAX_PUFFS / 2)];
        *bit = (Puff){
            x,      e.t - 2 * s->scale, side * (18 + 12 * random01()) * s->scale, 4 * s->scale, 2.75f, 1,
            e.seed, weight * .28f};
    }
}
static void settle(Weather *s, Shelf *b, float dt, int prior) {
    shed(s, b, prior);
    windDrift(s, b, dt);
    float *a = b->bank->excess;
    Edge e = b->edge;
    slump(s, b, dt);
    overhang(s, b, prior);
    if (s->phase != 1 || !s->mouseValid || s->mouseSpeed < 65 || s->mx < e.l || s->mx >= e.r)
        return;
    if (hiddenAt(s, (int)s->mx, (int)s->my, prior))
        return;
    float h = snowHeight(s, b, s->mx);
    if (h < 1 || s->my < e.t - h - 8 * s->scale || s->my > e.t + 3 * s->scale)
        return;
    float radius = 27 * s->scale;
    for (int i = 0; i < b->samples; i++) {
        float x = e.l + (e.r - e.l) * (float)i / (b->samples - 1);
        float f = sat(1 - fabsf(x - s->mx) / radius);
        a[i] -= snowHeight(s, b, x) * f * .93f / s->scale;
    }
    float ridge = s->mx + copysignf(radius * 1.15f, s->mouseDX);
    if (ridge > e.l && ridge < e.r)
        addSnow(b, ridge, .19f * h / s->scale);
    spray(s, s->mx, e.t - h, 13, 105, e.seed);
}
static void paintBank(Weather *s, Shelf *b, int prior) {
    Edge r = b->edge;
    if (r.t < 1 || r.t > s->height)
        return;
    int left = r.l < 0 ? 0 : r.l, right = r.r > s->width ? s->width : r.r;
    for (int x = left; x < right; x++) {
        if (hiddenAt(s, x, r.t - 1, prior))
            continue;
        float h = snowHeight(s, b, x);
        int n = (int)(h + .5f);
        for (int j = 0; j < n && j < r.t; j++) {
            int y = r.t - j - 1;
            if (j && hiddenAt(s, x, y, prior))
                break;
            float f = (float)j / n;
            uint32_t color = f < .13f   ? 0xe680a6cbu
                             : f < .26f ? 0xf5b3cfeau
                             : f < .55f ? 0xfcd8e9f8u
                                        : 0xfff3faffu;
            if (j == n - 1)
                color = s->contrast == 2 ? 0xe977a5d0u : s->contrast ? 0xd47b9ec1u : 0xb47795adu;
            else if (j == n - 2 || ((x * 17 + j * 31) % 93 == 1 && f > .4f))
                color = 0xffffffffu;
            if (j != n - 1 && s->light == 2 && f > .48f)
                color = j == n - 2 ? 0xfffff8e7u : 0xffffe9d9u;
            if (j != n - 1 && s->light == 1 && f > .35f)
                color = j == n - 2 ? 0xffffffffu : 0xffecf8ffu;
            s->pixels[(size_t)y * s->width + x] = color;
        }
    }
}
static void paintFlake(Weather *s, float cx, float cy, float z, float angle, float fade, int puff, int mask) {
    float scale = s->scale;
    int crystal = !puff && (s->style < 2 || s->style == 4) && z > (s->style == 4 ? .74f : .82f);
    float radius =
        (puff == 2 ? 2.45f
         : puff
             ? .86f
             : (.71f +
                z * (s->style == 4 ? 1.65f + 1.35f * snowfall(s->front) : (s->style == 1 ? 2.25f : 1.77f)) +
                .13f * s->contrast)) *
        scale;
    float arm = crystal ? (4.95f + 8.f * (z - .82f) +
                           (s->style == 4 ? 2.6f * snowfall(s->front) : (s->style == 1 ? 1.1f : 0))) *
                              scale
                        : radius;
    int reach = (int)ceilf(arm + 1.6f * scale + 1);
    float ca = cosf(angle), sa = sinf(angle);
    int ox = (int)cx, oy = (int)cy;
    for (int dy = -reach; dy <= reach; dy++)
        for (int dx = -reach; dx <= reach; dx++) {
            int y = oy + dy, x = ox + dx + (s->style == 3 && !puff ? dy : 0);
            if (y < 0 || y >= s->height || x < 0 || x >= s->width)
                continue;
            float u = ox + dx - cx, v = y - cy, dist = sqrtf(u * u + v * v);
            if (dist > arm + 1.5f * scale + .5f)
                continue;
            if (crystal) {
                // Fold into a 60 degree sector. A central rib and a pair of short forks.
                float a = fabsf(ca * u + sa * v), b = fabsf(ca * v - sa * u);
                if (b > .57735f * a) {
                    float tmp = a * .5f + .8660254f * b;
                    b = fabsf(.8660254f * a - .5f * b);
                    a = tmp;
                }
                float rib = fmaxf(b, a - arm);
                float fork =
                    fmaxf(fabsf((a - .50f * arm) - b) * .7071f, fmaxf(b - .27f * arm, .47f * arm - a));
                float d = fminf(rib - .59f * scale, fork - .4f * scale);
                dist = radius + fminf(d, dist - 1.08f * scale);
            }
            if (s->mode == 0 && hiddenAt(s, x, y, mask))
                continue;
            uint32_t color = flakeColor(dist, radius, z, crystal ? scale * .59f : scale, s->contrast, fade);
            uint32_t *dst = s->pixels + (size_t)y * s->width + x;
            if ((color >> 24) > (*dst >> 24))
                *dst = color;
        }
}
static void drawSnow(Weather *s, float dt) {
    static const int rate[] = {135, 228, 165, 293, 325}, speed[] = {35, 44, 157, 95, 39};
    memset(s->pixels, 0, (size_t)s->width * s->height * 4);
    if (!s->phase || s->phase == 4 || s->mode == 3)
        return;
    if (s->phase == 2)
        dt = 0;
    s->tick++;
    if (!s->tick)
        s->tick = 1;
    if (s->phase == 1)
        s->elapsed += dt;
    if (s->style == 4 && s->phase == 1 && !s->side)
        s->front += (s->level - s->front) * (1 - expf(-dt * 4.f));
    Shelf ledges[MAX_EDGES + 1];
    int nledges = 0;
    if (!s->side) {
        if (s->mode != 1)
            for (int i = 0; i < s->count; i++)
                ledges[nledges++] = shelf(s, s->edges[i], 19);
        Edge floor = {0, s->height, s->width, s->height, 0xffffffffu};
        ledges[nledges++] = shelf(s, floor, s->compact ? 5 : (s->mode == 0 ? 13 : 17));
        if (dt > 0)
            for (int i = 0; i < nledges; i++)
                settle(s, ledges + i, dt, i);
    }
    if (s->phase == 1 || s->phase == 2) {
        int n = (int)(s->width * (double)s->height / 1000000.0 * rate[s->style] / s->scale);
        n = n > MAX_FLAKES ? MAX_FLAKES : n < 44 ? 44 : n;
        if (s->compact)
            n = 36;
        if (s->side)
            n = (int)fminf(MAX_FLAKES, fmaxf(19, s->height / (41 * s->scale)) * (s->style ? 1.35f : 1));
        float ramp = sat(fmaxf(s->level * 3.5f, s->elapsed / 80.f));
        float strength = s->style == 4 ? snowfall(s->front) : 0;
        float gust = s->style == 4 ? gale(s->front) : 0;
        float visible = n * (s->style == 4 ? strength : (.46f + .54f * ramp * (2 - ramp)));
        n = (int)fminf(MAX_FLAKES, ceilf(visible));
        float time = s->elapsed, wind = 9 * sinf(.49f * time) + 6 * sinf(1.11f * time + .4f);
        if (s->style == 3)
            wind = 83 + 31 * sinf(.75f * time) + 11 * sinf(time * 1.54f);
        if (s->style == 4)
            wind += gust * (112.f + 37 * sinf(time * 1.71f));
        for (int i = 0; i < n; i++) {
            Particle *p = s->flakes + i;
            float old = p->y;
            if (s->phase == 1) {
                float z = p->z;
                p->angle += p->spin * dt;
                float sway = sinf(p->angle + p->y * .017f / s->scale + time * .9f) * 13 +
                             4 * sinf(time * 2 + p->angle);
                // Nearby flakes share a travelling gust, with eddies varying by height.
                float local = gust * (24 * sinf(time * 1.4f - p->y * .011f / s->scale) +
                                      19 * cosf(time * .85f - p->x * .004f / s->scale));
                float desired = (wind + sway + local) * (.62f + .68f * z);
                p->vx += (desired - p->vx) * fminf(1, dt * (2.8f + z));
                if (s->mouseValid && s->mouseSpeed > 28) {
                    float x = (p->x - s->mx) / s->scale, y = (p->y - s->my) / s->scale;
                    float reach = sat(1 - sqrtf(x * x + y * y) / 72.f);
                    p->vx += copysignf(reach * fminf(240, s->mouseSpeed) * dt * 3.8f, x);
                    p->vx = fminf(230, fmaxf(-230, p->vx));
                }
                p->x += dt * p->vx * s->scale;
                p->y += dt * (speed[s->style] + 15 * strength + 40 * gust) * (.38f + z * 1.22f) * s->scale *
                        (1 + .1f * cosf(p->angle + time));
                if (p->x > s->width + 7)
                    p->x = -6;
                if (p->x < -7)
                    p->x = s->width + 6.f;
                int target = -1;
                float best = s->height + 1;
                for (int j = 0; j < nledges; j++) {
                    Shelf *b = &ledges[j];
                    Edge r = b->edge;
                    if (p->x < r.l || p->x >= r.r || r.t <= 0 || old > r.t || r.t > p->y + 27 * s->scale)
                        continue;
                    float top = r.t - snowHeight(s, b, p->x);
                    if (p->y >= top && top < best && !hiddenAt(s, (int)p->x, (int)top - 1, j)) {
                        best = top;
                        target = j;
                    }
                }
                if (target >= 0) {
                    addSnow(ledges + target, p->x, (.22f + .63f * z) * (.35f + .65f * ramp));
                    if (z > .85f && random01() < .3f)
                        spray(s, p->x, best, 3, 36, ledges[target].edge.seed);
                    resetFlake(s, p, 0);
                    p->y = -8;
                    continue;
                }
                if (p->y > s->height + 8)
                    resetFlake(s, p, 0);
            }
            if (s->mode == 1 && p->y < s->height - 76 * s->scale)
                continue;
            float fade = .57f + .43f * p->z;
            if (s->style == 4)
                fade *= sat((visible - i) / 5.f);
            if (s->side)
                fade *= sat((s->side < 0 ? s->width - p->x : p->x) / (18 * s->scale));
            paintFlake(s, p->x, p->y, p->z, p->angle, fade, 0, s->count);
        }
    }
    if (s->side)
        return;
    for (int i = 0; i < MAX_PUFFS; i++) {
        Puff *p = s->puffs + i;
        if (p->life <= 0)
            continue;
        // A spray or chunk from a window must not linger after switching to bottom-only.
        if (s->mode == 1 && p->origin != 0xffffffffu) {
            p->life = 0;
            continue;
        }
        float lastX = p->x, lastY = p->y;
        if (p->chunk) {
            if (s->phase == 3) {
                p->life = 0;
                continue;
            }
            p->dx += (s->style == 3   ? 55.f * s->scale
                      : s->style == 4 ? 55.f * gale(s->front) * s->scale
                                      : 0.f) *
                     dt;
        }
        p->dy += dt * (p->chunk ? 550.f : 310.f) * s->scale;
        p->x += dt * p->dx;
        p->y += dt * p->dy;
        p->life -= dt;
        if (landChunk(s, p, lastX, lastY, ledges, nledges))
            continue;
        if (p->y > s->height + 10 * s->scale) {
            p->life = 0;
            continue;
        }
        // Detached snow lives in front of lower windows, behind its originating surface.
        int mask = s->count;
        for (int j = 0; j < s->count; j++)
            if (s->edges[j].seed == p->origin) {
                mask = j + 1;
                break;
            }
        paintFlake(s, p->x, p->y, .55f, 0, sat(p->life * 4), p->chunk ? 2 : 1, mask);
        if (p->chunk)
            paintFlake(s, p->x + 2.7f * s->scale, p->y + s->scale, .68f, 0, sat(p->life * 4), 2, mask);
    }
    for (int i = 0; i < nledges; i++)
        paintBank(s, &ledges[i], i);
}
