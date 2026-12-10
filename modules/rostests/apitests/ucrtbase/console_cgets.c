/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Tests for console line input helpers
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include <apitest.h>
#include <errno.h>
#include <locale.h>
#include <string.h>
#include <wchar.h>
#include <wincon.h>
#include <stdint.h>

typedef errno_t (__cdecl *CGETS_S_FN)(char *, size_t, size_t *);
typedef char *(__cdecl *CGETS_FN)(char *);
typedef errno_t (__cdecl *CGETWS_S_FN)(wchar_t *, size_t, size_t *);
typedef wchar_t *(__cdecl *CGETWS_FN)(wchar_t *);
typedef void (__cdecl *INVALID_PARAMETER_HANDLER_FN)(const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, uintptr_t);
typedef INVALID_PARAMETER_HANDLER_FN (__cdecl *SET_INVALID_PARAMETER_HANDLER_FN)(INVALID_PARAMETER_HANDLER_FN);

static CGETS_S_FN CgetsS;
static CGETS_FN Cgets;
static CGETWS_S_FN CgetwsS;
static CGETWS_FN Cgetws;
static HANDLE ConsoleInput;
static unsigned int InvalidParameterCount;

static void __cdecl InvalidParameterHandler(const wchar_t *Expression, const wchar_t *Function,
                                            const wchar_t *File, unsigned int Line, uintptr_t Reserved)
{
    (void)Expression;
    (void)Function;
    (void)File;
    (void)Line;
    (void)Reserved;
    ++InvalidParameterCount;
}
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
    wchar_t ConversionInput[3];
    wchar_t ConversionExpected[3];
    errno_t Result;
    int Error;
    unsigned long OsError;
    SET_INVALID_PARAMETER_HANDLER_FN SetInvalidParameterHandler;
    INVALID_PARAMETER_HANDLER_FN PreviousHandler;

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
    SetInvalidParameterHandler = (SET_INVALID_PARAMETER_HANDLER_FN)GetProcAddress(Ucrtbase, "_set_invalid_parameter_handler");
    ok(CgetsS != NULL, "_cgets_s is not exported\n");
    ok(Cgets != NULL, "_cgets is not exported\n");
    ok(CgetwsS != NULL, "_cgetws_s is not exported\n");
    ok(Cgetws != NULL, "_cgetws is not exported\n");
    ok(SetInvalidParameterHandler != NULL, "_set_invalid_parameter_handler is not exported\n");
    if (!CgetsS || !Cgets || !CgetwsS || !Cgetws || !SetInvalidParameterHandler)
        return;

    PreviousHandler = SetInvalidParameterHandler(InvalidParameterHandler);
    InvalidParameterCount = 0;
    SizeRead = 999;
    errno = 7;
    _doserrno = 9;
    Result = CgetsS(NULL, 4, &SizeRead);
    Error = errno;
    OsError = _doserrno;
    ok_eq_int(Result, EINVAL);
    ok_eq_int(Error, EINVAL);
    ok_eq_ulong(OsError, 0);
    ok_eq_uint(SizeRead, 999);
    ok_eq_uint(InvalidParameterCount, 1);

    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    _doserrno = 9;
    Result = CgetsS(Narrow, 0, &SizeRead);
    Error = errno;
    OsError = _doserrno;
    ok_eq_int(Result, EINVAL);
    ok_eq_int(Error, EINVAL);
    ok_eq_ulong(OsError, 0);
    ok_eq_uint(SizeRead, 999);
    ok_eq_hex((unsigned char)Narrow[0], 0xcc);
    ok_eq_uint(InvalidParameterCount, 2);

    memset(Narrow, 0xcc, sizeof(Narrow));
    errno = 7;
    _doserrno = 9;
    Result = CgetsS(Narrow, sizeof(Narrow), NULL);
    Error = errno;
    OsError = _doserrno;
    ok_eq_int(Result, EINVAL);
    ok_eq_int(Error, EINVAL);
    ok_eq_ulong(OsError, 0);
    ok_eq_hex((unsigned char)Narrow[0], 0);
    ok_eq_uint(InvalidParameterCount, 3);

    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    _doserrno = 9;
    Result = CgetwsS(Wide, 0, &SizeRead);
    Error = errno;
    OsError = _doserrno;
    ok_eq_int(Result, EINVAL);
    ok_eq_int(Error, EINVAL);
    ok_eq_ulong(OsError, 0);
    ok_eq_uint(SizeRead, 999);
    ok_eq_hex((unsigned short)Wide[0], 0xcccc);
    ok_eq_uint(InvalidParameterCount, 4);

    errno = 7;
    _doserrno = 9;
    NarrowResult = Cgets(NULL);
    Error = errno;
    OsError = _doserrno;
    ok(NarrowResult == NULL, "null narrow legacy result is %p\n", NarrowResult);
    ok_eq_int(Error, EINVAL);
    ok_eq_ulong(OsError, 0);
    ok_eq_uint(InvalidParameterCount, 5);

    memset(NarrowLegacy, 0xcc, sizeof(NarrowLegacy));
    NarrowLegacy[0] = 0;
    errno = 7;
    _doserrno = 9;
    NarrowResult = Cgets(NarrowLegacy);
    Error = errno;
    OsError = _doserrno;
    ok(NarrowResult == NULL, "zero-capacity narrow legacy result is %p\n", NarrowResult);
    ok_eq_int(Error, EINVAL);
    ok_eq_ulong(OsError, 0);
    ok_eq_hex((unsigned char)NarrowLegacy[1], 0xcc);
    ok_eq_uint(InvalidParameterCount, 6);
    SetInvalidParameterHandler(PreviousHandler);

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

    ok(QueueLineInput(L"abcdef"), "queueing truncated narrow input failed with error %lu\n", GetLastError());
    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, 4, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 3);
    ok(strcmp(Narrow, "abc") == 0, "truncated narrow input is %s\n", Narrow);

    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 3);
    ok(wcscmp(Wide, L"def") == 0, "truncated narrow remainder is %ls\n", Wide);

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

    PreviousHandler = SetInvalidParameterHandler(InvalidParameterHandler);
    InvalidParameterCount = 0;
    ok(QueueLineInput(L"abc"), "queueing capacity-one narrow input failed with error %lu\n", GetLastError());
    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, 1, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 0);
    ok_eq_hex((unsigned char)Narrow[0], 0);
    ok_eq_uint(InvalidParameterCount, 0);

    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 3);
    ok(wcscmp(Wide, L"abc") == 0, "capacity-one narrow remainder is %ls\n", Wide);

    ok(QueueLineInput(L"xy"), "queueing post-capacity wide input failed with error %lu\n", GetLastError());
    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 2);
    ok(wcscmp(Wide, L"xy") == 0, "post-capacity wide input is %ls\n", Wide);

    ConversionInput[0] = (wchar_t)0x0100;
    ConversionInput[1] = L'z';
    ConversionInput[2] = 0;
    ConversionExpected[0] = (wchar_t)0x0100;
    ConversionExpected[1] = L'z';
    ConversionExpected[2] = 0;
    ok(QueueLineInput(ConversionInput), "queueing conversion-boundary input failed with error %lu\n", GetLastError());
    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, 4, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, EILSEQ);
    ok_eq_uint(SizeRead, 0);
    ok_eq_hex((unsigned char)Narrow[0], 0);
    ok_eq_uint(InvalidParameterCount, 0);

    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 2);
    ok(wcscmp(Wide, ConversionExpected) == 0, "conversion-boundary remainder is %ls\n", Wide);

    ok(QueueLineInput(L"q"), "queueing post-conversion wide input failed with error %lu\n", GetLastError());
    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 1);
    ok(wcscmp(Wide, L"") == 0, "post-conversion wide input is %ls\n", Wide);

    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, 4, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 0);
    ok_eq_hex((unsigned char)Narrow[0], 0);
    SetInvalidParameterHandler(PreviousHandler);

    CloseHandle(ConsoleInput);
}

