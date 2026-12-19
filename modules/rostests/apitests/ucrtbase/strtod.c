/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Pins the strtod/strtof rounding and boundary results of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Every expectation in this test was measured on Windows 11 (probe strtod_probe,
   round x116/x117/x118). Results are pinned bit-exact: the parsed value as its
   IEEE-754 bit pattern, errno after the call, and the end-pointer offset.
   numeric_float.c already pins the parsing syntax, range and special-value
   behavior, so this test pins only what it does not cover:

   - the rounding rule for exact-halfway inputs: the decimal exact tie
     0.50000000000000011102230246251565404236316680908203125 (0.5 + 2^-53)
     rounds away from zero to 0x3fe0000000000001, while the hexadecimal exact
     tie 0x1.00000000000008p0 (1.0 + 2^-53) rounds down to 1.0; the slightly
     above and below neighbors of the decimal tie round to their own side
   - the decimal normal/denormal transition around 2.2250738585072011e-308:
     ...2010 and ...2009 stay denormal, ...2011 is the last denormal decimal
     and ...2012 the first normal one, ...2014 is exactly the minimum normal
   - 1.7976931348623158e308, one decimal digit above the exact DBL_MAX text,
     still rounds back into range without ERANGE
   - the nan(snan) and nan(ind) keywords produce bit patterns of their own:
     0x7ff8000000000001 and the negative 0xfff8000000000000 respectively */

typedef struct
{
    const char *Input;
    unsigned long long Bits;
    int Errno;
    int End;
} SD_ROW;

static const SD_ROW SdRows[] =
{
    { "0.500000000000000166533453693773481063544750213623046875", 0x3FE0000000000002ULL, 0, 56 }, /* halfway-plus */
    { "0.50000000000000011102230246251565404236316680908203125", 0x3FE0000000000001ULL, 0, 55 }, /* halfway-exact */
    { "0.500000000000000055511151231257827021181583404541015625", 0x3FE0000000000000ULL, 0, 56 }, /* halfway-minus */
    { "2.2250738585072011e-308", 0x000FFFFFFFFFFFFFULL, 0, 23 }, /* jdk-boundary */
    { "2.2250738585072012e-308", 0x0010000000000000ULL, 0, 23 }, /* jdk-above */
    { "2.2250738585072010e-308", 0x000FFFFFFFFFFFFFULL, 0, 23 }, /* jdk-below */
    { "1.0000000000000002", 0x3FF0000000000001ULL, 0, 18 }, /* just-over-1 */
    { "0.9999999999999999", 0x3FEFFFFFFFFFFFFFULL, 0, 18 }, /* just-under-1 */
    { "1.7976931348623157e308", 0x7FEFFFFFFFFFFFFFULL, 0, 22 }, /* max-exact */
    { "1.7976931348623158e308", 0x7FEFFFFFFFFFFFFFULL, 0, 22 }, /* max-plus */
    { "2.2250738585072014e-308", 0x0010000000000000ULL, 0, 23 }, /* min-norm */
    { "2.2250738585072009e-308", 0x000FFFFFFFFFFFFFULL, 0, 23 }, /* subnorm-boundary */
#if defined(_M_IX86)
    /* x86 quiets the signaling NaN when the x87 FPU loads it */
    { "nan(snan)", 0x7FF8000000000001ULL, 0, 9 }, /* nan-snan */
#else
    { "nan(snan)", 0x7FF0000000000001ULL, 0, 9 }, /* nan-snan */
#endif
    { "nan(ind)", 0xFFF8000000000000ULL, 0, 8 }, /* nan-ind */
    { "nan(qnan)", 0x7FFFFFFFFFFFFFFFULL, 0, 9 }, /* nan-qnan */
    { "0x1.00000000000008p0", 0x3FF0000000000000ULL, 0, 20 }, /* hex-exact-half */
};

typedef struct
{
    const char *Input;
    unsigned int Bits;
    int Errno;
    int End;
} SF_ROW;

static const SF_ROW SfRows[] =
{
    { "0.500000059604644775390625", 0x3F000001U, 0, 26 }, /* f-halfway */
    { "3.4028235e38", 0x7F7FFFFFU, 0, 12 }, /* f-max */
};

START_TEST(strtod)
{
    size_t i;

    for (i = 0; i < sizeof(SdRows) / sizeof(SdRows[0]); i++)
    {
        const SD_ROW *Row = &SdRows[i];
        char *End = NULL;
        double Value;
        unsigned long long Bits;
        int ErrorAfter;

        errno = 0;
        Value = strtod(Row->Input, &End);
        ErrorAfter = errno;
        memcpy(&Bits, &Value, 8);
        ok(Bits == Row->Bits, "sd[%d] [%s]: bits=%016llx expected %016llx\n",
           (int)i, Row->Input, Bits, Row->Bits);
        ok(ErrorAfter == Row->Errno, "sd[%d] [%s]: errno=%d expected %d\n",
           (int)i, Row->Input, ErrorAfter, Row->Errno);
        ok(End - Row->Input == Row->End, "sd[%d] [%s]: end=%ld expected %d\n",
           (int)i, Row->Input, (long)(End - Row->Input), Row->End);
    }

    for (i = 0; i < sizeof(SfRows) / sizeof(SfRows[0]); i++)
    {
        const SF_ROW *Row = &SfRows[i];
        char *End = NULL;
        float Value;
        unsigned int Bits;
        int ErrorAfter;

        errno = 0;
        Value = strtof(Row->Input, &End);
        ErrorAfter = errno;
        memcpy(&Bits, &Value, 4);
        ok(Bits == Row->Bits, "sf[%d] [%s]: bits=%08x expected %08x\n",
           (int)i, Row->Input, Bits, Row->Bits);
        ok(ErrorAfter == Row->Errno, "sf[%d] [%s]: errno=%d expected %d\n",
           (int)i, Row->Input, ErrorAfter, Row->Errno);
        ok(End - Row->Input == Row->End, "sf[%d] [%s]: end=%ld expected %d\n",
           (int)i, Row->Input, (long)(End - Row->Input), Row->End);
    }
}

