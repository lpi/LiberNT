/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Tests for console line input helpers
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include <apitest.h>
#include <errno.h>
#include <string.h>
#include <wchar.h>
#include <wincon.h>
#include <stdint.h>

typedef errno_t (__cdecl *CGETS_S_FN)(char *, size_t, size_t *);
typedef char *(__cdecl *CGETS_FN)(char *);
typedef errno_t (__cdecl *CGETWS_S_FN)(wchar_t *, size_t, size_t *);
typedef wchar_t *(__cdecl *CGETWS_FN)(wchar_t *);

static CGETS_S_FN CgetsS;
static CGETS_FN Cgets;
static CGETWS_S_FN CgetwsS;
static CGETWS_FN Cgetws;
static HANDLE ConsoleInput;
static HANDLE const InvalidConsoleHandle = (HANDLE)(uintptr_t)-1;

static int QueueLineInput(const wchar_t *Text)
{
    INPUT_RECORD Records[32];
    DWORD Written = 0;
    size_t Length = wcslen(Text);
    size_t Index;
    size_t Event = 0;
    wchar_t Character;
    int Down;

    if (ConsoleInput == NULL || ConsoleInput == InvalidConsoleHandle || Length > 12)
        return 0;

    if (!FlushConsoleInputBuffer(ConsoleInput))
        return 0;

    for (Index = 0; Index <= Length; ++Index)
    {
        Character = Index == Length ? L'\r' : Text[Index];
        for (Down = 1; Down >= 0; --Down)
        {
            INPUT_RECORD *Record = &Records[Event++];
            WORD VirtualKey = Character == L'\r' ? 0x0d : 0;

            memset(Record, 0, sizeof(*Record));
            Record->EventType = KEY_EVENT;
            Record->Event.KeyEvent.bKeyDown = Down;
            Record->Event.KeyEvent.wRepeatCount = 1;
            Record->Event.KeyEvent.wVirtualKeyCode = VirtualKey;
            Record->Event.KeyEvent.wVirtualScanCode = 0;
            Record->Event.KeyEvent.uChar.UnicodeChar = Character;
            Record->Event.KeyEvent.dwControlKeyState = 0;
        }
    }

    return WriteConsoleInputW(ConsoleInput, Records, (DWORD)Event, &Written) && Written == Event;
}

START_TEST(console_cgets)
{
    HMODULE Ucrtbase = GetModuleHandleA("ucrtbase.dll");
    wchar_t Wide[8];
    wchar_t WideLegacy[10];
    char Narrow[10];
    char NarrowLegacy[12];
    wchar_t *WideResult;
    char *NarrowResult;
    size_t SizeRead;
    wchar_t Residual[2];
    errno_t Result;
    int Error;

    ok(Ucrtbase != NULL, "ucrtbase.dll is not loaded\n");
    if (Ucrtbase == NULL)
        return;

    ConsoleInput = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    ok(ConsoleInput != InvalidConsoleHandle, "console input open failed with error %lu\n", GetLastError());
    if (ConsoleInput == InvalidConsoleHandle)
        return;

    CgetsS = (CGETS_S_FN)GetProcAddress(Ucrtbase, "_cgets_s");
    Cgets = (CGETS_FN)GetProcAddress(Ucrtbase, "_cgets");
    CgetwsS = (CGETWS_S_FN)GetProcAddress(Ucrtbase, "_cgetws_s");
    Cgetws = (CGETWS_FN)GetProcAddress(Ucrtbase, "_cgetws");
    ok(CgetsS != NULL, "_cgets_s is not exported\n");
    ok(Cgets != NULL, "_cgets is not exported\n");
    ok(CgetwsS != NULL, "_cgetws_s is not exported\n");
    ok(Cgetws != NULL, "_cgetws is not exported\n");
    if (!CgetsS || !Cgets || !CgetwsS || !Cgetws)
        return;

    ok(QueueLineInput(L"abc"), "queueing wide secure input failed with error %lu\n", GetLastError());
    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 3);
    ok(wcscmp(Wide, L"abc") == 0, "wide secure input is %ls\n", Wide);

    ok(QueueLineInput(L"xy"), "queueing wide legacy input failed with error %lu\n", GetLastError());
    memset(WideLegacy, 0xcc, sizeof(WideLegacy));
    WideLegacy[0] = 6;
    errno = 7;
    WideResult = Cgetws(WideLegacy);
    Error = errno;
    ok(WideResult == &WideLegacy[2], "wide legacy result is %p, expected %p\n", WideResult, &WideLegacy[2]);
    ok_eq_int(Error, 7);
    ok_eq_int((int)WideLegacy[1], 2);
    if (WideResult != NULL)
        ok(wcscmp(WideResult, L"xy") == 0, "wide legacy input is %ls\n", WideResult);

    ok(QueueLineInput(L"narrow"), "queueing narrow secure input failed with error %lu\n", GetLastError());
    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, sizeof(Narrow), &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 6);
    ok(strcmp(Narrow, "narrow") == 0, "narrow secure input is %s\n", Narrow);

    memset(Residual, 0xcc, sizeof(Residual));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Residual, 2, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 0);
    ok(Residual[0] == 0, "narrow secure line remainder length is %u\n", (unsigned int)wcslen(Residual));

    ok(QueueLineInput(L"cat"), "queueing narrow legacy input failed with error %lu\n", GetLastError());
    memset(NarrowLegacy, 0xcc, sizeof(NarrowLegacy));
    NarrowLegacy[0] = 8;
    errno = 7;
    NarrowResult = Cgets(NarrowLegacy);
    Error = errno;
    ok(NarrowResult == &NarrowLegacy[2], "narrow legacy result is %p, expected %p\n", NarrowResult, &NarrowLegacy[2]);
    ok_eq_int(Error, 7);
    ok_eq_int(NarrowLegacy[1], 3);
    if (NarrowResult != NULL)
        ok(strcmp(NarrowResult, "cat") == 0, "narrow legacy input is %s\n", NarrowResult);

    CloseHandle(ConsoleInput);
}
