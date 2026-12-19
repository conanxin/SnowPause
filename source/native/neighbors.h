// Only completed forest walks between two real snowmen are remembered.
#pragma once
#include "hamlet.h"
static struct {
    wchar_t file[4096];
    int visits[4][4];
    int leader, partner;
} friends;
static int resident(int i) {
    return family[i].parts >= 2 && family[i].stage == family[i].parts && !family[i].fallen;
}
#include "household.h"
static int regulars(int *a, int *b) {
    int highest = -1;
    *a = *b = -1;
    for (int i = 0; i < 4; i++)
        if (resident(i))
            for (int j = i + 1; j < 4; j++)
                if (resident(j) && friends.visits[i][j] > highest) {
                    highest = friends.visits[i][j];
                    *a = i;
                    *b = j;
                }
    return max(0, highest);
}
static void friendReport(void) {
    int a, b, n = regulars(&a, &b);
    wchar_t msg[70];
    swprintf(msg, 70, L"friends %d %d %d", a + 1, b + 1, n);
    post(msg);
    roster();
}
static void saveVisits(int a, int b) {
    if (!friends.file[0])
        return;
    wchar_t key[8], amount[16];
    swprintf(key, 8, L"%d-%d", a + 1, b + 1);
    swprintf(amount, 16, L"%d", friends.visits[a][b]);
    WritePrivateProfileStringW(L"Walks", key, friends.visits[a][b] ? amount : NULL, friends.file);
}
static void forgetResident(int slot) {
    resetPerson(slot);
    for (int i = 0; i < 4; i++) {
        int a = min(slot, i), b = max(slot, i);
        if (friends.visits[a][b]) {
            friends.visits[a][b] = 0;
            saveVisits(a, b);
        }
    }
    friendReport();
}
static void visitTogether(void) {
    int a = min(friends.leader, friends.partner), b = max(friends.leader, friends.partner);
    if (a < 0 || b >= 4 || a == b || !resident(a) || !resident(b))
        return;
    if (friends.visits[a][b] < 999999)
        friends.visits[a][b]++;
    saveVisits(a, b);
    rememberPair(4, friends.leader, friends.partner, park.autoStarted);
    friendReport();
}
static void initFriends(const wchar_t *folder) {
    swprintf(friends.file, 4096, L"%ls\\Village.ini", folder);
    swprintf(diaryPath, 4096, L"%ls\\VillageDiary.log", folder);
    loadPeople();
    for (int a = 0; a < 4; a++)
        for (int b = a + 1; b < 4; b++) {
            wchar_t key[8];
            swprintf(key, 8, L"%d-%d", a + 1, b + 1);
            unsigned n = GetPrivateProfileIntW(L"Walks", key, 0, friends.file);
            friends.visits[a][b] = resident(a) && resident(b) && n <= 999999 ? (int)n : 0;
        }
}
// Residents follow their sleep shifts and the weather. A preview passes a weather
// kind (0..4) so a clear night shows the night owl awake and the others asleep.
static void villageLife(Art *scene, Art *buffer, float time, int light, int level, Climate *w, float dt,
                        int preview) {
    Guest occupants[4] = {0};
    int a, b, n = regulars(&a, &b), count = 0, present[4] = {0};
    if (tucked)
        return;
    for (int i = 0; i < 4; i++)
        if (resident(i)) {
            Buddy *p = &family[i];
            occupants[i] = (Guest){p->parts, p->look, p->art.scarf, p->art.face};
            present[i] = 1;
            count++;
        }
    if (!count) {
        occupants[0] = (Guest){3, 0, 0, 0};
        occupants[3] = (Guest){3, 1, 0, 0};
        present[0] = present[3] = 1;
        a = 0;
        b = 3;
    }
    if (w) {
        int hour = clockHour();
        if (preview == WX_CLEAR)
            hour = light == 3 ? 23 : 7;
        else if (preview > 0)
            hour = 14;
        for (int i = 0; i < 4; i++)
            w->awake[i] = count ? awakeAt(neighbors.people[i].shift, hour) : light != 3;
        climateStep(w, dt, light, a, b);
        homeGlow(scene, w, present, light, sceneLights, time);
    }
    residentsIn(scene, buffer, occupants, a, b, n, light, time, level, w);
}
