/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Tests for console formatted output helpers
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include <apitest.h>
#include <errno.h>
#include <locale.h>
#include <stdarg.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>
#include <wincon.h>

typedef int (__cdecl *CONIO_NARROW_PRINTF_FN)(unsigned long long, const char *, _locale_t, va_list);
typedef int (__cdecl *CONIO_WIDE_PRINTF_FN)(unsigned long long, const wchar_t *, _locale_t, va_list);

static CONIO_NARROW_PRINTF_FN Vcprintf;
static CONIO_NARROW_PRINTF_FN VcprintfS;
static CONIO_NARROW_PRINTF_FN VcprintfP;
static CONIO_WIDE_PRINTF_FN Vcwprintf;
static CONIO_WIDE_PRINTF_FN VcwprintfS;
static CONIO_WIDE_PRINTF_FN VcwprintfP;
static HANDLE ConsoleOutput;
static HANDLE const InvalidConsoleHandle = (HANDLE)(uintptr_t)-1;

static int BeginConsoleCapture(COORD *Position)
{
    CONSOLE_SCREEN_BUFFER_INFO Info;
    DWORD Written = 0;

    if (!GetConsoleScreenBufferInfo(ConsoleOutput, &Info))
        return 0;

    Position->X = 0;
    Position->Y = (SHORT)(Info.dwSize.Y - 1);
    if (!FillConsoleOutputCharacterW(ConsoleOutput, L' ', Info.dwSize.X, *Position, &Written))
        return 0;

    return SetConsoleCursorPosition(ConsoleOutput, *Position);
}

static int FinishConsoleCapture(COORD Position, const wchar_t *Expected, wchar_t *Captured)
{
    DWORD Length = (DWORD)wcslen(Expected);
    DWORD Read = 0;

    memset(Captured, 0, 96 * sizeof(*Captured));
    if (!ReadConsoleOutputCharacterW(ConsoleOutput, Captured, Length, Position, &Read))
        return 0;

    return Read == Length;
}

static void CheckNarrowCase(const char *Name, CONIO_NARROW_PRINTF_FN Function,
                            unsigned long long Options, const char *Format,
                            const wchar_t *Expected, int ExpectedReturn, ...)
{
    COORD Position;
    wchar_t Captured[96];
    va_list Args;
    int CaptureStarted;
    int CaptureRead;
    int Result;
    int Error;

    CaptureStarted = BeginConsoleCapture(&Position);
    va_start(Args, ExpectedReturn);
    errno = 7;
    Result = Function(Options, Format, NULL, Args);
    Error = errno;
    va_end(Args);
    CaptureRead = CaptureStarted && FinishConsoleCapture(Position, Expected, Captured);

    ok(CaptureStarted, "%s capture setup failed with error %lu\n", Name, GetLastError());
    ok(CaptureRead, "%s capture read failed with error %lu\n", Name, GetLastError());
    ok_eq_int(Result, ExpectedReturn);
    ok_eq_int(Error, 7);
    ok(wcscmp(Captured, Expected) == 0, "%s output is %ls, expected %ls\n", Name, Captured, Expected);
}

static void CheckWideCase(const char *Name, CONIO_WIDE_PRINTF_FN Function,
                          unsigned long long Options, const wchar_t *Format,
                          const wchar_t *Expected, int ExpectedReturn, ...)
{
    COORD Position;
    wchar_t Captured[96];
    va_list Args;
    int CaptureStarted;
    int CaptureRead;
    int Result;
    int Error;

    CaptureStarted = BeginConsoleCapture(&Position);
    va_start(Args, ExpectedReturn);
    errno = 7;
    Result = Function(Options, Format, NULL, Args);
    Error = errno;
    va_end(Args);
    CaptureRead = CaptureStarted && FinishConsoleCapture(Position, Expected, Captured);

    ok(CaptureStarted, "%s capture setup failed with error %lu\n", Name, GetLastError());
    ok(CaptureRead, "%s capture read failed with error %lu\n", Name, GetLastError());
    ok_eq_int(Result, ExpectedReturn);
    ok_eq_int(Error, 7);
    ok(wcscmp(Captured, Expected) == 0, "%s output is %ls, expected %ls\n", Name, Captured, Expected);
}

