// SnowPause 0.15.0 — Windows x64, native tray and transparent snow layer.
// The clock, sound, writing canvas and settings live in local SnowPause.html.
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <dwmapi.h>
#include <wtsapi32.h>
#include <stdio.h>
#include <wchar.h>
#include "WebView2.h"
#include "weather.h"

#define TRAY (WM_APP + 2)
#define DRAG (WM_APP + 3)
#define PANELSHOW (WM_APP + 4)
#define WEBFAIL (WM_APP + 5)
#define HEARTBEAT 30
#define FRAME 31
static HINSTANCE instance;
static HWND panel;
// Two narrow surfaces keep the middle of a maximized document entirely clear.
typedef struct {
    HWND hwnd;
    HDC dc;
    HBITMAP bmp;
    HGDIOBJ old;
    Weather field;
} Margin;

static struct {
    int phase, mode, style, contrast;
    float level;
} snow;
static NOTIFYICONDATAW tray;
static RECT beforeWriting;
static BOOL hinted;
static UINT restartMsg;
static BOOL hasTray, wide, locked, quitting, loaded;
static int remaining;

static ICoreWebView2Controller *control;
static ICoreWebView2 *web;
static wchar_t url[8192];
static EventRegistrationToken recvToken, navToken;
static const wchar_t *title = L"雪间 · SnowPause";

