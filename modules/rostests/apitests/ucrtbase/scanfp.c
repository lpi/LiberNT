/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-3.0-or-later (https://spdx.org/licenses/GPL-3.0-or-later)
 * PURPOSE:     Pins the scanf floating-point parsing results of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Every expectation in this test was measured on Windows 11 (probe scanfp_probe,
   rounds x121/x122). Each row pins the sscanf return count, the destination
   storage as its bit pattern, errno after the call, and the position a
   trailing %n writes. stdio_format_in.c already covers scanf conversion
   mechanics; this test pins the floating-point parsing itself:
   scanf never sets errno, not even ERANGE on overflow/underflow; an
   incomplete exponent or a width cut inside a keyword is a total failure
   of the conversion (return 0), while a width cut after a complete
   significand still converts the consumed prefix; hexadecimal float input
   is accepted by every floating conversion letter; nan(snan) produces the
   signaling bit pattern, and a %f conversion without the l prefix writes
   only four bytes into whatever storage it is given. */

typedef struct
{
    const char *Input;
    const char *Format;
    int Ret;
    unsigned long long Bits;
    int Errno;
    int N;
} SCD_ROW;

static const SCD_ROW DRows[] =
{
    { "1.5x", "%lf", 1, 0x3FF8000000000000ULL, 0, 3 }, /* basic */
    { "0.1x", "%lf", 1, 0x3FB999999999999AULL, 0, 3 }, /* tenth */
    { "0.333333333333333333333x", "%lf", 1, 0x3FD5555555555555ULL, 0, 23 }, /* third */
    { "-2.25x", "%lf", 1, 0xC002000000000000ULL, 0, 5 }, /* neg */
    { "  1.5x", "%lf", 1, 0x3FF8000000000000ULL, 0, 5 }, /* ws-lead */
    { "", "%lf", -1, 0xC08F380000000000ULL, 0, -77 }, /* empty */
    { "   ", "%lf", -1, 0xC08F380000000000ULL, 0, -77 }, /* ws-only */
    { "abc", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* garbage */
    { "1e3x", "%lf", 1, 0x408F400000000000ULL, 0, 3 }, /* exp */
    { "1ex", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* exp-inval */
    { "1e+x", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* exp-inval2 */
    { ".x", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* dot-only */
    { ".5x", "%lf", 1, 0x3FE0000000000000ULL, 0, 2 }, /* dot5 */
    { "1.x", "%lf", 1, 0x3FF0000000000000ULL, 0, 2 }, /* trail-dot */
    { "0.50000000000000011102230246"
        "251565404236316680908203125x", "%lf", 1, 0x3FE0000000000001ULL, 0, 55 }, /* halfway-exact */
    { "0.50000000000000016653345369"
        "3773481063544750213623046875x", "%lf", 1, 0x3FE0000000000002ULL, 0, 56 }, /* halfway-plus */
    { "0.50000000000000005551115123"
        "1257827021181583404541015625x", "%lf", 1, 0x3FE0000000000000ULL, 0, 56 }, /* halfway-minus */
    { "2.2250738585072011e-308x", "%lf", 1, 0x000FFFFFFFFFFFFFULL, 0, 23 }, /* jdk-boundary */
    { "2.2250738585072012e-308x", "%lf", 1, 0x0010000000000000ULL, 0, 23 }, /* jdk-above */
    { "2.2250738585072010e-308x", "%lf", 1, 0x000FFFFFFFFFFFFFULL, 0, 23 }, /* jdk-below */
    { "1.7976931348623157e308x", "%lf", 1, 0x7FEFFFFFFFFFFFFFULL, 0, 22 }, /* max-exact */
    { "1.7976931348623158e308x", "%lf", 1, 0x7FEFFFFFFFFFFFFFULL, 0, 22 }, /* max-plus */
    { "1e309x", "%lf", 1, 0x7FF0000000000000ULL, 0, 5 }, /* overflow */
    { "1e-400x", "%lf", 1, 0x0000000000000000ULL, 0, 6 }, /* underflow */
    { "2.4703282292062327e-324x", "%lf", 1, 0x0000000000000000ULL, 0, 23 }, /* denorm-half */
    { "0x1.8p+0x", "%lf", 1, 0x3FF8000000000000ULL, 0, 8 }, /* hex-basic */
    { "0x1.8x", "%lf", 1, 0x3FF8000000000000ULL, 0, 5 }, /* hex-nop */
    { "0x1.00000000000008p0x", "%lf", 1, 0x3FF0000000000000ULL, 0, 20 }, /* hex-exact-half */
    { "0xx", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* hex-invalid */
    { "0x1.8p+0x", "%la", 1, 0x3FF8000000000000ULL, 0, 8 }, /* hex-via-a */
    { "infx", "%lf", 1, 0x7FF0000000000000ULL, 0, 3 }, /* inf */
    { "infinityx", "%lf", 1, 0x7FF0000000000000ULL, 0, 8 }, /* infinity */
    { "INFx", "%lf", 1, 0x7FF0000000000000ULL, 0, 3 }, /* inf-caps */
    { "-infx", "%lf", 1, 0xFFF0000000000000ULL, 0, 4 }, /* inf-neg */
    { "inx", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* inf-part */
    { "nanx", "%lf", 1, 0x7FFFFFFFFFFFFFFFULL, 0, 3 }, /* nan */
    { "-nanx", "%lf", 1, 0xFFFFFFFFFFFFFFFFULL, 0, 4 }, /* nan-neg */
    { "nan(123)x", "%lf", 1, 0x7FFFFFFFFFFFFFFFULL, 0, 8 }, /* nan-payload */
    { "nan(snan)x", "%lf", 1, 0x7FF0000000000001ULL, 0, 9 }, /* nan-snan */
    { "nan(ind)x", "%lf", 1, 0xFFF8000000000000ULL, 0, 8 }, /* nan-ind */
    { "1e3x", "%2lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* width-mid-exp */
    { "1.5x", "%2lf", 1, 0x3FF0000000000000ULL, 0, 2 }, /* width-mid-dot */
    { "0x1.8p1x", "%5lf", 1, 0x3FF8000000000000ULL, 0, 5 }, /* width-hex */
    { "nan(snan)x", "%5lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* width-nan */
    { "infinityx", "%4lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* width-inf */
    { "1.5x", "%le", 1, 0x3FF8000000000000ULL, 0, 3 }, /* via-e */
    { "1.5x", "%lg", 1, 0x3FF8000000000000ULL, 0, 3 }, /* via-g */
    { "1.5x", "%lE", 1, 0x3FF8000000000000ULL, 0, 3 }, /* via-E */
    { "1.5x", "%lG", 1, 0x3FF8000000000000ULL, 0, 3 }, /* via-G */
    { "1.5x", "%la", 1, 0x3FF8000000000000ULL, 0, 3 }, /* plain-a */
    { "1.5x", "%f", 1, 0xC08F38003FC00000ULL, 0, 3 }, /* f-no-l */
    { "0x1.8p2x", "%a", 1, 0xC08F380040C00000ULL, 0, 7 }, /* a-hex-in */
};

typedef struct
{
    const char *Input;
    const char *Format;
    int Ret;
    unsigned int Bits;
    int Errno;
    int N;
} SCF_ROW;

static const SCF_ROW FRows[] =
{
    { "1.5x", "%f", 1, 0x3FC00000U, 0, 3 }, /* f-basic */
    { "0.1x", "%f", 1, 0x3DCCCCCDU, 0, 3 }, /* f-tenth */
    { "0.500000059604644775390625x", "%f", 1, 0x3F000001U, 0, 26 }, /* f-halfway */
    { "3.5e38x", "%f", 1, 0x7F800000U, 0, 6 }, /* f-overflow */
    { "1e-50x", "%f", 1, 0x00000000U, 0, 5 }, /* f-underflow */
    { "3.4028235e38x", "%f", 1, 0x7F7FFFFFU, 0, 12 }, /* f-max */
    { "0x1.8p+0x", "%f", 1, 0x3FC00000U, 0, 8 }, /* f-hex */
    { "nan(snan)x", "%f", 1, 0x7F800001U, 0, 9 }, /* f-nan-snan */
    { "nanx", "%f", 1, 0x7FFFFFFFU, 0, 3 }, /* f-nan */
    { "12.5x", "%3f", 1, 0x41400000U, 0, 3 }, /* f-width */
};

START_TEST(scanfp)
{
    size_t i;

    for (i = 0; i < sizeof(DRows) / sizeof(DRows[0]); i++)
    {
        const SCD_ROW *Row = &DRows[i];
        double Value = -999.0;
        int N = -77;
        int Ret;
        int ErrorAfter;
        unsigned long long Bits;
        char Format[64];

        snprintf(Format, sizeof(Format), "%s%%n", Row->Format);
        errno = 0;
        Ret = sscanf(Row->Input, Format, &Value, &N);
        ErrorAfter = errno;
        memcpy(&Bits, &Value, 8);
        ok(Ret == Row->Ret, "scd[%d] [%s]: ret=%d expected %d\n",
           (int)i, Row->Input, Ret, Row->Ret);
        ok(Bits == Row->Bits, "scd[%d] [%s]: bits=%016llx expected %016llx\n",
           (int)i, Row->Input, Bits, Row->Bits);
        ok(ErrorAfter == Row->Errno, "scd[%d] [%s]: errno=%d expected %d\n",
           (int)i, Row->Input, ErrorAfter, Row->Errno);
        ok(N == Row->N, "scd[%d] [%s]: n=%d expected %d\n",
           (int)i, Row->Input, N, Row->N);
    }

    for (i = 0; i < sizeof(FRows) / sizeof(FRows[0]); i++)
    {
        const SCF_ROW *Row = &FRows[i];
        float Value = -999.0f;
        int N = -77;
        int Ret;
        int ErrorAfter;
        unsigned int Bits;
        char Format[64];

        snprintf(Format, sizeof(Format), "%s%%n", Row->Format);
        errno = 0;
        Ret = sscanf(Row->Input, Format, &Value, &N);
        ErrorAfter = errno;
        memcpy(&Bits, &Value, 4);
        ok(Ret == Row->Ret, "scf[%d] [%s]: ret=%d expected %d\n",
           (int)i, Row->Input, Ret, Row->Ret);
        ok(Bits == Row->Bits, "scf[%d] [%s]: bits=%08x expected %08x\n",
           (int)i, Row->Input, Bits, Row->Bits);
        ok(ErrorAfter == Row->Errno, "scf[%d] [%s]: errno=%d expected %d\n",
           (int)i, Row->Input, ErrorAfter, Row->Errno);
        ok(N == Row->N, "scf[%d] [%s]: n=%d expected %d\n",
           (int)i, Row->Input, N, Row->N);
    }
}