START_TEST(console_cprintf)
{
    HMODULE Ucrtbase = GetModuleHandleA("ucrtbase.dll");
    CONSOLE_SCREEN_BUFFER_INFO InitialInfo;
    int HaveInitialInfo;

    ok(Ucrtbase != NULL, "ucrtbase.dll is not loaded\n");
    if (Ucrtbase == NULL)
        return;

    ConsoleOutput = CreateFileW(L"CONOUT$", GENERIC_READ | GENERIC_WRITE,
                                FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    ok(ConsoleOutput != InvalidConsoleHandle, "console output open failed with error %lu\n", GetLastError());
    if (ConsoleOutput == InvalidConsoleHandle)
        return;

    HaveInitialInfo = GetConsoleScreenBufferInfo(ConsoleOutput, &InitialInfo);

    Vcprintf = (CONIO_NARROW_PRINTF_FN)GetProcAddress(Ucrtbase, "__conio_common_vcprintf");
    VcprintfS = (CONIO_NARROW_PRINTF_FN)GetProcAddress(Ucrtbase, "__conio_common_vcprintf_s");
    VcprintfP = (CONIO_NARROW_PRINTF_FN)GetProcAddress(Ucrtbase, "__conio_common_vcprintf_p");
    Vcwprintf = (CONIO_WIDE_PRINTF_FN)GetProcAddress(Ucrtbase, "__conio_common_vcwprintf");
    VcwprintfS = (CONIO_WIDE_PRINTF_FN)GetProcAddress(Ucrtbase, "__conio_common_vcwprintf_s");
    VcwprintfP = (CONIO_WIDE_PRINTF_FN)GetProcAddress(Ucrtbase, "__conio_common_vcwprintf_p");
    ok(Vcprintf != NULL, "__conio_common_vcprintf is not exported\n");
    ok(VcprintfS != NULL, "__conio_common_vcprintf_s is not exported\n");
    ok(VcprintfP != NULL, "__conio_common_vcprintf_p is not exported\n");
    ok(Vcwprintf != NULL, "__conio_common_vcwprintf is not exported\n");
    ok(VcwprintfS != NULL, "__conio_common_vcwprintf_s is not exported\n");
    ok(VcwprintfP != NULL, "__conio_common_vcwprintf_p is not exported\n");
    if (!Vcprintf || !VcprintfS || !VcprintfP || !Vcwprintf || !VcwprintfS || !VcwprintfP)
        return;

    CheckNarrowCase("narrow-standard", Vcprintf, 0, "NS%d:%s:%c", L"NS42:xy:z", 9, 42, "xy", 'z');
    CheckNarrowCase("narrow-secure", VcprintfS, 0, "nq%03X", L"nq02A", 5, 0x2a);
    CheckNarrowCase("narrow-positional", VcprintfP, 0, "np%2$ld:%1$s", L"np7:xy", 6, "xy", 7L);
    CheckWideCase("wide-standard", Vcwprintf, 0, L"WQ%d:%ls:%lc", L"WQ42:xy:z", 9, 42, L"xy", L'z');
    CheckWideCase("wide-secure", VcwprintfS, 0, L"wq%03X", L"wq02A", 5, 0x2a);
    CheckWideCase("wide-positional", VcwprintfP, 0, L"wp%2$ld:%1$s", L"wp7:xy", 6, "xy", 7L);
    CheckWideCase("wide-default-string", Vcwprintf, 0, L"wd:%s", L"wd:xy", 5, "xy");
    CheckWideCase("wide-legacy-string", Vcwprintf, 1ULL << 2, L"wl:%s", L"wl:xy", 5, L"xy");
    CheckNarrowCase("narrow-exponent-default", Vcprintf, 0, "ne%e", L"ne1.000000e+00", 14, 1.0);
    CheckNarrowCase("narrow-exponent-legacy", Vcprintf, 1ULL << 4, "nl%e", L"nl1.000000e+000", 15, 1.0);

    if (HaveInitialInfo)
        SetConsoleCursorPosition(ConsoleOutput, InitialInfo.dwCursorPosition);
    CloseHandle(ConsoleOutput);
}
