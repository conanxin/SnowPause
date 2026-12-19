// Local resident identities. Store fixed-size UTF-16 profiles as profile structs
// so a pre-existing ANSI Village.ini also preserves names from other alphabets.
#pragma once
#include "social.h"
typedef struct {
    wchar_t name[9];
    unsigned char nature, shift;
} Biography;
static struct {
    Biography people[4];
    int outings[4][4];
    Encounter current;
    int demo, automatic, enabled, turn, cursor, lastSecond, lastHour;
    ULONGLONG start, next;
} neighbors;
static int clockHour(void) {
    SYSTEMTIME local;
    GetLocalTime(&local);
    return local.wHour;
}
static Biography originalProfile(int i) {
    const wchar_t *names[] = {L"小雪", L"松果", L"蓝莓", L"冬青"};
    Biography b = {.nature = i % 3, .shift = (i + 1) % 3};
    wcscpy(b.name, names[i]);
    return b;
}
static int legalName(const wchar_t *name) {
    int n = lstrlenW(name);
    if (n < 1 || n > 8 || name[0] == L' ' || name[n - 1] == L' ')
        return 0;
    for (int i = 0; i < n; i++) {
        unsigned x = name[i];
        if (x < 32 || x == L'|' || x == 127)
            return 0;
        if (x >= 0xd800 && x <= 0xdbff) {
            if (name[i + 1] < 0xdc00 || name[i + 1] > 0xdfff)
                return 0;
            i++;
        } else if (x >= 0xdc00 && x <= 0xdfff)
            return 0;
    }
    return 1;
}
static int bondCount(int a, int b) {
    int lo = min(a, b), hi = max(a, b);
    return friends.visits[lo][hi] + neighbors.outings[lo][hi];
}
#include "diary.h"
static void writeOutings(int a, int b) {
    if (!friends.file[0])
        return;
    wchar_t key[8], value[16];
    swprintf(key, 8, L"%d-%d", a + 1, b + 1);
    swprintf(value, 16, L"%d", neighbors.outings[a][b]);
    WritePrivateProfileStringW(L"Visits", key, neighbors.outings[a][b] ? value : NULL, friends.file);
}
static void loadPeople(void) {
    readGenerations();
    for (int i = 0; i < 4; i++) {
        Biography b = {0};
        if (!resident(i) || !GetPrivateProfileStructW(L"People", slotNames[i], &b, sizeof b, friends.file) ||
            b.name[8] != 0 || !legalName(b.name) || b.nature >= 3 || b.shift >= 3)
            b = originalProfile(i);
        neighbors.people[i] = b;
        for (int j = i + 1; j < 4; j++) {
            wchar_t key[8];
            swprintf(key, 8, L"%d-%d", i + 1, j + 1);
            unsigned n = GetPrivateProfileIntW(L"Visits", key, 0, friends.file);
            neighbors.outings[i][j] = resident(i) && resident(j) && n <= 999999 ? (int)n : 0;
        }
    }
}
static void roster(void) {
    if (!loaded || quitting)
        return;
    generationsReport();
    wchar_t msg[360] = {0};
    int at = 0;
    at = swprintf(msg, 360, L"roster %d %d", clockHour(), tucked);
    for (int i = 0; i < 4; i++) {
        Buddy *p = &family[i];
        Biography b = neighbors.people[i];
        at += swprintf(msg + at, 360 - at, L"|%d %d %d %d %ls",
                       resident(i) ? 2
                       : p->stage  ? 1
                                   : 0,
                       p->look, b.nature, b.shift, b.name);
    }
    for (int i = 0; i < 4; i++)
        for (int j = i + 1; j < 4; j++)
            at += swprintf(msg + at, 360 - at, L"|%d", bondCount(i, j));
    post(msg);
}
static int setProfile(LPCWSTR args) {
    // Three single digits, then the complete name including any interior spaces.
    if (lstrlenW(args) < 7 || args[1] != 32 || args[3] != 32 || args[5] != 32 || !legalName(args + 6))
        return 0;
    int i = args[0] - L'0', nature = args[2] - L'0', shift = args[4] - L'0';
    if (i < 0 || i >= 4 || !resident(i) || nature < 0 || nature > 2 || shift < 0 || shift > 2 ||
        !friends.file[0])
        return 0;
    Biography b = {.nature = nature, .shift = shift};
    wcscpy(b.name, args + 6);
    if (!WritePrivateProfileStructW(L"People", slotNames[i], &b, sizeof b, friends.file))
        return 0;
    neighbors.people[i] = b;
    roster();
    return 1;
}
static void meetingReport(ULONGLONG now) {
    Encounter *e = &neighbors.current;
    if (!e->kind)
        return;
    int left = max(0, 12 - (int)((now - neighbors.start) / 1000));
    neighbors.lastSecond = left;
    wchar_t msg[80];
    swprintf(msg, 80, L"meeting %d %d %d %d %d %d", e->kind, e->slot[0], e->slot[1], neighbors.demo,
             neighbors.automatic, left);
    post(msg);
}
static void finishMeeting(int complete) {
    Encounter *e = &neighbors.current;
    if (!e->kind)
        return;
    int a = min(e->slot[0], e->slot[1]), b = max(e->slot[0], e->slot[1]);
    int real = complete && !neighbors.demo && resident(a) && resident(b);
    if (real) {
        if (neighbors.outings[a][b] < 999999)
            neighbors.outings[a][b]++;
        writeOutings(a, b);
        rememberPair(e->kind, e->slot[0], e->slot[1], neighbors.automatic);
    }
    e->kind = 0;
    park.dirty = 1;
    if (!neighbors.demo) {
        onStage = 0;
        if (!quitting) {
            putBuddy(&family[a]);
            putBuddy(&family[b]);
        }
    }
    ULONGLONG next = GetTickCount64() + (real ? 180000 : 30000);
    if (neighbors.next < next)
        neighbors.next = next;
    roster();
    post(real ? L"meeting done" : complete ? L"meeting preview" : L"meeting stopped");
}
static void resetPerson(int i) {
    if (neighbors.current.kind && (neighbors.current.slot[0] == i || neighbors.current.slot[1] == i))
        finishMeeting(0);
    retireIdentity(i);
    neighbors.people[i] = originalProfile(i);
    if (friends.file[0])
        WritePrivateProfileStringW(L"People", slotNames[i], NULL, friends.file);
    for (int j = 0; j < 4; j++) {
        int a = min(i, j), b = max(i, j);
        if (neighbors.outings[a][b]) {
            neighbors.outings[a][b] = 0;
            writeOutings(a, b);
        }
    }
}
static int invitationPair(int hour, int *a, int *b) {
    // Rotate hosts, then prefer a familiar neighbour who is also awake.
    for (int k = 0; k < 4; k++) {
        int i = (neighbors.cursor + k) % 4;
        if (!resident(i) || !awakeAt(neighbors.people[i].shift, hour))
            continue;
        int high = -1;
        for (int q = 1; q < 4; q++) {
            int j = (i + q) % 4;
            if (!resident(j) || !awakeAt(neighbors.people[j].shift, hour))
                continue;
            int score = bondCount(i, j);
            if (score > high) {
                *a = i;
                *b = j;
                high = score;
            }
        }
        if (high >= 0)
            return 1;
    }
    return 0;
}
