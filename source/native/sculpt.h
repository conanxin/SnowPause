// Original SnowPause character renderer, in a 180 by 180 logical-pixel square.
// Ellipse and capsule primitives use coverage antialiasing and premultiplied BGRA.
#pragma once
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
typedef struct {
    uint32_t *px;
    int size;
    float scale;
    int scarf, face; // 0 follows outfit, otherwise 1..3; 0 smile, 1 sleepy, 2 surprised
    float gazeX, gazeY, blink;
    int rows;               // zero on the square snowman and cabin canvases
    float lean, reach, arm; // optional shift, inside arm direction, hand lift
    int season;             // Cached village surface only. 0 winter, 1 spring, 2 summer, 3 autumn.
    int moon;               // Cached village night only. 0 classic full moon, else phase 1..100.
} Art;
static int artRows(const Art *c) { return c->rows ? c->rows : c->size; }
static float clamp01(float n) { return fminf(1.f, fmaxf(0.f, n)); }
static uint32_t mixRGB(uint32_t a, uint32_t b, float t) {
    uint32_t v = 0;
    for (int i = 0; i <= 16; i += 8)
        v |= (uint32_t)(((a >> i) & 255) * (1 - t) + ((b >> i) & 255) * t + .5f) << i;
    return v;
}
static void dotOver(uint32_t *d, uint32_t col, float a) {
    if (a <= 0)
        return;
    if (a >= 1) {
        *d = 0xff000000 | col;
        return;
    }
    unsigned src = (unsigned)(a * 255 + .5f), inv = 255 - src;
    uint32_t x = *d, res = (src + ((x >> 24) * inv + 127) / 255) << 24;
    for (int i = 0; i <= 16; i += 8)
        res |= ((((col >> i) & 255) * src + ((x >> i) & 255) * inv + 127) / 255) << i;
    *d = res;
}
static void oval(Art *c, float x, float y, float w, float h, unsigned lit, unsigned dim, float alpha) {
    float k = c->scale;
    int l = (int)fmaxf(0, (x - w) * k - 1), r = (int)fminf(c->size, (x + w) * k + 2);
    int t = (int)fmaxf(0, (y - h) * k - 1), b = (int)fminf(artRows(c), (y + h) * k + 2);
    for (int j = t; j < b; j++)
        for (int i = l; i < r; i++) {
            float u = ((i + .5f) / k - x) / w, v = ((j + .5f) / k - y) / h, q = u * u + v * v;
            float a = clamp01(.5f + (1 - sqrtf(q)) * fminf(w, h) * k);
            if (a <= 0)
                continue;
            float shade = clamp01(.10f + .22f * u + .24f * v + .52f * q);
            dotOver(&c->px[j * c->size + i], lit == dim ? lit : mixRGB(lit, dim, shade), a * alpha);
        }
}
static void stroke(Art *c, float x, float y, float u, float v, float radius, unsigned rgb) {
    float k = c->scale, dx = u - x, dy = v - y, len = fmaxf(.00001f, dx * dx + dy * dy);
    int l = (int)fmaxf(0, (fminf(x, u) - radius) * k - 1),
        r = (int)fminf(c->size, (fmaxf(x, u) + radius) * k + 2);
    int t = (int)fmaxf(0, (fminf(y, v) - radius) * k - 1),
        b = (int)fminf(artRows(c), (fmaxf(y, v) + radius) * k + 2);
    for (int j = t; j < b; j++)
        for (int i = l; i < r; i++) {
            float sx = (i + .5f) / k - x, sy = (j + .5f) / k - y;
            float proj = clamp01((sx * dx + sy * dy) / len);
            float ex = sx - dx * proj, ey = sy - dy * proj;
            dotOver(c->px + j * c->size + i, rgb, clamp01((radius - sqrtf(ex * ex + ey * ey)) * k + .5f));
        }
}
static void snowOrb(Art *c, float x, float y, float w, float h) {
    oval(c, x, y, w + 1, h + 1, 0x88aecf, 0x688cb1, .96f);
    oval(c, x, y, w, h, 0xffffff, 0x9cc3de, 1);
    // Tiny stable snow grains, anchored to the sphere.
    for (int i = 1; i <= 76; i++) {
        float u = sinf(31.1f * i), v = cosf(47.63f * i);
        if (u * u + v * v < .86f)
            oval(c, x + w * u, y + h * v, .59f, .57f, 0xffffff, 0xffffff, .63f);
    }
}
static void drawSculpt(Art *c, int stages, int built, int look, float roll, float joy, float fall) {
    memset(c->px, 0, sizeof(uint32_t) * c->size * c->size);
    if (!built)
        return;
    static const unsigned red[] = {0xd13e3f, 0x168078, 0x4657a0}, deep[] = {0x922443, 0x154d55, 0x282e63},
                          light[] = {0xffca8e, 0xffdc8f, 0xf8aac4};
    unsigned scarf = red[look], shadow = deep[look], trim = light[look];
    float bounce = joy * (1 - fall), y = 160 - 3 * bounce;
    int done = built == stages;
    float baseR = stages == 3 ? 38 : 42;
    float grown = (built == 1 && !done) ? .78f + roll * .22f : 1;
    float radius = baseR * grown;
    if (fall > .01f)
        y += 4 * fall;
    oval(c, 90, 161, 51, 7, 0x34567c, 0x304b6e, .19f * (1 - fall));
    oval(c, 92, 159, 37, 4, 0x31476a, 0x25375a, .2f * (1 - fall));
    float body = y - radius * .86f, mid = stages == 3 ? body - 46 : body;
    float head = mid - (stages == 3 ? 36 : 48);
    float hX = 90 + sin(4 * bounce) * 2 + 47 * fall, hY = head + (147 - head) * fall * fall;
    float still = 1.f - fall;
    hX += (3.2f * c->gazeX + c->lean) * still;
    hY += (1.75f * c->gazeY + 1.3f * joy) * still;
    float mX = 90 + c->lean * .42f - 40 * fall, mY = mid + (139 - mid) * fall * fall;
    if (done && fall < .32f) {
        for (int k = -1; k <= 1; k += 2) {
            float a = 90 + k * 51, b = mid - 14 + (stages == 2 ? 0 : 2) - (k == 1 ? joy * 16 : 0);
            if (k == c->reach) {
                b = mid - 13 - c->arm;
                a += k * 3;
                float elbow = mid + 4 - c->arm * .46f;
                stroke(c, 90 + k * 16, mid + 1, 90 + k * 36, elbow, 2.8f, 0x653b2a);
                stroke(c, 90 + k * 36, elbow, a, b, 2.5f, 0x724431);
            } else
                stroke(c, 90 + k * 17, mid + 1, a, b, 2.5f, 0x724431);
            stroke(c, a, b, a + k * 12, b - 11, 2.1f, 0x774631);
            stroke(c, a, b, a + k * 15, b + 1, 1.9f, 0x704031);
            stroke(c, a - k * 4, b, a - k * 5, b - 11, 1.8f, 0x815238);
        }
    }
    snowOrb(c, 90, body, radius, radius * .87f);
    if (stages == 3 && built >= 2)
        snowOrb(c, mX, mY, 29, 25);
    if (done) {
        if (fall < .2f) {
            for (int i = 0; i < 3; i++) {
                float cy = mid + 1 + i * (stages == 3 ? 11 : 12);
                oval(c, 88, cy, 3.05f, 3.15f, 0x435271, 0x141d3a, 1);
                oval(c, 87, cy - 1, .85f, .82f, 0xf6faff, 0xf6faff, .9f);
            }
        }
        float r = stages == 3 ? 22 : 27;
        snowOrb(c, hX, hY, r, r * .94f);
        for (int i = -1; i <= 1; i += 2) {
            oval(c, hX + i * r * .63f, hY + 6, 4.7f, 2.65f, 0xffac9a, 0xf08e8e, .68f);
            if (joy > .65f || c->face == 1 || c->blink > .55f) {
                float a = hX + i * 8;
                stroke(c, a - 2.4f, hY - .6f, a, hY + 1, 1, 0x202943);
                stroke(c, a, hY + 1, a + 2.4f, hY - .6f, 1, 0x202943);
            } else {
                float eyeX = hX + i * 8 + c->gazeX * 1.6f * still, eyeY = hY + c->gazeY * 1.2f * still;
                oval(c, eyeX, eyeY, 2.05f, (c->face == 2 ? 3.3f : 2.75f) * (1 - .83f * c->blink), 0x2b354d,
                     0x101d36, 1);
                oval(c, eyeX - .6f, eyeY - 1, .63f, .8f, 0xffffff, 0xffffff, 1);
            }
        }
        if (c->face == 2 && joy < .4f)
            oval(c, hX, hY + 10, 2.3f, 2.65f, 0x613536, 0x241c22, 1);
        else
            for (int i = -2; i <= 2; i++)
                oval(c, hX + i * 2.6f, hY + 11 - .47f * i * i, .95f, 1, 0x432f37, 0x241c22, 1);
        for (int i = 0; i < 9; i++)
            oval(c, hX - 1 - i * 1.14f, hY + 4 + i * .16f, 3.35f - i * .31f, 3.35f - i * .31f, 0xffae49,
                 0xd35228, 1);
        if (fall < .56f) {
            float neck = hY + r * .82f;
            int color = c->scarf ? c->scarf - 1 : look;
            unsigned scarf = red[color], shadow = deep[color], trim = light[color];
            stroke(c, hX + 13, neck + 2, hX + 20 + 5 * joy, neck + 24, 5.9f, shadow);
            stroke(c, hX + 12, neck + 2, hX + 19 + 5 * joy, neck + 23, 5, scarf);
            stroke(c, hX + 13 + 5 * joy, neck + 20, hX + 23 + 5 * joy, neck + 17, 1.65f, trim);
            stroke(c, hX - r * .85f, neck + 1, hX + r * .86f, neck + 2, 5.9f, shadow);
            stroke(c, hX - r * .85f, neck - 1, hX + r * .85f, neck, 5, scarf);
            for (int i = -1; i <= 1; i++)
                stroke(c, hX + 13 * i, neck - 5, hX + 13 * i - 2, neck + 3, 1.6f, trim);
        }
        float hat = hY - r * .47f - 23 * fall * (1 - fall);
        if (look == 1) {
            stroke(c, hX - r, hat + 10, hX - r + 6, hat - 6, 3, shadow);
            stroke(c, hX - r + 6, hat - 6, hX - 7, hat - 11, 3, shadow);
            stroke(c, hX - 7, hat - 11, hX + 9, hat - 11, 3, shadow);
            stroke(c, hX + 9, hat - 11, hX + r - 4, hat - 4, 3, shadow);
            stroke(c, hX + r - 4, hat - 4, hX + r, hat + 10, 3, shadow);
            for (int k = -1; k <= 1; k += 2) {
                oval(c, hX + k * r, hat + 10, 6, 9, trim, shadow, 1);
                oval(c, hX + k * (r + 1), hat + 10, 5, 7, 0x65c8ae, scarf, 1);
            }
        } else if (look == 2) {
            stroke(c, hX - 11, hat - 16, hX + 12, hat - 16, 5, shadow);
            stroke(c, hX - 10, hat - 9, hX + 11, hat - 9, 8, shadow);
            stroke(c, hX - 16, hat - 5, hX + 16, hat - 5, 2.9f, trim);
            stroke(c, hX - r - 2, hat, hX + r + 2, hat, 3, shadow);
            oval(c, hX + 12, hat - 7, 3.55f, 3.55f, 0xffefaa, 0xff9f45, 1);
        } else {
            oval(c, hX + 1, hat - 6, r + 1, 12, 0xf35547, shadow, 1);
            for (int i = -3; i <= 3; i++)
                stroke(c, hX + i * 4 + 2, hat - 13 + abs(i), hX + i * 5, hat - 4, 1, scarf);
            stroke(c, hX - r, hat + 1, hX + r, hat + 2, 4.9f, shadow);
            stroke(c, hX - r, hat, hX + r, hat + 1, 4.4f, scarf);
            for (int i = -4; i <= 4; i++)
                stroke(c, hX + i * 5, hat - 2, hX + i * 5 - 1, hat + 3, .75f, 0xf57965);
            snowOrb(c, hX + 5, hat - 19, 6.8f, 6.8f);
        }
    } else {
        float sy = built == 1 ? body : mY;
        float x = 90 + 8 * sinf(roll * 6), w = 8;
        oval(c, x, sy, w + 4, w + 4, 0xffffff, 0xd8e9f9, .82f);
        stroke(c, x - w * .62f, sy, x + w * .62f, sy, 1.7f, 0x4169a8);
        stroke(c, x, sy - w * .62f, x, sy + w * .62f, 1.7f, 0x4169a8);
    }
    if (fall > 0) {
        for (int j = 0; j < 36; j++) {
            float x = 90 + 73 * sinf(j * 73.13f) * fall;
            float yy = 145 - (50 + 31 * cosf(j * 6.73f)) * 4 * fall * (1 - fall) + fall * 14;
            oval(c, x, yy, 1 + j % 3, 1 + j % 3, 0xffffff, 0xb9e0ff, 1 - fall * .55f);
        }
    }
}
