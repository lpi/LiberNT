/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pins printf integer conversion results of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <stdio.h>
#include <string.h>

/* Every expectation in this test was measured on Windows 11 (probe printi_probe,
   rounds x151/x152). The rows pin the integer conversion interaction matrix that
   stdio_format_out.c does not cover: precision zero with value zero produces an
   empty output except under %#o, a precision suppresses the zero flag, the sign
   forcing flags interact with zero padding ahead of the digits, the hash flag is
   silently consumed on the conversions it does not belong to, %hd and %hhd
   truncate then sign-extend, negative inputs render their two-complement bit
   pattern through %u/%o/%x, and width applies to %c including zero padding. */

typedef struct _PRINTI_INT_CASE
{
    const char *Name;
    const char *Format;
    int Value;
    int ExpectedRet;
    const char *Expected;
} PRINTI_INT_CASE;

typedef struct _PRINTI_UINT_CASE
{
    const char *Name;
    const char *Format;
    unsigned int Value;
    int ExpectedRet;
    const char *Expected;
} PRINTI_UINT_CASE;

typedef struct _PRINTI_LL_CASE
{
    const char *Name;
    const char *Format;
    long long Value;
    int ExpectedRet;
    const char *Expected;
} PRINTI_LL_CASE;

static const PRINTI_INT_CASE int_cases[] =
{
    { "prec0-zero", "%.0d", 0, 0, "" },
    { "prec3-zero", "%.3d", 0, 3, "000" },
    { "zero-width-prec0-zero", "%5.0d", 0, 5, "     " },
    { "zeropad-prec0-zero", "%05.0d", 0, 5, "     " },
    { "zero-prec3-pos", "%08.3d", 5, 8, "     005" },
    { "zero-prec3-neg", "%08.3d", -5, 8, "    -005" },
    { "zero-noprec-pos", "%08d", 5, 8, "00000005" },
    { "zero-noprec-neg", "%08d", -5, 8, "-0000005" },
    { "plus-prec3", "%+.3d", 5, 4, "+005" },
    { "plus-width8-prec3", "%+8.3d", 5, 8, "    +005" },
    { "plus-zero8", "%+08d", 5, 8, "+0000005" },
    { "plus-zero8-neg", "%+08d", -5, 8, "-0000005" },
    { "space-zero8", "% 08d", 5, 8, " 0000005" },
    { "space-plus", "% +d", 5, 2, "+5" },
    { "minus-plus-width8", "%-+8d|", 5, 9, "+5      |" },
    { "minus-zero-width8", "%-08d|", 5, 9, "5       |" },
    { "intmin", "%d", (int)0x80000000, 11, "-2147483648" },
    { "intmax", "%d", 0x7fffffff, 10, "2147483647" },
    { "neg1-x-as-d", "%x", -1, 8, "ffffffff" },
    { "hd-trunc", "%hd", 0x12345678, 5, "22136" },
    { "hhd-trunc", "%hhd", 0x12345678, 3, "120" },
    { "hd-signext", "%hd", 0xffff8000, 6, "-32768" },
    { "hhd-signext", "%hhd", 0xffffff80, 4, "-128" },
    { "neg1-o", "%o", -1, 11, "37777777777" },
    { "neg123-o", "%o", -123, 11, "37777777605" },
    { "neg123-x", "%x", -123, 8, "ffffff85" },
    { "neg123-X", "%X", -123, 8, "FFFFFF85" },
    { "neg123-u", "%u", -123, 10, "4294967173" },
    { "width1", "%1d", 5, 1, "5" },
    { "width0", "%0d", 5, 1, "5" },
    { "prec1-zero", "%.1d", 0, 1, "0" },
    { "i-vs-d", "%i", -42, 3, "-42" },
    { "c-width5", "%5c", 'A', 5, "    A" },
    { "c-minus-width5", "%-5c|", 'A', 6, "A    |" },
    { "c-zero-width5", "%05c", 'A', 5, "0000A" },
    { "width2-prec5", "%2.5d", 7, 5, "00007" },
    { "width8-prec5-neg", "%8.5d", -7, 8, "  -00007" },
    { "minus-width8-prec5-neg", "%-8.5d|", -7, 9, "-00007  |" },
};

