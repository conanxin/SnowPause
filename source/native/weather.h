// SnowPause. Premultiplied BGRA desktop layer. Works in physical primary-monitor pixels.
#include <stdint.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define MAX_EDGES 96
#define MAX_FLAKES 680
typedef struct {
    float x, y, z, angle;
} Particle;
typedef struct {
    int l, t, r, b;
    unsigned seed;
} Edge;
typedef struct {
    int width, height, count;
    uint32_t *pixels;
    int phase, style, mode, compact, contrast, side;
    float scale, level;
    Edge edges[MAX_EDGES];
    Particle flakes[MAX_FLAKES];
} Weather;
static float random01(void) { return (float)rand() / ((float)RAND_MAX + 1.0f); }
static void resetFlake(Weather *s, Particle *p, int start) {
    p->x = random01() * s->width;
    p->y = start ? random01() * s->height : -4;
    p->angle = random01() * 6.28f;
    p->z = random01();
}
static void seedSnow(Weather *s) {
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
static void paintBank(Weather *s, Edge r, int prior, float depth) {
    if (s->level < .001f || r.t < 2 || r.t > s->height)
        return;
    float max = depth * s->scale * powf(s->level, .78f), k = (float)(r.seed % 159);
    int left = r.l < 0 ? 0 : r.l, right = r.r > s->width ? s->width : r.r;
    for (int x = left; x < right; x++) {
        float u = (x - r.l) / s->scale;
        float slope = fminf(1.f, fminf(u, (r.r - x) / s->scale) / 9.f);
        float noise =
            .82f + .12f * sinf(u * .042f + k) + .057f * sinf(u * .097f + k) + .025f * cosf(u * .391f + k);
        int n = (int)(max * slope * noise + .5f);
        if (n < 1 || hiddenAt(s, x, r.t - 1, prior))
            continue;
        for (int j = 0; j < n && j < r.t; j++) {
            int y = r.t - j - 1;
            if (j > 0 && hiddenAt(s, x, y, prior))
                break;
            s->pixels[(size_t)y * s->width + x] = j == n - 1 ? (s->contrast == 2   ? 0xea6195c3u
                                                                : s->contrast == 1 ? 0xd46e97bau
                                                                                   : 0xb47c97afu)
                                                             : (j < n / 4 ? 0xf2c3d7ebu : 0xfbf0f7fbu);
        }
    }
}
static void drawSnow(Weather *s, float dt) {
    static const int rate[] = {133, 245, 164, 313}, speed[] = {31, 46, 155, 94};
    memset(s->pixels, 0, (size_t)s->width * s->height * 4);
    if (!s->phase || s->phase == 4 || s->mode == 3)
        return;
    if (s->phase == 1 || s->phase == 2) {
        int n = (int)(s->width * (double)s->height / 1000000.0 * rate[s->style] / s->scale);
        if (n > MAX_FLAKES)
            n = MAX_FLAKES;
        if (n < 44)
            n = 44;
        if (s->compact)
            n = 36;
        if (s->side)
            n = (int)fminf(MAX_FLAKES,
                           fmaxf(18.f, s->height / (44.f * s->scale)) * (s->style == 0 ? 1.f : 1.35f));
        for (int i = 0; i < n; i++) {
            Particle *p = s->flakes + i;
            if (s->phase == 1) {
                p->y += dt * speed[s->style] * (.55f + p->z) * s->scale;
                p->x += dt * ((s->style == 3 ? 88.f : 4.f) + sinf(p->y * .022f + p->angle) * 15.f) * s->scale;
                if (p->y > s->height + 6)
                    resetFlake(s, p, 0);
                if (p->x > s->width + 4)
                    p->x = -3;
                if (p->x < -4)
                    p->x = s->width + 3.f;
            }
            int ox = (int)p->x, oy = (int)p->y;
            if (s->mode == 1 && oy < s->height - (int)(76 * s->scale))
                continue;
            if (s->mode == 0 && hiddenAt(s, ox, oy, s->count))
                continue;
            float fade = 1.f;
            if (s->side) {
                // The inner edge tapers toward the reading area.
                int inset = s->side < 0 ? s->width - ox : ox;
                fade = fminf(1.f, fmaxf(0.f, inset / (18.f * s->scale)));
            }
            float rad = (.98f + p->z * (s->style == 1 ? 2.4f : 1.72f) + .17f * s->contrast) * s->scale;
            int reach = (int)ceilf(rad + 1.5f * s->scale + .5f);
            for (int dy = -reach; dy <= reach; dy++)
                for (int dx = -reach; dx <= reach; dx++) {
                    int y = oy + dy, x = ox + dx + (s->style == 3 ? dy : 0);
                    if (y < 0 || y >= s->height || x < 0 || x >= s->width)
                        continue;
                    float dist = sqrtf((float)(dx * dx + dy * dy));
                    if (dist > rad + 1.5f * s->scale + .5f || (s->mode == 0 && hiddenAt(s, x, y, s->count)))
                        continue;
                    uint32_t color = flakeColor(dist, rad, p->z, s->scale, s->contrast, fade);
                    uint32_t *dst = s->pixels + (size_t)y * s->width + x;
                    if ((color >> 24) > (*dst >> 24))
                        *dst = color;
                }
        }
    }
    if (s->side)
        return;
    if (s->mode != 1)
        for (int i = 0; i < s->count; i++)
            paintBank(s, s->edges[i], i, 14);
    Edge floor = {0, s->height, s->width, s->height, 11};
    paintBank(s, floor, s->mode == 0 ? s->count : 0, s->compact ? 4 : (s->mode == 0 ? 10 : 15));
}
