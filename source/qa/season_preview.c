// Render transparent sample frames or a continuous BGRA stream with the desktop drawing code.
#include <stdio.h>
#include "../native/almanac.h"
#define W 1440
#define H 520
static uint32_t pixels[W * H], backdrop[W * H], actor[320 * 320];
int main(int argc, char **argv) {
    int choice = argc > 1 ? atoi(argv[1]) : 2, light = argc > 2 ? atoi(argv[2]) : 2;
    if (choice < 0 || choice > 7 || light < 1 || light > 3)
        return 1;
    int season = choice < 4 ? choice : 0, event = choice < 4 ? 0 : choice - 3,
        kind = choice == 7   ? 1
               : choice >= 4 ? 2
                             : 3;
    float start = argc > 3 ? atof(argv[3]) : 4.6f;
    int frames = argc > 4 ? atoi(argv[4]) : 1;
    Art s = {.size = W, .rows = H, .px = pixels, .scale = 2};
    Art b = s;
    b.px = backdrop;
    Art f = {.size = 320, .scale = 320.f / 180.f, .px = actor};
    Encounter e = {.kind = kind,
                   .slot = {0, 3},
                   .nature = {SUNNY, KIND},
                   .bond = 5,
                   .guest = {{3, 0, 0, 0}, {3, 1, 0, 0}}};
    b.season = season;
    grove(&b, 3, light, 1, 0);
    villageBase(&b, 4, 1, light);
    annualDecor(&b, event, 1);
    for (int i = 0; i < frames; i++) {
        float t = start + i / 30.f;
        memcpy(s.px, b.px, sizeof pixels);
        winterSky(&s, 3, light, t);
        hearthSmoke(&s, t, light);
        encounterFrame(&s, &f, &e, t);
        creatures(&s, t, 0);
        annualAir(&s, season, event, t, 1);
        if (frames > 1) {
            for (int j = 0; j < W * H; j++) {
                unsigned v = pixels[j], a = 255 - (v >> 24);
                pixels[j] = v + ((a * 55 + 127) / 255) + (((a * 32 + 127) / 255) << 8) +
                            (((a * 16 + 127) / 255) << 16);
            }
            fwrite(pixels, 1, sizeof pixels, stdout);
        } else {
            for (int j = 0; j < W * H; j++) {
                unsigned v = pixels[j], a = v >> 24;
                for (int q = 16; q >= 0; q -= 8)
                    putchar(a ? (((v >> q) & 255) * 255 + a / 2) / a : 0);
                putchar(a);
            }
        }
    }
    return 0;
}
