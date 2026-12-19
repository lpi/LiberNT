/*
 * PROJECT:     LiberNT ucrtbase apitests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pin sprintf_s/swprintf_s secure formatted output behavior of Windows 11.
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */
#include <apitest.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <locale.h>
#include <wchar.h>

/* measured on Windows 11 (ucrtbase.dll) 2026-12; candidate matched bit-for-bit */

static int IphCount;
static void __cdecl CountIph(const wchar_t *expr, const wchar_t *func,
                             const wchar_t *file, unsigned int line, uintptr_t res)
{
    IphCount++;
    (void)expr; (void)func; (void)file; (void)line; (void)res;
}

typedef struct _SS_CASE
{
    const char *Name;
    int Kind;      /* 0=%s narrow string arg, 1=%d int arg, 2=%s%d two args, 3=null fmt */
    size_t BufSize;
    const char *Format;
    int Ret;
    int Error;
    int Iph;
    int OutLen;
    const char *Out;
} SS_CASE;

typedef struct _SWS_CASE
{
    const char *Name;
    int WideSrc;   /* 0 = narrow source %hs, 1 = wide source %s */
    size_t Count;
    int Ret;
    int Error;
    int Iph;
    int OutLen;
    const char *Out;
} SWS_CASE;

static const SS_CASE SsCases[] =
{
    { "multi-fit", 2, 12, "%s%d", 6, 0, 0, 10, "61626331323300555555" },
    { "multi-trunc-first", 2, 3, "%s%d", -1, ERANGE, 1, 10, "00620055555555555555" },
    { "multi-trunc-second", 2, 6, "%s%d", -1, ERANGE, 1, 10, "00626331320055555555" },
    { "int-fit", 1, 7, "%d", 6, 0, 0, 10, "31323334353600555555" },
    { "intneg-trunc", 1, 4, "%d", -1, ERANGE, 1, 10, "00313200555555555555" },
    { "int-one", 1, 1, "%d", -1, ERANGE, 1, 10, "00555555555555555555" },
    { "int-trunc", 1, 4, "%d", -1, ERANGE, 1, 10, "00323300555555555555" },
    { "emptyfmt", 0, 4, "", 0, 0, 0, 10, "00555555555555555555" },
    { "empty-input", 0, 4, "%s", 0, 0, 0, 10, "00555555555555555555" },
    { "fit", 0, 7, "%s", 6, 0, 0, 10, "61626364656600555555" },
    { "null-fmt", 3, 16, NULL, -1, EINVAL, 1, 2, "5555" },
    { "pct-n", 0, 16, "%n", -1, EINVAL, 1, 10, "00555555555555555555" },
    { "trunc-half", 0, 4, "%s", -1, ERANGE, 1, 10, "00626300555555555555" },
    { "trunc-one", 0, 1, "%s", -1, ERANGE, 1, 10, "00555555555555555555" },
    { "trunc-one-over", 0, 6, "%s", -1, ERANGE, 1, 10, "00626364650055555555" },
    { "zero-size", 0, 0, "%s", -1, EINVAL, 1, 10, "55555555555555555555" },
};

static const SWS_CASE SwsCases[] =
{
    { "w-fit", 0, 7, 6, 0, 0, 16, "61006200630064006500660000005555" },
    { "w-one", 0, 1, -1, ERANGE, 1, 16, "00005555555555555555555555555555" },
    { "w-trunc", 0, 5, -1, ERANGE, 1, 16, "00006200630064000000555555555555" },
    { "ww-fit", 1, 7, 1, 0, 0, 16, "61000000555555555555555555555555" },
    { "ww-one", 1, 1, -1, ERANGE, 1, 16, "00005555555555555555555555555555" },
    { "ww-trunc", 1, 5, 1, 0, 0, 16, "61000000555555555555555555555555" },
    { "w-zero", 0, 0, -1, EINVAL, 1, 16, "55555555555555555555555555555555" },
};

static unsigned int hexval(const char *hex, int idx)
{
    unsigned int hi = (unsigned int)hex[idx * 2];
    unsigned int lo = (unsigned int)hex[idx * 2 + 1];
    hi = hi >= 'a' ? hi - 'a' + 10 : hi - '0';
    lo = lo >= 'a' ? lo - 'a' + 10 : lo - '0';
    return (hi << 4) | lo;
}

START_TEST(sprintfs)
{
    unsigned int Index;
    int i;

    setlocale(LC_ALL, "C");
    _set_invalid_parameter_handler(CountIph);

    for (Index = 0; Index < ARRAYSIZE(SsCases); ++Index)
    {
        const SS_CASE *Row = &SsCases[Index];
        char buf[32];
        int ret;

        memset(buf, 'U', sizeof(buf));
        errno = 0;
        IphCount = 0;
        if (Row->Kind == 0)
            ret = sprintf_s(buf, Row->BufSize, Row->Format,
                            strstr(Row->Name, "empty-input") ? "" : "abcdef");
        else if (Row->Kind == 1)
            ret = sprintf_s(buf, Row->BufSize, Row->Format,
                            strstr(Row->Name, "neg") ? -123456 : 123456);
        else if (Row->Kind == 2)
        {
            /* multi-conversion rows carry their arguments in the tag:
               fit uses ("abc",123), trunc-second ("abc",123), trunc-first ("abcdef",123) */
            if (strstr(Row->Name, "first"))
                ret = sprintf_s(buf, Row->BufSize, Row->Format, "abcdef", 123);
            else
                ret = sprintf_s(buf, Row->BufSize, Row->Format, "abc", 123);
        }
        else
            ret = sprintf_s(buf, Row->BufSize, Row->Format, "x");

        ok(ret == Row->Ret, "sprintfs %s: ret=%d expected %d\n", Row->Name, ret, Row->Ret);
        ok(errno == Row->Error, "sprintfs %s: errno=%d expected %d\n",
           Row->Name, errno, Row->Error);
        ok(IphCount == Row->Iph, "sprintfs %s: iph=%d expected %d\n",
           Row->Name, IphCount, Row->Iph);
        for (i = 0; i < Row->OutLen; i++)
            ok((unsigned char)buf[i] == hexval(Row->Out, i),
               "sprintfs %s: byte%d=%02x expected %02x\n",
               Row->Name, i, (unsigned char)buf[i], hexval(Row->Out, i));
    }

    for (Index = 0; Index < ARRAYSIZE(SwsCases); ++Index)
    {
        const SWS_CASE *Row = &SwsCases[Index];
        wchar_t buf[16];
        unsigned char raw[32];
        int ret;

        memset(buf, 0x55, sizeof(buf));
        errno = 0;
        IphCount = 0;
        if (Row->WideSrc)
            ret = swprintf_s(buf, Row->Count, L"%s", L"abcdef");
        else
            ret = swprintf_s(buf, Row->Count, L"%hs", "abcdef");
        memcpy(raw, buf, sizeof(raw));

        ok(ret == Row->Ret, "swsprintfs %s: ret=%d expected %d\n", Row->Name, ret, Row->Ret);
        ok(errno == Row->Error, "swsprintfs %s: errno=%d expected %d\n",
           Row->Name, errno, Row->Error);
        ok(IphCount == Row->Iph, "swsprintfs %s: iph=%d expected %d\n",
           Row->Name, IphCount, Row->Iph);
        for (i = 0; i < Row->OutLen; i++)
            ok(raw[i] == hexval(Row->Out, i),
               "swsprintfs %s: byte%d=%02x expected %02x\n",
               Row->Name, i, raw[i], hexval(Row->Out, i));
    }
}
