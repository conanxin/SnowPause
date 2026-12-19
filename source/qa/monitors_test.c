// Windows-only integration test. The monitor inventory and foreground window
// are synthetic. The weather surfaces, timers and pixels are real Win32 ones.
// No resolution, DPI or display settings are changed.
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#include <windows.h>
#include <stdio.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <string.h>
#include <assert.h>
static MONITORINFO fake[2] = {{sizeof(MONITORINFO), {0, 0, 840, 600}, {0, 0, 840, 560}, MONITORINFOF_PRIMARY},
                              {sizeof(MONITORINFO), {-960, -120, 0, 660}, {-960, -120, 0, 620}, 0}};
static HMONITOR simulated(int index) { return (HMONITOR)&fake[index]; }
static HMONITOR focus;
static int connected = 2;
static HWND foreground;
static BOOL inventory(HDC dc, LPCRECT clip, MONITORENUMPROC cb, LPARAM data) {
    for (int i = 0; i < connected; i++)
        if (!cb(simulated(i), 0, &fake[i].rcMonitor, data))
            break;
    return TRUE;
}
static HMONITOR choosePoint(POINT pt, DWORD flags) { return simulated(connected > 1 && pt.x < 0); }
static BOOL queryInfo(HMONITOR h, MONITORINFO *info) {
    for (int i = 0; i < connected; i++)
        if (h == simulated(i)) {
            *info = fake[i];
            return TRUE;
        }
    return FALSE;
}
static HRESULT WINAPI dpiQuery(HMONITOR h, int type, UINT *x, UINT *y) {
    *x = *y = h == simulated(1) ? 144 : 96;
    return S_OK;
}
static FARPROC testProc(HMODULE module, LPCSTR name) {
    if (!strcmp(name, "GetDpiForMonitor"))
        return (FARPROC)dpiQuery;
    return GetProcAddress(module, name);
}
#define GetProcAddress testProc
#define GetForegroundWindow() foreground
#define EnumDisplayMonitors inventory
#define MonitorFromPoint choosePoint
#define MonitorFromWindow(w, flags) focus
#define GetMonitorInfoW queryInfo
#include "../native/app.c"
static void alarmTest(void) {
    command(L"alerts 1 0 70");
    command(L"deadline 1 25000 5");
    checkAlarm();
    assert(!reminder.delivered && !reminder.shown);
    command(L"deadline 0 0 0");
    checkAlarm();
    assert(!reminder.delivered && !reminder.shown);
    command(L"deadline 2 0 15");
    checkAlarm();
    assert(reminder.shown == LONG_BREAK && reminder.cardMinutes == 15 && !reminder.audioOK);
    assert(GetWindowLongPtrW(reminder.window, GWL_EXSTYLE) & WS_EX_NOACTIVATE);
    dismissCard();
    command(L"long");
    assert(!reminder.shown && reminder.delivered);
    command(L"deadline 3 60000 0");
    command(L"done");
    assert(reminder.shown == BREAK_OVER);
    dismissCard();
    checkAlarm();
    assert(!reminder.shown);
    command(L"alerts 0 0 70");
    command(L"deadline 1 0 5");
    checkAlarm();
    assert(!reminder.shown && !reminder.pending);
    command(L"alerts 2 0 70");
    foreground = CreateWindowW(L"STATIC", L"full", WS_POPUP, 0, 0, 840, 600, 0, 0, instance, NULL);
    command(L"deadline 4 0 0");
    checkAlarm();
    assert(reminder.pending == AUTO_NEXT && !reminder.shown);
    DestroyWindow(foreground);
    foreground = NULL;
    presentCard();
    assert(reminder.shown == AUTO_NEXT);
    dismissCard();
    command(L"deadline 0 0 0");
    command(L"alerts 1 0 70");
    command(L"state 3 0 0 3 60 1 0 0 1");
    deliverReminder(SHORT_BREAK, 1);
    assert(hitCard(60, 125) == TRAIL && hitCard(160, 125) == EXTEND && hitCard(250, 125) == OPEN_PANEL &&
           hitCard(345, 125) == ACK);
    RECT r, cover, intersection;
    assert(GetWindowRect(reminder.window, &r));
    SetWindowPos(panel, HWND_TOP, r.left, r.top, 290, 130, SWP_SHOWWINDOW | SWP_NOACTIVATE);
    avoidPanel();
    assert(GetWindowRect(panel, &cover) && GetWindowRect(reminder.window, &r));
    assert(!IntersectRect(&intersection, &cover, &r));
    ShowWindow(panel, SW_HIDE);
    reminder.repeatAt = 100;
    repeatOnce(99);
    assert(reminder.repeatAt == 100);
    command(L"state 3 0 0 3 179 1 0 0 1");
    assert(reminder.shown == MORE_BREAK && !reminder.repeatAt);
    command(L"state 0 0 0 3 0 1");
    deliverReminder(BREAK_OVER, 0);
    assert(hitCard(60, 125) == NEXT && hitCard(160, 125) == SNOOZE);
    wide = TRUE;
    assert(hitCard(60, 125) == OPEN_PANEL && hitCard(160, 125) == ACK);
    wide = FALSE;
    reminder.repeatAt = 101;
    repeatOnce(101);
    assert(!reminder.repeatAt);
    dismissCard();
    DestroyWindow(reminder.window);
    reminder.window = NULL;
    puts("OK: native deadline, cancellation, long break, duplicate signals, silent, fullscreen deferral");
}
static int pageCount, readError;
static wchar_t lines[2048];
static void collectDiary(LPCWSTR s) {
    if (!wcscmp(s, L"diary begin")) {
        lines[0] = 0;
        pageCount = readError = 0;
    }
    if (!wcscmp(s, L"diary error"))
        readError++;
    if (!wcsncmp(s, L"pages ", 6)) {
        pageCount++;
        if (wcslen(lines) + wcslen(s + 6) < 2048)
            wcscat(lines, s + 6);
    }
}
static void forestTest(void) {
    makePark();
    assert(park.hwnd && (GetWindowLongPtrW(park.hwnd, GWL_EXSTYLE) & WS_EX_TRANSPARENT));
    // A right click on the secondary display must not recruit the primary guest.
    // Guest 2 has a nearer top-left corner, but guest 3 has the nearer centre.
    selected = 1;
    int x[] = {70, -700, -590, -560}, sizes[] = {180, 180, 306, 108};
    for (int i = 0; i < 4; i++) {
        family[i].stage = family[i].parts = 3;
        family[i].x = x[i];
        family[i].y = 90;
        family[i].art.size = sizes[i];
        family[i].art.scarf = i;
    }
    assert(focusMonitor() == simulated(0));
    startOnScreen(WALK, buddyScreen(&family[selected]));
    RECT r;
    assert(park.guestCount == 2 && park.game.guest[0].scarf == 1 && park.game.guest[1].scarf == 3);
    assert(friends.leader == 1 && friends.partner == 3);
    assert(onStage == 14 && IsWindowVisible(park.hwnd) && GetWindowRect(park.hwnd, &r));
    assert(r.right <= 0 && r.bottom == fake[1].rcWork.bottom);
    command(L"park 2 0 0");
    assert(park.monitor == simulated(1) && park.game.mode == WALK);
    command(L"activity 2");
    assert(park.monitor == simulated(1) && park.game.mode == 2);
    endMatch();
    assert(!onStage && !IsWindowVisible(park.hwnd));
    assert(friends.visits[1][3] == 0);
    command(L"park 3 1 0");
    startOnScreen(WALK, simulated(1));
    park.game.age = WALK_END;
    endMatch();
    int a, b;
    assert(regulars(&a, &b) == 1 && a == 1 && b == 3);
    forgetResident(3);
    assert(regulars(&a, &b) == 0);
    command(L"park 0 1 0");
    assert(park.animated && IsWindowVisible(park.hwnd));
    command(L"wander 1");
    autoWalkPulse();
    assert(!park.game.mode && park.nextWalk > GetTickCount64());
    park.nextWalk = 0;
    autoWalkPulse();
    assert(park.autoStarted && !park.animated && park.game.mode == WALK && park.guestCount == 1);
    command(L"wander 0");
    assert(!park.game.mode && !onStage && park.animated);
    command(L"activity 5");
    command(L"state 1 0 0 0 900 1");
    assert(!park.game.mode && !onStage && !park.animated && IsWindowVisible(park.hwnd));
    command(L"state 2 0 0 0 900 1");
    assert(!park.animated);
    command(L"state 0 0 0 0 0 1");
    assert(park.animated);
    foreground = CreateWindowW(L"STATIC", L"full", WS_POPUP, 0, 0, 840, 600, 0, 0, instance, NULL);
    scenePulse(0);
    assert(!park.animated && !IsWindowVisible(park.hwnd));
    DestroyWindow(foreground);
    foreground = NULL;
    scenePulse(0);
    assert(park.animated);
    command(L"park 0 0 0");
    assert(!park.animated && !park.scene.px);
    int history = sceneRounds;
    command(L"park 3 0 0");
    command(L"lanterns");
    assert(park.previewUntil && park.animated && park.spot == 0 && sceneRounds == history);
    park.previewUntil = 1;
    scenePulse(0);
    assert(!park.previewUntil && !park.animated && !IsWindowVisible(park.hwnd) && sceneRounds == history);
    command(L"lanterns");
    command(L"state 1 0 0 3 80 1");
    assert(!park.previewUntil && !park.animated);
    command(L"lanterns");
    assert(!park.previewUntil);
    command(L"state 3 0 0 3 30 1");
    command(L"activity 5");
    command(L"state 0 0 0 3 0 1");
    assert(park.game.mode == WALK);
    command(L"activity 0");
    assert(tourLightAt(4999) == 1 && tourLightAt(5000) == 2 && tourLightAt(9999) == 2 &&
           tourLightAt(10000) == 3);
    command(L"park 1 1 0");
    command(L"growth 2");
    command(L"growth 7");
    command(L"growth 31");
    command(L"season 3 4");
    command(L"season 9 0");
    assert(park.season == 3 && park.holiday == 4);
    command(L"sight 1 7");
    assert(!park.tour);
    for (int i = 0; i < 8; i++) {
        wchar_t choice[] = L"sight 0 0";
        choice[6] += i <= 3 ? i : 0;
        choice[8] += i <= 3 ? 0 : i - 3;
        command(choice);
        assert(park.animated && park.tour == 3 && park.tourSeason == (i <= 3 ? i : 0) &&
               park.tourHoliday == (i <= 3 ? 0 : i - 3));
        command(L"tour stop");
        assert(!park.tour && park.season == 3 && park.holiday == 4 && park.growth == 2 && park.theme == 1 &&
               park.spot == 1);
    }
    command(L"season 0 0");
    command(L"tour -1");
    command(L"tour 6");
    assert(park.growth == 2 && !park.tour);
    command(L"tour 5");
    assert(park.tour == 6 && park.animated && park.theme == 1 && park.spot == 1 && park.tourLight == 1);
    park.previewUntil = GetTickCount64() + 9000;
    scenePulse(0);
    assert(park.tourLight == 2);
    park.previewUntil = GetTickCount64() + 4000;
    scenePulse(0);
    assert(park.tourLight == 3);
    park.previewUntil = 1;
    scenePulse(0);
    assert(!park.tour && !park.previewUntil && park.animated && park.theme == 1 && park.spot == 1 &&
           park.growth == 2);
    command(L"tour 0");
    command(L"tour stop");
    // v0.16 weather: validated messages, a live climate, an isolated preview and every way out.
    command(L"climate 2 50 0");
    assert(park.sky.target == WX_STORM && park.wxMoon == 51 && !park.sky.calm && villageSky == WX_STORM);
    command(L"climate 7 50 0");
    command(L"climate 1 100 0");
    command(L"climate 1 5 2");
    command(L"climate 1 5");
    assert(park.sky.target == WX_STORM && park.wxMoon == 51 && villageSky == WX_STORM);
    command(L"park 3 1 0");
    {
        int theme = park.theme, spot = park.spot, growth = park.growth, season = park.season;
        int holiday = park.holiday, rounds = sceneRounds;
        command(L"wxsight 1");
        assert(park.wxTour == 2 && park.previewUntil && park.animated && !park.tour);
        scenePulse(0);
        assert(park.peek.ready && park.sky.target == WX_STORM);
        command(L"wxsight stop");
        assert(!park.wxTour && !park.previewUntil && park.theme == theme && park.spot == spot &&
               park.growth == growth && park.season == season && park.holiday == holiday &&
               sceneRounds == rounds && park.sky.target == WX_STORM);
        command(L"wxsight 0");
        assert(park.wxTour == 1);
        park.previewUntil = 1;
        scenePulse(0);
        assert(!park.wxTour && !park.previewUntil);
        command(L"wxsight 3");
        command(L"sight 1 0");
        assert(!park.wxTour && park.tour && park.tourSeason == 1);
        command(L"tour stop");
        command(L"wxsight 4");
        command(L"tour 2");
        assert(!park.wxTour && park.tour == 3);
        command(L"tour stop");
        command(L"wxsight 2");
        command(L"state 1 0 0 3 80 1");
        assert(!park.wxTour && !park.previewUntil);
        command(L"wxsight 2");
        assert(!park.wxTour);
        command(L"state 0 0 0 3 0 1");
        command(L"wxsight 9");
        command(L"wxsight 12");
        command(L"wxsight");
        assert(!park.wxTour && !park.previewUntil);
        // Reduced motion: a still village without a frame timer; previews still play.
        command(L"climate 1 50 1");
        assert(park.sky.calm && !park.animated);
        command(L"wxsight 1");
        assert(park.wxTour == 2 && park.animated);
        command(L"wxsight stop");
        assert(!park.animated);
        command(L"climate 1 50 0");
        assert(!park.sky.calm && park.animated);
        assert(park.theme == theme && park.spot == spot && park.growth == growth);
    }
    command(L"park 1 1 0");
    assert(!park.tour && park.theme == 1 && park.animated);
    command(L"tour 5");
    command(L"state 1 0 0 3 80 1");
    assert(!park.tour && !park.animated && !park.previewUntil);
    command(L"tour 5");
    assert(!park.tour);
    command(L"state 0 0 0 3 0 1");
    command(L"tour 3");
    locked = TRUE;
    scenePulse(0);
    assert(!park.tour && !IsWindowVisible(park.hwnd));
    locked = FALSE;
    command(L"tour 4");
    command(L"activity 1");
    assert(!park.tour && park.game.mode == 1 && park.growth == 2);
    command(L"activity 0");
    command(L"tour 3");
    command(L"recap 8");
    assert(!park.tour && recap.count == 1);
    command(L"tour 5");
    assert(park.tour && !recap.count);
    command(L"tour stop");
    command(L"scene 0 0 0 100 1");
    command(L"tour 1");
    assert(park.tour == 2 && !sceneLights);
    command(L"tour stop");
    command(L"growth 0");
    puts("OK: growth, sun cycle, preview, restoration, focus, lock, play, lights off and calendar");
    // Calendar playback is independent from the user's current grove.
    command(L"park 1 0 0");
    command(L"scene 0 1 3 100 1");
    command(L"recap 0");
    command(L"recap 12345678");
    command(L"recap 59");
    assert(!recap.count && !park.animated);
    command(L"recap 248");
    assert(recap.count == 3 && !recap.index && park.animated && IsWindowVisible(park.hwnd));
    assert(park.theme == 1 && !park.spot && sceneRounds == 3);
    recapStep(recap.start + 5999);
    assert(!recap.index);
    recapStep(recap.start + 6000);
    assert(recap.index == 1 && recap.days[1] == 4);
    recapStep(recap.start + 17999);
    assert(recap.index == 2 && recap.days[2] == 8);
    recapStep(recap.start + 18000);
    scenePulse(1);
    assert(!recap.count && !park.animated && !IsWindowVisible(park.hwnd));
    command(L"park 0 1 0");
    command(L"recap 8");
    command(L"recap stop");
    assert(!recap.count && park.animated && park.theme == 0 && park.spot == 1 && sceneRounds == 3);
    command(L"recap 2");
    command(L"state 1 0 0 3 80 1");
    assert(!recap.count && !park.animated);
    command(L"recap 8");
    assert(!recap.count);
    command(L"state 0 0 0 3 0 1");
    command(L"recap 1");
    locked = TRUE;
    scenePulse(0);
    assert(!recap.count && !park.animated && !IsWindowVisible(park.hwnd));
    locked = FALSE;
    command(L"recap 1");
    command(L"activity 5");
    assert(!recap.count && park.game.mode == WALK);
    command(L"activity 0");
    command(L"park 0 0 0");
    puts("OK: daily and weekly playback, day boundaries, input, cancel, focus, lock, restore, walk");
    // Use a dedicated throwaway file, never the live profile.
    wchar_t dir[MAX_PATH], tmp[MAX_PATH];
    assert(GetTempPathW(MAX_PATH, dir) && GetTempFileNameW(dir, L"snp", 0, tmp));
    wcscpy(friends.file, tmp);
    wchar_t scratch[MAX_PATH];
    assert(GetTempFileNameW(dir, L"d14", 0, scratch));
    wcscpy(diaryPath, scratch);
    replayDiary(collectDiary);
    assert(!pageCount && !readError);
    friends.visits[0][1] = 2;
    saveVisits(0, 1);
    loadPeople();
    assert(!wcscmp(neighbors.people[0].name, L"小雪") && bondCount(0, 1) == 2);
    assert(!setProfile(L"0 9 0 bad") && !setProfile(L"0 2 1 A|B") && !setProfile(L"0 2 1 012345678"));
    assert(setProfile(L"0 1 0 雪 团") && setProfile(L"1 0 2 小松"));
    assert(setProfile(L"2 0 1 Blue") && setProfile(L"3 1 1 阿冬"));
    command(L"meet 9 0 1 0");
    command(L"meet 1 0 0 0");
    command(L"meet 1 0 3 2");
    assert(!neighbors.current.kind);
    family[0].held = 1;
    command(L"meet 2 0 1 0");
    assert(!neighbors.current.kind && !onStage);
    family[0].held = 0;
    command(L"meet 2 0 1 0");
    assert(neighbors.current.kind == EXCHANGE && park.animated && onStage == 3);
    meetingStep(neighbors.start + 11999);
    assert(neighbors.current.kind == EXCHANGE && bondCount(1, 0) == 2);
    meetingStep(neighbors.start + 12000);
    meetingStep(neighbors.start + 13000);
    assert(!neighbors.current.kind && !onStage && bondCount(1, 0) == 3);
    replayDiary(collectDiary);
    assert(!readError && pageCount == 1 && wcsstr(lines, L"|2|0|3|0.0|雪 团|1|1.0|小松|0"));
    assert(wcschr(lines, L'\n') == wcsrchr(lines, L'\n'));
    ULONGLONG cooldown = neighbors.next;
    command(L"social 1");
    scheduleMeeting(cooldown - 1, 15);
    assert(!neighbors.current.kind && neighbors.next == cooldown);
    command(L"social 0");
    scenePulse(1);
    assert(!park.animated && !IsWindowVisible(park.hwnd));
    command(L"meet 3 0 1 0");
    command(L"meet stop");
    command(L"meet 1 0 3 1");
    assert(!onStage && neighbors.demo && neighbors.current.kind == DROP_IN);
    meetingStep(neighbors.start + 12000);
    assert(bondCount(0, 3) == 0 && bondCount(1, 0) == 3);
    assert(neighbors.next == cooldown);
    command(L"meet 3 1 0 0");
    panelProc(panel, WM_POWERBROADCAST, PBT_APMSUSPEND, 0);
    meetingStep(neighbors.start + 45000);
    panelProc(panel, WM_POWERBROADCAST, PBT_APMRESUMEAUTOMATIC, 0);
    assert(!neighbors.current.kind && !onStage && bondCount(1, 0) == 3);
    command(L"meet 1 0 1 0");
    startOnScreen(WALK, simulated(1));
    assert(park.game.mode == WALK && !neighbors.current.kind && onStage == 14);
    endMatch();
    assert(!onStage && bondCount(0, 1) == 3);
    puts("OK: meeting visibility, held, cooldown, suspend, resume, handover to forest");
    command(L"meet 3 1 0 0");
    command(L"state 1 0 0 3 80 1");
    assert(!neighbors.current.kind && !park.animated && bondCount(0, 1) == 3);
    command(L"meet 2 0 1 0");
    assert(!neighbors.current.kind);
    command(L"state 0 0 0 3 0 1");
    command(L"meet 3 0 1 0");
    locked = TRUE;
    scenePulse(0);
    locked = FALSE;
    assert(!neighbors.current.kind && !park.animated);
    command(L"park 2 1 0");
    command(L"meet 1 0 1 0");
    command(L"tour 5");
    assert(!neighbors.current.kind && park.tour == 6 && bondCount(0, 1) == 3);
    command(L"tour stop");
    assert(park.theme == 2 && park.spot == 1);
    command(L"park 0 0 0");
    command(L"social 1");
    scheduleMeeting(neighbors.next, 4);
    assert(!neighbors.current.kind);
    scheduleMeeting(neighbors.next, 15);
    assert(neighbors.current.kind == EXCHANGE && neighbors.automatic && neighbors.current.slot[0] == 0 &&
           neighbors.current.slot[1] == 1);
    command(L"social 0");
    assert(!neighbors.current.kind && !neighbors.enabled && !park.animated);
    memset(neighbors.people, 0, sizeof neighbors.people);
    memset(neighbors.outings, 0, sizeof neighbors.outings);
    loadPeople();
    assert(!wcscmp(neighbors.people[0].name, L"雪 团") && neighbors.people[1].shift == 2 &&
           bondCount(0, 1) == 3);
    command(L"park 2 1 0");
    command(L"meet 1 0 1 0");
    assert(neighbors.current.kind && !park.dirty);
    forgetResident(0);
    assert(!neighbors.current.kind && park.dirty);
    scenePulse(0);
    assert(!park.dirty && park.theme == 2);
    command(L"park 0 0 0");
    loadPeople();
    assert(!wcscmp(neighbors.people[0].name, L"小雪") && bondCount(0, 1) == 0 &&
           !wcscmp(neighbors.people[1].name, L"小松"));
    replayDiary(collectDiary);
    assert(pageCount == 1 && !readError && wcschr(lines, L'\n') == wcsrchr(lines, L'\n'));
    assert(generation[0] == 1 && generation[1] == 0);
    assert(setProfile(L"0 0 2 新雪"));
    assert(beginMeeting(DROP_IN, 1, 0, 0, 1));
    meetingStep(neighbors.start + MEETING_MS);
    scenePulse(1);
    friends.leader = 0;
    friends.partner = 1;
    visitTogether();
    replayDiary(collectDiary);
    assert(wcsstr(lines, L"|1|1|1|1.0|小松|0|0.1|新雪|0"));
    assert(wcsstr(lines, L"|4|0|2|0.1|新雪|0|1.0|小松|0"));
    assert(wcsstr(lines, L"|0.0|雪 团|1|1.0|小松|0"));
    FILE *log = _wfopen(diaryPath, L"ab");
    assert(log);
    fputs("\xff\n", log);
    for (int i = 0; i < 420; i++)
        fputs("v1|2026-12-19|12:00:00|1|0|1|0.1|A|1|1.0|B|2\n", log);
    fclose(log);
    replayDiary(collectDiary);
    assert(readError == 1 && pageCount >= 3);
    assert(DeleteFileW(diaryPath));
    diaryPath[0] = 0;
    puts("OK: native diary, Chinese names, snapshot after rebuild, once, automatic, walk, chunked replay, "
         "damaged row");
    assert(DeleteFileW(tmp));
    friends.file[0] = 0;
    puts("OK: profiles, migration, all meetings, exactly once, stop, demo, lock, focus, tour, schedules, "
         "restart, removal");
    DestroyWindow(park.hwnd);
    puts("OK: nearest centre, same monitor, activity switch, automatic walk, focus, pause, fullscreen");
}
int main(void) {
    instance = GetModuleHandleW(0);
    WNDCLASSW wc = {
        .lpfnWndProc = layerProc, .hInstance = instance, .lpszClassName = L"SnowPause.Weather.01"};
    assert(RegisterClassW(&wc));
    wc.lpszClassName = L"SnowPause.Margin.01";
    assert(RegisterClassW(&wc));
    panel = CreateWindowW(L"STATIC", L"test", WS_POPUP, 10, 10, 16, 16, 0, 0, instance, NULL);
    assert(panel);
    displayReady = TRUE;
    focus = simulated(1);
    schedule();
    assert(displayCount == 1 && displays[0].monitor == simulated(0));
    command(L"monitors 1");
    assert(displayCount == 1 && displays[0].monitor == focus);
    focus = simulated(0);
    schedule();
    assert(displays[0].monitor == focus);
    command(L"monitors 2");
    assert(displayCount == 2);
    command(L"state 1 5500 4 2 8 1");
    for (int i = 0; i < 2; i++) {
        Display *d = &displays[i];
        RECT actual;
        assert(IsWindowVisible(d->layer) && GetWindowRect(d->layer, &actual));
        assert(EqualRect(&actual, &fake[i].rcWork));
        assert(d->field.pixels && d->field.scale == (i ? 1.5f : 1.f));
        assert(GetWindowLongW(d->layer, GWL_EXSTYLE) & WS_EX_TRANSPARENT);
        printf("Layer %d (%ld,%ld) %dx%d %.0f%%\n", i, actual.left, actual.top, d->field.width,
               d->field.height, d->field.scale * 100);
    }
    assert(displays[0].field.pixels != displays[1].field.pixels);
    command(L"state 1 6600 4 1 6 1");
    assert(displays[0].field.height == 86 && displays[1].field.height == 129);
    assert(displays[1].work.top == 491);
    foreground = CreateWindowW(L"STATIC", L"full", WS_POPUP, 0, 0, 840, 600, 0, 0, instance, NULL);
    refresh();
    assert(!IsWindowVisible(displays[0].layer) && IsWindowVisible(displays[1].layer));
    DestroyWindow(foreground);
    foreground = NULL;
    refresh();
    assert(IsWindowVisible(displays[0].layer));
    command(L"state 0 0 0 0 0 1");
    assert(!displays[0].field.pixels && !displays[1].field.pixels);
    alarmTest();
    forestTest();
    connected = 1;
    closeDisplays();
    schedule();
    assert(displayCount == 1 && displays[0].monitor == simulated(0));
    closeDisplays();
    DestroyWindow(panel);
    puts("OK: primary / follow / all, negative origin, mixed scale, per-screen fullscreen, disconnect");
    return 0;
}