#include "monitors.h"
static void syncBounds(void) {
    if (control) {
        RECT r;
        GetClientRect(panel, &r);
        ICoreWebView2Controller_put_Bounds(control, r);
        ICoreWebView2Controller_NotifyParentWindowPositionChanged(control);
    }
}
static void resizePanel(BOOL initial) {
    RECT r;
    GetWindowRect(panel, &r);
    UINT dpi = GetDpiForWindow(panel);
    if (!dpi)
        dpi = 96;
    MONITORINFO info = {0};
    info.cbSize = sizeof(info);
    GetMonitorInfoW(MonitorFromWindow(panel, MONITOR_DEFAULTTONEAREST), &info);
    RECT a = info.rcWork;
    int width = min(a.right - a.left, MulDiv(wide ? 780 : 420, dpi, 96));
    int height = min(a.bottom - a.top, MulDiv(wide ? 759 : 556, dpi, 96));
    int x = initial ? a.right - width - 20 : (r.left + r.right - width) / 2;
    int y = initial ? a.bottom - height - 18 : (r.top + r.bottom - height) / 2;
    x = max(a.left, min(x, a.right - width));
    y = max(a.top, min(y, a.bottom - height));
    SetWindowPos(panel, NULL, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
    syncBounds();
}
static void avoidPanel(void);
static void showPanel(BOOL on) {
    if (!on && !hasTray) {
        ShowWindow(panel, SW_MINIMIZE);
        return;
    }
    if (control)
        ICoreWebView2Controller_put_IsVisible(control, on);
    ShowWindow(panel, on ? SW_RESTORE : SW_HIDE);
    if (on) {
        avoidPanel();
        SetForegroundWindow(panel);
        syncBounds();
        if (control)
            ICoreWebView2Controller_MoveFocus(control, COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
    }
}
static void post(LPCWSTR msg) {
    if (web && loaded)
        ICoreWebView2_PostWebMessageAsString(web, msg);
}
#include "scene.h"
#include "buddy.h"
#include "outing.h"
static void trayIcon(BOOL init) {
    tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    LPCWSTR labels[] = {L"准备专注", L"专注中", L"暂停", L"休息", L"休息结束"};
    if (!snow.phase)
        lstrcpyW(tray.szTip, title);
    else
        swprintf(tray.szTip, 128, L"雪间 · %ls  %02d:%02d", labels[snow.phase], remaining / 60,
                 remaining % 60);
    if (init)
        hasTray = Shell_NotifyIconW(NIM_ADD, &tray);
    else if (hasTray)
        Shell_NotifyIconW(NIM_MODIFY, &tray);
}
static void inform(LPCWSTR msg) {
    if (!hasTray || locked || inFullScreen())
        return;
    tray.uFlags = NIF_INFO;
    tray.dwInfoFlags = NIIF_INFO | NIIF_NOSOUND;
    lstrcpyW(tray.szInfoTitle, title);
    lstrcpynW(tray.szInfo, msg, 256);
    Shell_NotifyIconW(NIM_MODIFY, &tray);
}
#include "reminder.h"
static void menu(void) {
    POINT p;
    GetCursorPos(&p);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"打开雪间");
    AppendMenuW(m, MF_STRING, 2,
                !snow.phase       ? L"开始专注"
                : snow.phase == 1 ? L"暂停专注"
                : snow.phase == 2 ? L"继续专注"
                                  : L"结束休息");
    if (snow.phase)
        AppendMenuW(m, MF_STRING, 3, L"结束本轮");
    if (!snow.phase && !wide)
        AppendMenuW(m, MF_STRING, 6, L"试玩 15 秒");
    AppendMenuW(m, MF_STRING, 4, snow.mode == 3 ? L"显示雪景" : L"隐藏雪景");
    AppendMenuW(m, MF_STRING, 7, L"堆雪人…");
    AppendMenuW(m, MF_STRING, 15, L"雪人生活…");
    AppendMenuW(m, MF_STRING, 18, L"村庄四季与节日…");
    AppendMenuW(m, MF_STRING, 17, L"村庄日记…");
    if (neighbors.current.kind)
        AppendMenuW(m, MF_STRING, 16, L"结束相约");
    AppendMenuW(m, MF_STRING, 12, L"雪人乐园…");
    if (!snow.phase || snow.phase == 3)
        AppendMenuW(m, MF_STRING, 14, L"开始森林漫游");
    if (park.game.mode)
        AppendMenuW(m, MF_STRING, 13, L"结束玩雪");
    AppendMenuW(m, MF_STRING, 8, tucked ? L"显示全部雪人" : L"收起全部雪人");
    AppendMenuW(m, MF_STRING, 9, L"冬日收藏…");
    AppendMenuW(m, MF_STRING, 10, L"专注日历…");
    AppendMenuW(m, MF_STRING, 11, L"布置冬景…");
    AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    AppendMenuW(m, MF_STRING, 5, L"退出");
    SetForegroundWindow(panel);
    int id = TrackPopupMenu(m, TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, panel, NULL);
    DestroyMenu(m);
    PostMessageW(panel, WM_NULL, 0, 0);
    if (id == 1)
        showPanel(TRUE);
    if (id == 2)
        post(L"toggle");
    if (id == 3)
        post(L"stop");
    if (id == 4)
        post(L"hideSnow");
    if (id == 6)
        post(L"demo");
    if (id == 7) {
        showPanel(TRUE);
        post(L"sculpt");
    }
    if (id == 8)
        buddyAction(10, 0);
    if (id == 15) {
        showPanel(TRUE);
        post(L"people");
    }
    if (id == 18) {
        showPanel(TRUE);
        post(L"seasons");
    }
    if (id == 17) {
        showPanel(TRUE);
        post(L"journal");
    }
    if (id == 16)
        peopleCommand(L"meet stop");
    if (id == 9) {
        showPanel(TRUE);
        post(L"winter");
    }
    if (id == 10 || id == 11) {
        showPanel(TRUE);
        post(id == 10 ? L"calendar" : L"scene");
    }
    if (id == 12) {
        showPanel(TRUE);
        post(L"park");
    }
    if (id == 14) {
        startMatch(WALK);
        showPanel(TRUE);
        post(L"park");
    }
    if (id == 13)
        endMatch();
    if (id == 5)
        PostMessageW(panel, WM_CLOSE, 0, 0);
}
static void command(LPCWSTR msg) {
    if (peopleCommand(msg) || reminderCommand(msg))
        return;
    if (!wcsncmp(msg, L"recap ", 6)) {
        if (!wcscmp(msg + 6, L"stop")) {
            if (recap.count) {
                endRecap();
                scenePulse(1);
            }
        } else
            beginRecap(msg + 6);
        return;
    }
    if (!wcscmp(msg, L"tour stop")) {
        if (park.tour) {
            endPreview();
            scenePulse(1);
        }
        return;
    }
    if (!wcscmp(msg, L"wxsight stop")) {
        if (park.wxTour) {
            endPreview();
            scenePulse(1);
        }
        return;
    }
    if (!wcsncmp(msg, L"wxsight ", 8)) {
        if (msg[8] >= L'0' && msg[8] < L'0' + WX_KINDS && !msg[9])
            startWeather(msg[8] - L'0');
        else
            post(L"wxsight -1");
        return;
    }
    {
        // climate <kind 0-4> <moon 0-99> <reduced motion 0/1>, sent only when one changes.
        int kind, moon, calm;
        if (swscanf(msg, L"climate %d %d %d", &kind, &moon, &calm) == 3) {
            if (kind < 0 || kind >= WX_KINDS || moon < 0 || moon > 99 || (calm != 0 && calm != 1))
                return;
            park.sky.target = kind;
            villageSky = kind;
            if (park.wxMoon != moon + 1) {
                park.wxMoon = moon + 1;
                park.dirty = 1;
            }
            park.sky.calm = calm;
            scenePulse(1);
            return;
        }
    }
    if (!wcsncmp(msg, L"tour ", 5)) {
        if (msg[5] >= L'0' && msg[5] <= L'0' + GROWTH_MAX && !msg[6])
            startTour(msg[5] - L'0', park.season, park.holiday);
        else
            post(L"tour -1");
        return;
    }
    if (!wcsncmp(msg, L"season ", 7) || !wcsncmp(msg, L"sight ", 6)) {
        int preview = msg[1] == L'i';
        LPCWSTR p = msg + (preview ? 6 : 7);
        if (lstrlenW(p) != 3 || p[0] < '0' || p[0] > '3' || p[1] != ' ' || p[2] < '0' || p[2] > '4') {
            if (preview)
                post(L"tour -1");
            return;
        }
        if (preview)
            startTour(park.growth, p[0] - '0', p[2] - '0');
        else {
            park.season = p[0] - '0';
            park.holiday = p[2] - '0';
            scenePulse(1);
        }
        return;
    }
    if (!wcsncmp(msg, L"growth ", 7)) {
        if (msg[7] >= L'0' && msg[7] <= L'0' + GROWTH_MAX && !msg[8]) {
            park.growth = msg[7] - L'0';
            scenePulse(1);
        }
        return;
    }
    if (!wcscmp(msg, L"lanterns")) {
        if (park.theme == 3 && !park.game.mode && sceneLights && playAllowed()) {
            endRecap();
            endPreview();
            park.previewUntil = GetTickCount64() + 10000;
            scenePulse(1);
        }
        return;
    }
    int theme, spot, autoRest, action;
    if (swscanf(msg, L"wander %d", &action) == 1) {
        if (!!action != park.autoWalk) {
            park.autoWalk = !!action;
            park.nextWalk = GetTickCount64() + 30000;
            if (!park.autoWalk && park.autoStarted)
                endMatch();
        }
        return;
    }
    if (swscanf(msg, L"trail %d", &action) == 1) {
        matchFrame();
        if (assist(&park.game, action))
            matchReport(1);
        return;
    }
    if (swscanf(msg, L"park %d %d %d", &theme, &spot, &autoRest) == 3) {
        if (theme < 0 || theme > 3 || spot < 0 || spot > 2)
            return;
        park.theme = theme;
        park.spot = spot;
        park.autoRest = !!autoRest;
        scenePulse(1);
        return;
    }
    if (swscanf(msg, L"activity %d", &action) == 1) {
        if (action == 0)
            endMatch();
        else if (action == 5)
            startMatch(WALK);
        else if (action == 4) {
            matchFrame();
            if (join7(&park.game))
                matchReport(1);
        } else if (action >= 1 && action <= 3)
            startMatch(action);
        return;
    }
    int mode;
    if (swscanf(msg, L"monitors %d", &mode) == 1) {
        if (mode >= 0 && mode <= 2 && mode != screenMode) {
            endMatch();
            screenMode = mode;
            schedule();
            scenePulse(1);
        }
        return;
    }
    int light, walk;
    if (swscanf(msg, L"ambient %d %d", &light, &walk) == 2) {
        if (light < 1 || light > 3)
            return;
        illumination = light;
        if (!!walk != roam) {
            roam = !!walk;
            for (int i = 0; i < BUDDY_COUNT; i++)
                family[i].nextWalk = 0;
        }
        scenePulse(1);
        return;
    }
    int position, lights, rounds, zoom, motion;
    if (swscanf(msg, L"scene %d %d %d %d %d", &position, &lights, &rounds, &zoom, &motion) == 5) {
        if (position < 0 || position > 2 || rounds < 0 || rounds > 8 || zoom < 65 || zoom > 125)
            return;
        scenePosition = position;
        sceneLights = !!lights;
        sceneRounds = rounds;
        sceneZoom = zoom;
        lively = !!motion;
        scenePulse(1);
        lookAround();
        return;
    }
    int op, val;
    if (swscanf(msg, L"sculpt %d %d", &op, &val) == 2) {
        if (op >= 1 && op <= 12 && val >= -10 && val <= 10)
            buddyAction(op, val);
        return;
    }
    int ph, lev, sty, zone, left, contrast = 1, demo = 0, snooze = 0, canAdd = 1;
    if (swscanf(msg, L"state %d %d %d %d %d %d %d %d %d", &ph, &lev, &sty, &zone, &left, &contrast, &demo,
                &snooze, &canAdd) >= 5) {
        if (contrast < 0 || contrast > 2 || ph < 0 || ph > 4 || lev < 0 || lev > 10000 || sty < 0 ||
            sty > 4 || zone < 0 || zone > 3 || left < 0 || left > 7200)
            return;
        int prev = snow.phase, oldMode = snow.mode, seconds = remaining;
        reminder.demo = !!demo;
        reminder.canAdd = !!canAdd;
        if (ph == 1 && prev != 1 && prev != 2)
            resetWeather();
        snow.contrast = contrast;
        snow.phase = ph;
        snow.level = lev * .0001f;
        snow.style = sty;
        snow.mode = zone;
        remaining = left;
        refreshCard(prev, seconds);
        if (ph != prev) {
            // A short rest can end before the 32.8 s outing. Let it finish while idle.
            if (!(prev == 3 && ph == 0 && park.game.mode == WALK))
                endMatch();
            park.nextWalk = GetTickCount64() + 30000;
            scenePulse(1);
            if (ph == 3 && !snooze && park.autoRest && !tucked && playAllowed())
                startMatch(1 + (park.which++ % 3));
        }
        if (ph != prev || oldMode != zone || !lev)
            schedule();
        trayIcon(FALSE);
    } else if (!wcscmp(msg, L"ready")) {
        loaded = TRUE;
        replayDiary(post);
        friendReport();
        buddyStatus();
        KillTimer(panel, 41);
    } else if (!wcscmp(msg, L"drag"))
        PostMessageW(panel, DRAG, 0, 0);
    else if (!wcscmp(msg, L"exit"))
        PostMessageW(panel, WM_CLOSE, 0, 0);
    else if (!wcscmp(msg, L"hide")) {
        showPanel(FALSE);
        if (hasTray && !hinted) {
            hinted = TRUE;
            inform(L"已收起到任务栏。点击右下角的向上箭头找到雪花，或再次打开雪间。");
        }
    } else if (!wcscmp(msg, L"show"))
        showPanel(TRUE);
    else if (!wcscmp(msg, L"wide") || !wcscmp(msg, L"normal")) {
        BOOL next = !wcscmp(msg, L"wide");
        if (wide != next) {
            if (next)
                GetWindowRect(panel, &beforeWriting);
            wide = next;
            if (reminder.shown)
                InvalidateRect(reminder.window, NULL, FALSE);
            if (wide)
                endMatch();
            if (!wide && MonitorFromRect(&beforeWriting, MONITOR_DEFAULTTONULL)) {
                SetWindowPos(panel, NULL, beforeWriting.left, beforeWriting.top,
                             beforeWriting.right - beforeWriting.left,
                             beforeWriting.bottom - beforeWriting.top, SWP_NOZORDER | SWP_NOACTIVATE);
            }
            resizePanel(FALSE);
            redrawFamily();
            scenePulse(1);
        }
    }
}
// All callbacks have static process lifetime and run on the UI apartment.
#define CALLBACK_OBJECT(Name, Type)                                                                          \
    static HRESULT STDMETHODCALLTYPE Name##Query(Type *self, REFIID id, void **out) {                        \
        if (!out)                                                                                            \
            return E_POINTER;                                                                                \
        *out = NULL;                                                                                         \
        if (IsEqualIID(id, &IID_IUnknown) || IsEqualIID(id, &IID_##Type)) {                                  \
            *out = self;                                                                                     \
            return S_OK;                                                                                     \
        }                                                                                                    \
        return E_NOINTERFACE;                                                                                \
    }                                                                                                        \
    static ULONG STDMETHODCALLTYPE Name##Ref(Type *self) { return 2; }                                       \
    static ULONG STDMETHODCALLTYPE Name##Release(Type *self) { return 1; }                                   \
    static Type##Vtbl Name##Vtable = {Name##Query, Name##Ref, Name##Release, Name##Invoke};                  \
    static Type Name = {&Name##Vtable}

static HRESULT STDMETHODCALLTYPE msgInvoke(ICoreWebView2WebMessageReceivedEventHandler *self,
                                           ICoreWebView2 *sender,
                                           ICoreWebView2WebMessageReceivedEventArgs *args) {
    LPWSTR s = NULL;
    if (SUCCEEDED(ICoreWebView2WebMessageReceivedEventArgs_TryGetWebMessageAsString(args, &s)) && s) {
        command(s);
        CoTaskMemFree(s);
    }
    return S_OK;
}
CALLBACK_OBJECT(msg, ICoreWebView2WebMessageReceivedEventHandler);
static HRESULT STDMETHODCALLTYPE navInvoke(ICoreWebView2NavigationStartingEventHandler *self,
                                           ICoreWebView2 *sender,
                                           ICoreWebView2NavigationStartingEventArgs *args) {
    LPWSTR uri = NULL;
    if (SUCCEEDED(ICoreWebView2NavigationStartingEventArgs_get_Uri(args, &uri)) && uri) {
        if (_wcsnicmp(uri, L"file:", 5) && _wcsnicmp(uri, L"data:image/png", 14) &&
            _wcsnicmp(uri, L"blob:", 5) && wcscmp(uri, L"about:blank"))
            ICoreWebView2NavigationStartingEventArgs_put_Cancel(args, TRUE);
        CoTaskMemFree(uri);
    }
    return S_OK;
}
CALLBACK_OBJECT(nav, ICoreWebView2NavigationStartingEventHandler);
static HRESULT fail(void) {
    if (!quitting)
        PostMessageW(panel, WEBFAIL, 0, 0);
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE ctlInvoke(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self,
                                           HRESULT hr, ICoreWebView2Controller *c) {
    if (quitting)
        return S_OK;
    if (FAILED(hr) || !c)
        return fail();
    control = c;
    ICoreWebView2Controller_AddRef(c);
    if (FAILED(ICoreWebView2Controller_get_CoreWebView2(c, &web)) || !web)
        return fail();
    ICoreWebView2Settings *settings = NULL;
    if (SUCCEEDED(ICoreWebView2_get_Settings(web, &settings)) && settings) {
        ICoreWebView2Settings_put_IsWebMessageEnabled(settings, TRUE);
        ICoreWebView2Settings_put_AreDefaultContextMenusEnabled(settings, TRUE);
        ICoreWebView2Settings_put_IsZoomControlEnabled(settings, FALSE);
        ICoreWebView2Settings_put_IsStatusBarEnabled(settings, FALSE);
        ICoreWebView2Settings_Release(settings);
    }
    if (FAILED(ICoreWebView2_add_WebMessageReceived(web, &msg, &recvToken)))
        return fail();
    ICoreWebView2_add_NavigationStarting(web, &nav, &navToken);
    syncBounds();
    ICoreWebView2Controller_put_IsVisible(c, TRUE);
    if (FAILED(ICoreWebView2_Navigate(web, url)))
        return fail();
    return S_OK;
}
CALLBACK_OBJECT(ctl, ICoreWebView2CreateCoreWebView2ControllerCompletedHandler);
static HRESULT STDMETHODCALLTYPE envInvoke(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self,
                                           HRESULT hr, ICoreWebView2Environment *env) {
    if (quitting)
        return S_OK;
    if (FAILED(hr) || !env || FAILED(ICoreWebView2Environment_CreateCoreWebView2Controller(env, panel, &ctl)))
        return fail();
    return S_OK;
}
CALLBACK_OBJECT(env, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler);
static LRESULT CALLBACK layerProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NCHITTEST)
        return HTTRANSPARENT;
    if (m == WM_MOUSEACTIVATE)
        return MA_NOACTIVATE;
    if (m == WM_ERASEBKGND)
        return TRUE;
    return DefWindowProcW(w, m, a, b);
}
static LRESULT CALLBACK panelProc(HWND w, UINT m, WPARAM a, LPARAM b) {
    if (restartMsg && m == restartMsg) {
        trayIcon(TRUE);
        if (!hasTray)
            showPanel(TRUE);
        return 0;
    }
    switch (m) {
    case WM_SIZE:
        avoidPanel();
        syncBounds();
        return 0;
    case WM_MOVE:
        if (control)
            ICoreWebView2Controller_NotifyParentWindowPositionChanged(control);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(a) != WA_INACTIVE && control)
            ICoreWebView2Controller_MoveFocus(control, COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
        break;
    case WM_DPICHANGED: {
        RECT *r = (RECT *)b;
        SetWindowPos(w, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
        syncBounds();
        return 0;
    }
    case WM_EXITSIZEMOVE:
        avoidPanel();
        if (displayReady && screenMode) {
            schedule();
            scenePulse(1);
        }
        break;
    case WM_DISPLAYCHANGE:
        if (displayReady) {
            endMatch();
            closeDisplays();
            schedule();
            resizePanel(FALSE);
            redrawFamily();
            scenePulse(1);
        }
        return 0;
    case WM_SETTINGCHANGE:
        if (a == SPI_SETWORKAREA && displayReady) {
            endMatch();
            closeDisplays();
            schedule();
            resizePanel(FALSE);
            redrawFamily();
            scenePulse(1);
        }
        break;
    case WM_TIMER:
        if (a == ALARM_TIMER || a == HEARTBEAT)
            checkAlarm();
        if (a == HEARTBEAT)
            repeatOnce(GetTickCount64());
        if (a == CARD_TIMER)
            dismissCard();
        if (a == HEARTBEAT && reminder.pending)
            presentCard();
        if (a == PARK_FRAME)
            matchFrame();
        if (a == FOREST_FRAME && park.animated && !park.game.mode) {
            if (neighbors.current.kind)
                scenePulse(0);
            else if (recap.count &&
                     (GetTickCount64() - recap.start >= (ULONGLONG)(recap.index + 1) * RECAP_DAY_MS ||
                      fullOn(focusMonitor())))
                scenePulse(0);
            else if (park.previewUntil && (GetTickCount64() >= park.previewUntil || fullOn(focusMonitor())))
                scenePulse(1);
            else if (!showPark()) {
                hidePark();
                KillTimer(panel, FOREST_FRAME);
                park.animated = 0;
            }
        }
        if (a == BUDDY_FRAME)
            buddyFrame();
        if (a == GAZE_FRAME)
            lookAround();
        if (a == HEARTBEAT) {
            if (syncDpi())
                redrawFamily();
            if (screenMode == 1 && snow.phase && focusMonitor() != lastFocus)
                schedule();
            scheduleMeeting(GetTickCount64(), clockHour());
            autoWalkPulse();
            buddyPulse();
            lookAround();
            scenePulse(0);
        }
        if (a == FRAME)
            refresh();
        if (a == HEARTBEAT && snow.phase && snow.phase != 2 && snow.phase != 4)
            post(L"pulse");
        if (a == 41 && !loaded)
            return fail();
        return 0;
    case WM_WTSSESSION_CHANGE:
        if (a == WTS_SESSION_LOCK) {
            locked = TRUE;
            endMatch();
            scheduleMeeting(GetTickCount64(), clockHour());
            autoWalkPulse();
            buddyPulse();
            scenePulse(1);
            post(L"suspend");
            schedule();
        }
        if (a == WTS_SESSION_UNLOCK) {
            locked = FALSE;
            presentCard();
            scheduleMeeting(GetTickCount64(), clockHour());
            autoWalkPulse();
            buddyPulse();
            scenePulse(1);
            schedule();
        }
        return 0;
    case WM_POWERBROADCAST:
        if (a == PBT_APMSUSPEND) {
            // Sleep advances GetTickCount64 even when no frame has been shown.
            peopleCommand(L"meet stop");
            post(L"suspend");
        } else if (a == PBT_APMRESUMEAUTOMATIC) {
            ULONGLONG earliest = GetTickCount64() + 30000;
            if (neighbors.next < earliest)
                neighbors.next = earliest;
        }
        return TRUE;
    case TRAY:
        if (b == WM_LBUTTONUP || b == NIN_BALLOONUSERCLICK)
            showPanel(TRUE);
        if (b == WM_RBUTTONUP)
            menu();
        return 0;
    case PANELSHOW:
        showPanel(TRUE);
        return 0;
    case DRAG:
        ReleaseCapture();
        SendMessageW(w, WM_NCLBUTTONDOWN, HTCAPTION, GetMessagePos());
        return 0;
    case WEBFAIL:
        KillTimer(w, 41);
        MessageBoxW(w,
                    L"无法打开计时面板。请确认已完整解压文件夹，并安装了 Microsoft Edge WebView2 "
                    L"运行时。可以先用浏览器打开同目录的 SnowPause.html。",
                    title, MB_OK | MB_ICONINFORMATION);
        DestroyWindow(w);
        return 0;
    case WM_CLOSE:
        DestroyWindow(w);
        return 0;
    case WM_DESTROY:
        quitting = TRUE;
        KillTimer(w, ALARM_TIMER);
        dismissCard();
        if (reminder.window)
            DestroyWindow(reminder.window);
        KillTimer(w, BUDDY_FRAME);
        KillTimer(w, GAZE_FRAME);
        KillTimer(w, PARK_FRAME);
        KillTimer(w, FOREST_FRAME);
        freePark();
        if (park.hwnd)
            DestroyWindow(park.hwnd);
        closeFamily();
        releaseScene();
        if (scenery)
            DestroyWindow(scenery);
        WTSUnRegisterSessionNotification(w);
        if (hasTray)
            Shell_NotifyIconW(NIM_DELETE, &tray);
        displayReady = FALSE;
        closeDisplays();
        if (web) {
            ICoreWebView2_remove_WebMessageReceived(web, recvToken);
            ICoreWebView2_remove_NavigationStarting(web, navToken);
        }
        if (control)
            ICoreWebView2Controller_Close(control);
        if (web)
            ICoreWebView2_Release(web);
        if (control)
            ICoreWebView2Controller_Release(control);
        web = NULL;
        control = NULL;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, m, a, b);
}
typedef HRESULT(STDAPICALLTYPE *CreateEnv)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions *,
                                           ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *);
int WINAPI wWinMain(HINSTANCE app, HINSTANCE prev, LPWSTR cmd, int show) {
    instance = app;
    HANDLE singleton = CreateMutexW(NULL, FALSE, L"Local\\SnowPause.Desktop.01");
    if (singleton && GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"SnowPause.Main.01", NULL);
        if (existing)
            PostMessageW(existing, PANELSHOW, 0, 0);
        CloseHandle(singleton);
        return 0;
    }
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED)))
        return 1;
    srand(GetTickCount());
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = panelProc;
    wc.hInstance = app;
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"SnowPause.Main.01";
    wc.hIcon = LoadIconW(app, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);
    panel = CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, title,
                            WS_POPUP | WS_CLIPCHILDREN | WS_MINIMIZEBOX | WS_SYSMENU, 0, 0, 420, 556, NULL,
                            NULL, app, NULL);
    if (!panel)
        return 2;
    wc.lpfnWndProc = layerProc;
    wc.lpszClassName = L"SnowPause.Weather.01";
    wc.hbrBackground = NULL;
    RegisterClassW(&wc);
    wc.lpszClassName = L"SnowPause.Margin.01";
    RegisterClassW(&wc);
    displayReady = TRUE;
    int corner = 2;
    DwmSetWindowAttribute(panel, 33, &corner, sizeof(corner));
    resizePanel(TRUE);
    tray.cbSize = sizeof(tray);
    tray.hWnd = panel;
    tray.uID = 1;
    tray.uCallbackMessage = TRAY;
    tray.hIcon = (HICON)LoadImageW(app, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON),
                                   GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    restartMsg = RegisterWindowMessageW(L"TaskbarCreated");
    trayIcon(TRUE);
    WTSRegisterSessionNotification(panel, NOTIFY_FOR_THIS_SESSION);
    ShowWindow(panel, SW_SHOWNORMAL);
    UpdateWindow(panel);
    wchar_t path[4096] = {0}, dll[4096] = {0}, data[4096] = {0};
    DWORD len = GetModuleFileNameW(NULL, path, 4000), n = 8192;
    if (!len || len >= 4000 || !wcsrchr(path, L'\\'))
        return 3;
    *(wcsrchr(path, L'\\') + 1) = 0;
    wcscpy(dll, path);
    wcscat(dll, L"WebView2Loader.dll");
    wcscat(path, L"SnowPause.html");
    HMODULE library = LoadLibraryW(dll);
    CreateEnv create =
        library ? (CreateEnv)(void *)GetProcAddress(library, "CreateCoreWebView2EnvironmentWithOptions")
                : NULL;
    DWORD envLen = GetEnvironmentVariableW(L"LOCALAPPDATA", data, 3980);
    SetTimer(panel, HEARTBEAT, 1000, NULL);
    SetTimer(panel, 41, 30000, NULL);
    if (!create || !envLen || envLen >= 3980 || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES ||
        FAILED(UrlCreateFromPathW(path, url, &n, 0)))
        fail();
    else {
        wcscat(data, L"\\SnowPause");
        CreateDirectoryW(data, NULL);
        initBuddy(data);
        initFriends(data);
        makeScene();
        makePark();
        wcscat(data, L"\\WebView");
        if (FAILED(create(NULL, data, NULL, &env)))
            fail();
    }
    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    CoUninitialize();
    if (singleton)
        CloseHandle(singleton);
    return 0;
}
