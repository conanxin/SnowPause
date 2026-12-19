// A completed pair event is a single local UTF-8 line. Native storage also works
// while the panel is in the tray. Archive names are snapshots, not live pointers.
#pragma once
#include <errno.h>
static wchar_t diaryPath[4096];
// The village weather when a pair finished (0..4), or -1 before the panel has said.
static int villageSky = -1;
static unsigned generation[BUDDY_COUNT];

static void readGenerations(void) {
    for (int i = 0; i < BUDDY_COUNT; i++)
        generation[i] = GetPrivateProfileIntW(L"Generation", slotNames[i], 0, friends.file);
}
static void retireIdentity(int i) {
    if (!friends.file[0])
        return;
    wchar_t n[16];
    swprintf(n, 16, L"%u", ++generation[i]);
    if (!WritePrivateProfileStringW(L"Generation", slotNames[i], n, friends.file))
        post(L"diary error");
}
static void generationsReport(void) {
    wchar_t msg[96];
    swprintf(msg, 96, L"residents %u %u %u %u", generation[0], generation[1], generation[2], generation[3]);
    post(msg);
}

static void rememberPair(int kind, int a, int b, int automatic) {
    if (!diaryPath[0] || a < 0 || b < 0 || a >= BUDDY_COUNT || b >= BUDDY_COUNT || a == b || !resident(a) ||
        !resident(b))
        return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    wchar_t msg[192];
    Biography x = neighbors.people[a], y = neighbors.people[b];
    // v2 appends the weather as one optional field. Ids and every v1 field are unchanged.
    int len =
        swprintf(msg, 192, L"memory v%d|%04u-%u-%u|%02u:%02u:%02u|%d|%d|%d|%d.%u|%ls|%d|%d.%u|%ls|%d",
                 villageSky >= 0 ? 2 : 1, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, kind,
                 !!automatic, bondCount(a, b), a, generation[a], x.name, x.nature, b, generation[b], y.name,
                 y.nature);
    if (len > 0 && villageSky >= 0)
        len += swprintf(msg + len, 192 - len, L"|%d", villageSky);
    char line[512];
    int n = len > 7 ? WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, msg + 7, len - 7, line,
                                          sizeof(line) - 1, NULL, NULL)
                    : 0;
    if (!n) {
        post(L"diary error");
        return;
    }
    line[n++] = '\n';
    HANDLE f = CreateFileW(diaryPath, FILE_APPEND_DATA, FILE_SHARE_READ, NULL, OPEN_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        post(L"diary error");
        return;
    }
    DWORD wrote = 0;
    BOOL ok = WriteFile(f, line, n, &wrote, NULL);
    CloseHandle(f);
    post(ok && wrote == (DWORD)n ? msg : L"diary error");
}

// Group rows before crossing the WebView bridge. One damaged row cannot hide later days.
typedef void (*DiaryReceiver)(LPCWSTR);
static void replayDiary(DiaryReceiver send) {
    send(L"diary begin");
    FILE *f = _wfopen(diaryPath, L"rb");
    if (!f) {
        if (errno != ENOENT)
            send(L"diary error");
        send(L"diary end");
        return;
    }
    char row[512];
    wchar_t packet[8192] = L"pages ";
    int used = 6, damaged = 0;
    while (fgets(row, sizeof(row), f)) {
        size_t len = strlen(row);
        if (!len || row[len - 1] != '\n') {
            int ch;
            while ((ch = fgetc(f)) != '\n' && ch != EOF) {
            }
            damaged = 1;
            continue;
        }
        if (used + 512 >= 8192) {
            packet[used] = 0;
            send(packet);
            used = 6;
        }
        int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, row, (int)len, packet + used, 511);
        if (n)
            used += n;
        else
            damaged = 1;
    }
    if (used > 6) {
        packet[used] = 0;
        send(packet);
    }
    if (damaged || ferror(f))
        send(L"diary error");
    fclose(f);
    send(L"diary end");
}
