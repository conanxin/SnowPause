// Render the exact desktop art for activity previews (RGBA bytes on stdout).
#include <stdio.h>
#include "../native/hamlet.h"
static uint32_t pixels[PARK_W * PARK_H], figure[180 * 180];
int main(int argc, char **argv) {
    int theme = argc > 1 ? atoi(argv[1]) : 0, mode = argc > 2 ? atoi(argv[2]) : 1;
    float time = argc > 3 ? atof(argv[3]) : 1.09f;
    Art scene = {.size = PARK_W, .rows = PARK_H, .scale = 1, .px = pixels};
    Art actor = {.size = 160, .scale = 160 / 180.f, .px = figure};
    Outing o = {
        .mode = mode, .age = time, .path = time, .lastAction = -10, .guest = {{3, 0, 0, 0}, {3, 1, 0, 0}}};
    int light = argc > 4 ? atoi(argv[4]) : 3;
    int rounds = argc > 5 ? atoi(argv[5]) : 0;
    int level = argc > 6 ? atoi(argv[6]) : 0;
    grove(&scene, theme, light, 1, rounds);
    if (theme == 3)
        villageBase(&scene, level, 1, light);
    winterSky(&scene, theme, light, time);
    if (theme == 3)
        hearthSmoke(&scene, time, light);
    if (theme == 3)
        festivalSky(&scene, rounds, time);
    if (mode)
        playFrame(&scene, &actor, &o);
    else {
        if (theme == 3) {
            Guest homes[4] = {{3, 0, 0, 0}, {2, 2, 2, 0}, {3, 1, 3, 0}, {3, 2, 1, 2}};
            residents(&scene, &actor, homes, 0, 3, 1, light, time, level);
            mailFlight(&scene, time, level);
            iceLights(&scene, rounds, time);
        }
        creatures(&scene, time, theme != 3);
    }
    for (int i = 0; i < PARK_W * PARK_H; i++) {
        uint32_t v = pixels[i];
        unsigned a = v >> 24;
        for (int j = 2; j >= 0; j--)
            putchar(a ? (((v >> (8 * j)) & 255) * 255 + a / 2) / a : 0);
        putchar(a);
    }
    return 0;
}
