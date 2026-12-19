// One village at a time. The desktop owner supplies playAllowed and scenePulse.
#pragma once
static int beginMeeting(int kind, int a, int b, int demo, int automatic) {
    if (kind < 1 || kind > 3 || a < 0 || a >= 4 || b < 0 || b >= 4 || a == b || !park.hwnd ||
        !playAllowed() || park.game.mode || neighbors.current.kind ||
        (!demo && (!resident(a) || !resident(b) || tucked || family[a].held || family[b].held)))
        return 0;
    if (demo) {
        a = 0;
        b = 3;
    }
    Encounter e = {.slot = {a, b}, .kind = kind};
    e.bond = demo ? 5 : bondCount(a, b);
    for (int i = 0; i < 2; i++) {
        int j = e.slot[i];
        Buddy *p = &family[j];
        e.guest[i] = demo ? (Guest){3, i, 0, 0} : (Guest){p->parts, p->look, p->art.scarf, p->art.face};
        e.nature[i] = demo ? i : neighbors.people[j].nature;
    }
    endRecap();
    endPreview();
    neighbors.current = e;
    neighbors.demo = demo;
    neighbors.automatic = automatic;
    // Lend just the two participants to the village. A preview uses stand-ins.
    if (!demo) {
        onStage = (1 << a) | (1 << b);
        putBuddy(&family[a]);
        putBuddy(&family[b]);
    }
    neighbors.start = GetTickCount64();
    neighbors.lastSecond = -1;
    scenePulse(1);
    if (!park.animated || !neighbors.current.kind) {
        finishMeeting(0);
        scenePulse(1);
        return 0;
    }
    return 1;
}
static void scheduleMeeting(ULONGLONG now, int hour) {
    if (hour != neighbors.lastHour) {
        neighbors.lastHour = hour;
        roster();
        // Sleep shifts change on the hour; a still (reduced motion) village redraws once.
        if (park.sky.calm)
            scenePulse(1);
    }
    if (!neighbors.enabled || neighbors.current.kind)
        return;
    if (tucked || !playAllowed() || park.game.mode || recap.count || park.previewUntil) {
        neighbors.next = max(neighbors.next, now + 30000);
        return;
    }
    if (now < neighbors.next)
        return;
    for (int i = 0; i < 4; i++)
        if (family[i].held || family[i].walking || family[i].fallen)
            return;
    int a = 0, b = 0;
    if (!invitationPair(hour, &a, &b)) {
        neighbors.next = now + 10000;
        return;
    }
    int kind = preferredPlan(neighbors.people[a].nature, neighbors.turn);
    if (beginMeeting(kind, a, b, 0, 1)) {
        neighbors.turn++;
        neighbors.cursor = (a + 1) % 4;
    } else
        neighbors.next = now + 30000;
}
static int peopleCommand(LPCWSTR msg) {
    if (!wcscmp(msg, L"roster")) {
        roster();
        meetingReport(GetTickCount64());
        return 1;
    }
    if (!wcsncmp(msg, L"profile ", 8)) {
        post(setProfile(msg + 8) ? L"profile saved" : L"profile error");
        return 1;
    }
    if (!wcscmp(msg, L"social 0") || !wcscmp(msg, L"social 1")) {
        neighbors.enabled = msg[7] == L'1';
        ULONGLONG earliest = GetTickCount64() + 30000;
        if (neighbors.next < earliest)
            neighbors.next = earliest;
        if (!neighbors.enabled && neighbors.current.kind && neighbors.automatic) {
            finishMeeting(0);
            scenePulse(1);
        }
        return 1;
    }
    if (!wcscmp(msg, L"meet stop") || !wcscmp(msg, L"meet leave")) {
        if (neighbors.current.kind && (msg[5] == L's' || neighbors.demo)) {
            finishMeeting(0);
            scenePulse(1);
        }
        return 1;
    }
    if (!wcsncmp(msg, L"meet ", 5)) {
        if (lstrlenW(msg) != 12 || msg[6] != 32 || msg[8] != 32 || msg[10] != 32 ||
            (msg[11] != L'0' && msg[11] != L'1') ||
            !beginMeeting(msg[5] - 48, msg[7] - 48, msg[9] - 48, msg[11] - 48, 0))
            post(L"meeting blocked");
        return 1;
    }
    return 0;
}