static const PRINTI_UINT_CASE uint_cases[] =
{
    { "prec0-zero-u", "%.0u", 0u, 0, "" },
    { "prec0-zero-x", "%.0x", 0u, 0, "" },
    { "hash-prec0-zero-x", "%#.0x", 0u, 0, "" },
    { "hash-prec0-zero-o", "%#.0o", 0u, 1, "0" },
    { "hash-X", "%#X", 0xabu, 4, "0XAB" },
    { "hash-x-zero", "%#x", 0u, 1, "0" },
    { "hash-o", "%#o", 8u, 3, "010" },
    { "hash-o-zero", "%#o", 0u, 1, "0" },
    { "hash-prec3-o", "%#.3o", 8u, 3, "010" },
    { "hash-zero8-x", "%#08x", 0xabu, 8, "0x0000ab" },
    { "hash-u", "%#u", 5u, 1, "5" },
    { "hash-d", "%#d", 5u, 1, "5" },
    { "intmin-u", "%u", 0x80000000u, 10, "2147483648" },
    { "intmin-d-as-u-bits", "%d", (int)0xffffffffu, 2, "-1" },
    { "uintmax-x", "%x", 0xffffffffu, 8, "ffffffff" },
    { "hx-trunc", "%hx", 0x12345678u, 4, "5678" },
    { "hhx-trunc", "%hhx", 0x12345678u, 2, "78" },
    { "prec10-x", "%.10x", 0xabu, 10, "00000000ab" },
    { "hash-width8-prec5-x", "%#8.5x", 0xabu, 8, " 0x000ab" },
    { "hash-minus-width8-prec5-x", "%#-8.5x|", 0xabu, 9, "0x000ab |" },
};

static const PRINTI_LL_CASE ll_cases[] =
{
    { "llmin", "%lld", (long long)0x8000000000000000ULL, 20, "-9223372036854775808" },
    { "llmax", "%lld", 0x7fffffffffffffffLL, 19, "9223372036854775807" },
    { "ll-neg1-x", "%llx", -1LL, 16, "ffffffffffffffff" },
    { "ll-prec20", "%.20lld", 5LL, 20, "00000000000000000005" },
    { "I64d", "%I64d", 0x7fffffffffffffffLL, 19, "9223372036854775807" },
    { "ll-width25", "%25lld", 5LL, 25, "                        5" },
};

START_TEST(printi)
{
    char Buffer[512];
    size_t i;

    for (i = 0; i < sizeof(int_cases) / sizeof(int_cases[0]); i++)
    {
        const PRINTI_INT_CASE *Row = &int_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Value);
        ok(Ret == Row->ExpectedRet, "printi-int[%d] %s fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Name, Row->Format, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printi-int[%d] %s fmt[%s]: "
           "out=[%s] expected [%s]\n",
           (int)i, Row->Name, Row->Format, Buffer, Row->Expected);
    }

    for (i = 0; i < sizeof(uint_cases) / sizeof(uint_cases[0]); i++)
    {
        const PRINTI_UINT_CASE *Row = &uint_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Value);
        ok(Ret == Row->ExpectedRet, "printi-uint[%d] %s fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Name, Row->Format, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printi-uint[%d] %s fmt[%s]: "
           "out=[%s] expected [%s]\n",
           (int)i, Row->Name, Row->Format, Buffer, Row->Expected);
    }

    for (i = 0; i < sizeof(ll_cases) / sizeof(ll_cases[0]); i++)
    {
        const PRINTI_LL_CASE *Row = &ll_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Value);
        ok(Ret == Row->ExpectedRet, "printi-ll[%d] %s fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Name, Row->Format, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printi-ll[%d] %s fmt[%s]: "
           "out=[%s] expected [%s]\n",
           (int)i, Row->Name, Row->Format, Buffer, Row->Expected);
    }
}
