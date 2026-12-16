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
    connected = 1;
    closeDisplays();
    schedule();
    assert(displayCount == 1 && displays[0].monitor == simulated(0));
    closeDisplays();
    DestroyWindow(panel);
    puts("OK: primary / follow / all, negative origin, mixed scale, per-screen fullscreen, disconnect");
    return 0;
}