START_TEST(console_cgets_mbcs)
{
    HMODULE Ucrtbase = GetModuleHandleA("ucrtbase.dll");
    wchar_t Wide[8];
    wchar_t KanaInput[3];
    wchar_t KanaExpected[3];
    char Narrow[8];
    size_t SizeRead;
    errno_t Result;
    int Error;
    char *LocaleName;
    SET_INVALID_PARAMETER_HANDLER_FN SetInvalidParameterHandler;
    INVALID_PARAMETER_HANDLER_FN PreviousHandler;

    ok(Ucrtbase != NULL, "ucrtbase.dll is not loaded\n");
    if (Ucrtbase == NULL)
        return;

    ConsoleInput = CreateFileW(L"CONIN$", GENERIC_READ | GENERIC_WRITE,
                               FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
    ok(ConsoleInput != InvalidConsoleHandle, "console input open failed with error %lu\n", GetLastError());
    if (ConsoleInput == InvalidConsoleHandle)
        return;

    CgetsS = (CGETS_S_FN)GetProcAddress(Ucrtbase, "_cgets_s");
    CgetwsS = (CGETWS_S_FN)GetProcAddress(Ucrtbase, "_cgetws_s");
    SetInvalidParameterHandler = (SET_INVALID_PARAMETER_HANDLER_FN)GetProcAddress(Ucrtbase, "_set_invalid_parameter_handler");
    ok(CgetsS != NULL, "_cgets_s is not exported\n");
    ok(CgetwsS != NULL, "_cgetws_s is not exported\n");
    ok(SetInvalidParameterHandler != NULL, "_set_invalid_parameter_handler is not exported\n");
    if (!CgetsS || !CgetwsS || !SetInvalidParameterHandler)
        return;

    LocaleName = setlocale(LC_CTYPE, "Japanese_Japan.932");
    ok(LocaleName != NULL, "Japanese locale is not available\n");
    if (LocaleName == NULL)
        return;

    KanaInput[0] = (wchar_t)0x3042;
    KanaInput[1] = 0;
    KanaInput[2] = 0;
    KanaExpected[0] = (wchar_t)0x3042;
    KanaExpected[1] = L'z';
    KanaExpected[2] = 0;

    ok(QueueLineInput(KanaInput), "queueing exact-fit conversion input failed with error %lu\n", GetLastError());
    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, 3, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 2);
    ok_eq_hex((unsigned char)Narrow[0], 0x82);
    ok_eq_hex((unsigned char)Narrow[1], 0xa0);
    ok_eq_hex((unsigned char)Narrow[2], 0);

    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 0);
    ok(Wide[0] == 0, "exact-fit line ending remainder is %ls\n", Wide);

    PreviousHandler = SetInvalidParameterHandler(InvalidParameterHandler);
    InvalidParameterCount = 0;
    KanaInput[1] = L'z';
    KanaInput[2] = 0;
    ok(QueueLineInput(KanaInput), "queueing short-conversion input failed with error %lu\n", GetLastError());
    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, 2, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, ERANGE);
    ok_eq_uint(SizeRead, 0);
    ok_eq_hex((unsigned char)Narrow[0], 0);
    ok_eq_uint(InvalidParameterCount, 1);

    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 2);
    ok(wcscmp(Wide, KanaExpected) == 0, "short-conversion remainder is %ls\n", Wide);

    ok(QueueLineInput(L"q"), "queueing post-conversion MBCS input failed with error %lu\n", GetLastError());
    memset(Wide, 0xcc, sizeof(Wide));
    SizeRead = 999;
    errno = 7;
    Result = CgetwsS(Wide, 8, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 1);
    ok(wcscmp(Wide, L"") == 0, "post-conversion MBCS input is %ls\n", Wide);

    memset(Narrow, 0xcc, sizeof(Narrow));
    SizeRead = 999;
    errno = 7;
    Result = CgetsS(Narrow, 4, &SizeRead);
    Error = errno;
    ok_eq_int(Result, 0);
    ok_eq_int(Error, 7);
    ok_eq_uint(SizeRead, 0);
    ok_eq_hex((unsigned char)Narrow[0], 0);

    SetInvalidParameterHandler(PreviousHandler);
    setlocale(LC_CTYPE, "C");
    CloseHandle(ConsoleInput);
}
