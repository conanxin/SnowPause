// Three transparent 1080 x 390 frames: night village, lanterns with a meteor,
// and the aurora. Use the desktop renderer for the PNG export as well.
#include <stdio.h>
#include "../native/hamlet.h"
#define W 1080
#define H 390
static uint32_t pixels[W * H];
static void frame(void) {
    for (int i = 0; i < W * H; i++) {
        uint32_t p = pixels[i], a = p >> 24;
        for (int j = 16; j >= 0; j -= 8)
            putchar(a ? (((p >> j) & 255) * 255 + a / 2) / a : 0);
        putchar(a);
    }
    memset(pixels, 0, sizeof(pixels));
}
int main(void) {
    Art c = {.size = W, .rows = H, .scale = 1.5f, .px = pixels};
    grove(&c, 3, 3, 1, 0);
    villageBase(&c, 0, 1, 3);
    winterSky(&c, 3, 3, 5.05f);
    hearthSmoke(&c, 5.05f, 3);
    creatures(&c, 5.05f, 0);
    frame();
    festivalSky(&c, 4, 5.05f);
    iceLights(&c, 8, 5.05f);
    frame();
    festivalSky(&c, 8, 3.f);
    frame();
    return 0;
}
