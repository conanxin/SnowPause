// Render the village weather exactly as the desktop does (RGBA on stdout).
// weather_preview <kind 0-4> <season 0-3> <seconds> [frames] [moon 1-100] [residents 0-4]
// frames -1 renders one 1440-wide RGBA still.
// The climate is stepped from 0 s with the 15-second desktop preview script.
// frames > 1 writes that many BGRA frames at 30 fps, starting at <seconds>.
#include <stdio.h>
#include "../native/almanac.h"
static uint32_t pixels[1440 * 520], backdrop[1440 * 520], figure[320 * 320];
int main(int argc, char **argv) {
    int kind = argc > 1 ? atoi(argv[1]) : 1, season = argc > 2 ? atoi(argv[2]) : 1;
    float start = argc > 3 ? atof(argv[3]) : 5;
    int frames = argc > 4 ? atoi(argv[4]) : 1, moon = argc > 5 ? atoi(argv[5]) : 60;
    int people = argc > 6 ? atoi(argv[6]) : 4;
    // frames -1: one RGBA still at 1440 wide, for panel pictures.
    int big = frames < 0;
    if (big)
        frames = 1;
    int size = frames > 1 || big ? 1440 : 720, rows = size * PARK_H / PARK_W;
    Art scene = {.size = size, .rows = rows, .scale = size / (float)PARK_W, .px = pixels};
    int actor = size * 160 / PARK_W;
    Art buffer = {.size = actor, .scale = actor / 180.f, .px = figure};
    Guest all[4] = {{3, 0, 0, 0}, {2, 2, 2, 0}, {3, 1, 3, 0}, {3, 2, 1, 2}}, homes[4] = {0};
    int order[4] = {0, 3, 1, 2}, present[4] = {0};
    for (int i = 0; i < people && i < 4; i++) {
        homes[order[i]] = all[order[i]];
        present[order[i]] = 1;
    }
    int a = present[0] && present[3] ? 0 : -1, b = a < 0 ? -1 : 3;
    Climate w = {0};
    int light = 1, drawn = -1;
    // Night preview: the third resident keeps late hours, the others sleep.
    for (int i = 0; i < 4; i++)
        w.awake[i] = 1;
    float t = 0, dt = 1 / 30.f;
    for (int f = 0; t <= start + (frames - 1) * dt + 1e-4f; f++, t = f * dt) {
        w.target = wxScript(kind, t, &light);
        if (kind == WX_CLEAR)
            for (int i = 0; i < 4; i++)
                w.awake[i] = light == 3 ? i == 1 : i != 2;
        climateStep(&w, f ? dt : 0, light, a, b);
        if (t + 1e-4f < start)
            continue;
        if (light != drawn) {
            Art cache = scene;
            cache.px = backdrop;
            cache.season = season;
            cache.moon = moon;
            grove(&cache, 3, light, 1, 0);
            villageBase(&cache, 4, 1, light);
            annualDecor(&cache, 0, 1);
            drawn = light;
        }
        memcpy(pixels, backdrop, (size_t)size * rows * 4);
        winterSky(&scene, 3, light, t);
        skyVeil(&scene, &w, light, t);
        homeGlow(&scene, &w, present, light, 1, t);
        hearthSmoke(&scene, t, light);
        residentsIn(&scene, &buffer, homes, a, b, 1, light, t, 0, &w);
        creatures(&scene, t, 0);
        annualAir(&scene, season, 0, t, 1, wxAir(&w));
        precipitation(&scene, &w, light, t);
        for (int i = 0; i < size * rows; i++) {
            uint32_t v = pixels[i];
            unsigned al = v >> 24;
            if (frames > 1) {
                fwrite(&v, 4, 1, stdout);
                continue;
            }
            for (int j = 2; j >= 0; j--)
                putchar(al ? (((v >> (8 * j)) & 255) * 255 + al / 2) / al : 0);
            putchar(al);
        }
    }
    return 0;
}
