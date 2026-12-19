/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pins printf flag/width/precision float rendering and %p of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Every expectation in this test was measured on Windows 11 (probe printf2_probe,
   rounds x125/x126). printf_fp.c pins the conversion digits themselves; this
   test pins their interaction with the format flags: -0.0 keeps its sign even
   under %+f, %#g keeps the trailing zeros %g would strip, %#.0f and %#.0e keep
   the decimal point, inf and nan ignore precision and pad with spaces under
   width, and %p renders zero-padded uppercase hex of the pointer width. */

typedef struct
{
    const char *Format;
    unsigned long long Bits;
    int Ret;
    const char *Out;
} P2D_ROW;

static const P2D_ROW DRows[] =
{
    { "%#a", 0x3FF8000000000000ULL, 20, "0x1.8000000000000p+0" }, /* hash-a */
    { "%#.0e", 0x3FF0000000000000ULL, 6, "1.e+00" }, /* hash-e-zero */
    { "%#.0f", 0x3FF0000000000000ULL, 2, "1." }, /* hash-f-zero */
    { "%#g", 0x3FF0000000000000ULL, 7, "1.00000" }, /* hash-g */
    { "%#g", 0x4059000000000000ULL, 7, "100.000" }, /* hash-g-trail */
    { "%.3f", 0x7FF0000000000000ULL, 3, "inf" }, /* inf-prec */
    { "%8f", 0x7FF0000000000000ULL, 8, "     inf" }, /* inf-width */
    { "%-8f|", 0x7FF0000000000000ULL, 9, "inf     |" }, /* inf-width-minus */
    { "%-20.3f|", 0x3FF8000000000000ULL, 21, "1.500               |" }, /* minus-width20 */
    { "%.3e", 0x7FFFFFFFFFFFFFFFULL, 3, "nan" }, /* nan-prec */
    { "%8f", 0x7FFFFFFFFFFFFFFFULL, 8, "     nan" }, /* nan-width */
    { "%a", 0x8000000000000000ULL, 21, "-0x0.0000000000000p+0" }, /* neg-zero-a */
    { "%e", 0x8000000000000000ULL, 13, "-0.000000e+00" }, /* neg-zero-e */
    { "%f", 0x8000000000000000ULL, 9, "-0.000000" }, /* neg-zero-f */
    { "%g", 0x8000000000000000ULL, 2, "-0" }, /* neg-zero-g */
    { "%+f", 0x8000000000000000ULL, 9, "-0.000000" }, /* plus-neg-zero */
    { "%+20.3f", 0x3FF8000000000000ULL, 20, "              +1.500" }, /* plus-width20 */
    { "%.0e", 0x3FE0000000000000ULL, 5, "5e-01" }, /* prec0-e-05 */
    { "%.0e", 0x3FF8000000000000ULL, 5, "2e+00" }, /* prec0-e-15 */
    { "%.0e", 0x4004000000000000ULL, 5, "3e+00" }, /* prec0-e-25 */
    { "%.0e", 0x4008000000000000ULL, 5, "3e+00" }, /* prec0-e-35 */
    { "%.0g", 0x3FF8000000000000ULL, 1, "2" }, /* prec0-g */
    { "%.1g", 0x405EDD2F1A9FBE77ULL, 5, "1e+02" }, /* prec1-g */
    { "%.17g", 0x7FEFFFFFFFFFFFFFULL, 23, "1.7976931348623157e+308" }, /* prec17-max */
    { "%.17g", 0x3FD5555555555555ULL, 19, "0.33333333333333331" }, /* prec17-third */
    { "%g", 0x3EB0C6F7A0B5ED8DULL, 5, "1e-06" }, /* prec6-g-small */
    { "%g", 0x0000000000000001ULL, 12, "4.94066e-324" }, /* prec6-g-tiny */
    { "% .3f", 0x3FF8000000000000ULL, 6, " 1.500" }, /* space-width20 */
    { "%20.3f", 0x3FF8000000000000ULL, 20, "               1.500" }, /* width20-prec3 */
    { "%020.3f", 0x3FF8000000000000ULL, 20, "0000000000000001.500" }, /* zero-width20 */
};

typedef struct
{
    const char *Format;
    uintptr_t Input;
    int Ret;
    const char *Out;
} P2P_ROW;

static const P2P_ROW PRows[] =
{
#if defined(_M_IX86)
    { "%p", (uintptr_t)0, 8, "00000000" }, /* ptr-null */
#else
    { "%p", (uintptr_t)0, 16, "0000000000000000" }, /* ptr-null */
#endif
#if defined(_M_IX86)
    { "%p", (uintptr_t)0x1234, 8, "00001234" }, /* ptr-small */
#else
    { "%p", (uintptr_t)0x1234, 16, "0000000000001234" }, /* ptr-small */
#endif
#if defined(_M_IX86)
    { "%p", (uintptr_t)0xdeadbeef, 8, "DEADBEEF" }, /* ptr-high */
#else
    { "%p", (uintptr_t)0xdeadbeef, 16, "00000000DEADBEEF" }, /* ptr-high */
#endif
#if defined(_M_IX86)
    { "%p", (uintptr_t)0x123456789abcdef0ULL, 8, "9ABCDEF0" }, /* ptr-64 */
#else
    { "%p", (uintptr_t)0x123456789abcdef0ULL, 16, "123456789ABCDEF0" }, /* ptr-64 */
#endif
};

START_TEST(printf2)
{
    char Buffer[512];
    size_t i;

    for (i = 0; i < sizeof(DRows) / sizeof(DRows[0]); i++)
    {
        const P2D_ROW *Row = &DRows[i];
        double Value;
        int Ret;

        memcpy(&Value, &Row->Bits, 8);
        memset(Buffer, 0, sizeof(Buffer));
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Value);
        ok(Ret == Row->Ret, "p2d[%d] fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Format, Ret, Row->Ret);
        ok(strcmp(Buffer, Row->Out) == 0, "p2d[%d] fmt[%s]: out=[%s] expected [%s]\n",
           (int)i, Row->Format, Buffer, Row->Out);
    }

    for (i = 0; i < sizeof(PRows) / sizeof(PRows[0]); i++)
    {
        const P2P_ROW *Row = &PRows[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, (void *)Row->Input);
        ok(Ret == Row->Ret, "p2p[%d] fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Format, Ret, Row->Ret);
        ok(strcmp(Buffer, Row->Out) == 0, "p2p[%d] fmt[%s]: out=[%s] expected [%s]\n",
           (int)i, Row->Format, Buffer, Row->Out);
    }
}

