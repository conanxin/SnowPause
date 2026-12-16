// Regenerate the two settings previews, at 2x. Pipe stdout to an RGBA PNG encoder.
#include <stdio.h>
#include "../native/village.h"
static uint32_t pixels[704 * 704];
int main(int argc, char **argv) {
    Art c = {.px = pixels, .size = 704, .scale = 2};
    renderVillage(&c, argc > 1 && atoi(argv[1]), 4, 0);
    for (int i = 0; i < 704 * 352; i++) {
        uint32_t v = pixels[i];
        unsigned a = v >> 24;
        for (int j = 2; j >= 0; j--)
            putchar(a ? (((v >> (8 * j)) & 255) * 255 + a / 2) / a : 0);
        putchar(a);
    }
    return 0;
}
