// A small independent surface stays click-through even on the lit windows.
#include "village.h"
static HWND scenery;
static Art village;
static HDC villageDC;
static HBITMAP villageBmp;
static HGDIOBJ previousBmp;
static int scenePosition, sceneLights = 1, sceneRounds, sceneZoom = 100;
static void releaseScene(void) {
    if (previousBmp && villageDC)
        SelectObject(villageDC, previousBmp);
    if (villageBmp)
        DeleteObject(villageBmp);
    if (villageDC)
        DeleteDC(villageDC);
    previousBmp = NULL;
    villageBmp = NULL;
    villageDC = NULL;
    village.px = NULL;
}
static void cabinPulse(int force) {
    if (!scenery)
        return;
    if (!scenePosition || wide || locked || inFullScreen()) {
        if (IsWindowVisible(scenery))
            ShowWindow(scenery, SW_HIDE);
        if (!scenePosition)
            releaseScene();
        return;
    }
    // Re-evaluate occlusion on heartbeats even with the lights off.
    RECT area;
    HMONITOR target = focusMonitor();
    if (!workArea(target, &area))
        return;
    int n = min(1056, min(area.right - area.left, MulDiv(352 * sceneZoom, monitorDpi(target), 9600)));
    if (n < 64)
        return;
    if (!village.px || n != village.size) {
        force = 1;
        releaseScene();
        BITMAPINFO bi = {0};
        bi.bmiHeader = (BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER), n, -n, 1, 32, BI_RGB};
        villageDC = CreateCompatibleDC(NULL);
        villageBmp = CreateDIBSection(villageDC, &bi, DIB_RGB_COLORS, (void **)&village.px, NULL, 0);
        if (!villageDC || !villageBmp || !village.px) {
            releaseScene();
            return;
        }
        previousBmp = SelectObject(villageDC, villageBmp);
        village.size = n;
        village.scale = n / 352.f;
    }
    POINT pos = {scenePosition == 1 ? area.left : area.right - n, area.bottom - n / 2}, zero = {0};
    RECT sceneBox = {pos.x, pos.y, pos.x + n, pos.y + n / 2}, r, overlap;
    if (IsWindowVisible(panel) && !IsIconic(panel) && GetWindowRect(panel, &r) &&
        IntersectRect(&overlap, &sceneBox, &r)) {
        pos.x = scenePosition == 1 ? area.right - n : area.left;
    }
    if (!force && !sceneLights && IsWindowVisible(scenery) && GetWindowRect(scenery, &r) && r.left == pos.x &&
        r.top == pos.y)
        return;
    renderVillage(&village, sceneLights, sceneRounds, (unsigned)(GetTickCount64() / 1000));
    paintSky(&village, illumination);
    SIZE size = {n, n / 2};
    BLENDFUNCTION blend = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    if (UpdateLayeredWindow(scenery, NULL, &pos, &size, villageDC, &zero, 0, &blend, ULW_ALPHA) &&
        !IsWindowVisible(scenery))
        SetWindowPos(scenery, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOSIZE | SWP_NOMOVE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
static void makeScene(void) {
    WNDCLASSW wc = {0};
    wc.hInstance = instance;
    wc.lpfnWndProc = DefWindowProcW;
    wc.lpszClassName = L"SnowPause.Village.01";
    RegisterClassW(&wc);
    scenery = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        wc.lpszClassName, L"雪间 · 林间木屋", WS_POPUP, 0, 0, 1, 1, NULL, NULL, instance, NULL);
}
