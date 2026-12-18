/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pins the printf floating-point formatting results of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <errno.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* Every expectation in this test was measured on Windows 11 (probe printf_fp_probe,
   round x110). Inputs are bit-exact doubles so no x87/extended-precision artifact
   can perturb the pins. */

typedef struct
{
    const char *Fmt;
    unsigned long long InputBits;
    int Ret;
    int Errno;
    const char *Out;
} PF_ROW;

static const PF_ROW PfRows[] =
{
    { "%f", 0x3FF8000000000000ULL, 8, 0, "1.500000" }, /* f-basic */
    { "%f", 0x0000000000000000ULL, 8, 0, "0.000000" }, /* f-zero */
    { "%f", 0x8000000000000000ULL, 9, 0, "-0.000000" }, /* f-negzero */
    { "%f", 0xC002000000000000ULL, 9, 0, "-2.250000" }, /* f-neg */
    { "%f", 0x3FD5555555555555ULL, 8, 0, "0.333333" }, /* f-third */
    { "%.0f", 0x3FE0000000000000ULL, 1, 0, "1" }, /* f-half-even-down */
    { "%.0f", 0x3FF8000000000000ULL, 1, 0, "2" }, /* f-half-even-up */
    { "%.0f", 0x4004000000000000ULL, 1, 0, "3" }, /* f-half-even-2 */
    { "%.0f", 0x400C000000000000ULL, 1, 0, "4" }, /* f-half-even-3 */
    { "%.0f", 0xBFE0000000000000ULL, 2, 0, "-1" }, /* f-half-neg */
    { "%.1f", 0x3FD0000000000000ULL, 3, 0, "0.3" }, /* f-p1 */
    { "%.1f", 0x3FD6666666666666ULL, 3, 0, "0.3" }, /* f-p1up */
    { "%.2f", 0x3FC0000000000000ULL, 4, 0, "0.13" }, /* f-p2exact */
    { "%.15f", 0x3FB999999999999AULL, 17, 0, "0.100000000000000" }, /* f-p15 */
    { "%.17f", 0x3FB999999999999AULL, 19, 0, "0.10000000000000001" }, /* f-p17 */
    { "%f", 0x7E37E43C8800759CULL, 308, 0, "100000000000000005250476025520442024870446858110815915491585411551180245798890819578637137508044"
        "786404370444383288387817694252323536043057564479218478670698284838720092657580373783023379478809"
        "005936895323497079994508111903896764088007465274278014249457925878882005684283811566947219638686"
        "5459400540160.000000" }, /* f-big */
    { "%f", 0x7FEFFFFFFFFFFFFFULL, 316, 0, "179769313486231570814527423731704356798070567525844996598917476803157260780028538760589558632766"
        "878171540458953514382464234321326889464182768467546703537516986049910576551282076245490090389328"
        "944075868508455133942304583236903222948165808559332123348274797826204144723168738177180919299881"
        "250404026184124858368.000000" }, /* f-max */
    { "%f", 0x3E7AD7F29ABCAF48ULL, 8, 0, "0.000000" }, /* f-small */
    { "%f", 0x0000000000000001ULL, 8, 0, "0.000000" }, /* f-denorm */
    { "%.320f", 0x0000000000000001ULL, 322, 0, "0.0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
        "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
        "000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000"
        "0000000000000000000000000000000000" }, /* f-mindenorm */
    { "%e", 0x3FF8000000000000ULL, 12, 0, "1.500000e+00" }, /* e-basic */
    { "%e", 0x3FD5555555555555ULL, 12, 0, "3.333333e-01" }, /* e-third */
    { "%e", 0x0000000000000000ULL, 12, 0, "0.000000e+00" }, /* e-zero */
    { "%e", 0x7E37E43C8800759CULL, 13, 0, "1.000000e+300" }, /* e-big */
    { "%e", 0x01A56E1FC2F8F359ULL, 13, 0, "1.000000e-300" }, /* e-small */
    { "%.17e", 0x3FB999999999999AULL, 23, 0, "1.00000000000000006e-01" }, /* e-p17 */
    { "%.0e", 0x3FE0000000000000ULL, 5, 0, "5e-01" }, /* e-half */
    { "%.0e", 0x3FF8000000000000ULL, 5, 0, "2e+00" }, /* e-half2 */
    { "%e", 0x3EE4F8B588E368F1ULL, 12, 0, "1.000000e-05" }, /* e-exp-width */
    { "%g", 0x3FF8000000000000ULL, 3, 0, "1.5" }, /* g-basic */
    { "%g", 0x3FF8000000000000ULL, 3, 0, "1.5" }, /* g-trail */
    { "%g", 0x4059000000000000ULL, 3, 0, "100" }, /* g-int */
    { "%g", 0x3EE4F8B588E368F1ULL, 5, 0, "1e-05" }, /* g-small5 */
    { "%g", 0x3F1A36E2EB1C432DULL, 6, 0, "0.0001" }, /* g-small4 */
    { "%g", 0x412E848000000000ULL, 5, 0, "1e+06" }, /* g-big6 */
    { "%g", 0x40F86A0000000000ULL, 6, 0, "100000" }, /* g-big5 */
    { "%g", 0x3FD5555555555555ULL, 8, 0, "0.333333" }, /* g-third */
    { "%.1g", 0x3FC3333333333333ULL, 3, 0, "0.1" }, /* g-p1 */
    { "%#g", 0x3FF8000000000000ULL, 7, 0, "1.50000" }, /* g-hash */
    { "%g", 0x0000000000000000ULL, 1, 0, "0" }, /* g-zero */
    { "%a", 0x3FF8000000000000ULL, 20, 0, "0x1.8000000000000p+0" }, /* a-basic */
    { "%a", 0x3FF0000000000000ULL, 20, 0, "0x1.0000000000000p+0" }, /* a-one */
    { "%a", 0x3FD5555555555555ULL, 20, 0, "0x1.5555555555555p-2" }, /* a-third */
    { "%.0a", 0x3FF8000000000000ULL, 6, 0, "0x2p+0" }, /* a-p0 */
    { "%.1a", 0x3FF8000000000000ULL, 8, 0, "0x1.8p+0" }, /* a-p1 */
    { "%.13a", 0x3FF8000000000000ULL, 20, 0, "0x1.8000000000000p+0" }, /* a-p13 */
    { "%a", 0x0000000000000001ULL, 23, 0, "0x0.0000000000001p-1022" }, /* a-denorm */
    { "%a", 0x0000000000000000ULL, 20, 0, "0x0.0000000000000p+0" }, /* a-zero */
    { "%a", 0x8000000000000000ULL, 21, 0, "-0x0.0000000000000p+0" }, /* a-negzero */
    { "%a", 0x7FEFFFFFFFFFFFFFULL, 23, 0, "0x1.fffffffffffffp+1023" }, /* a-max */
    { "%a", 0x0010000000000000ULL, 23, 0, "0x1.0000000000000p-1022" }, /* a-minnorm */
    { "%A", 0x3FF8000000000000ULL, 20, 0, "0X1.8000000000000P+0" }, /* A-upper */
    { "%f", 0x7FF0000000000000ULL, 3, 0, "inf" }, /* f-inf */
    { "%f", 0xFFF0000000000000ULL, 4, 0, "-inf" }, /* f-neginf */
    { "%e", 0x7FF0000000000000ULL, 3, 0, "inf" }, /* e-inf */
    { "%g", 0x7FF0000000000000ULL, 3, 0, "inf" }, /* g-inf */
    { "%a", 0x7FF0000000000000ULL, 3, 0, "inf" }, /* a-inf */
    { "%f", 0x7FF8000000000000ULL, 3, 0, "nan" }, /* f-nan */
    { "%f", 0xFFF8000000000000ULL, 9, 0, "-nan(ind)" }, /* f-negnan */
    { "%f", 0x7FF8000000000001ULL, 3, 0, "nan" }, /* f-nanpl */
#if defined(_M_IX86)
    /* x87 transit quiets the signaling input before conversion */
    { "%f", 0x7FF0000000000001ULL, 3, 0, "nan" }, /* f-snan */
#else
    { "%f", 0x7FF0000000000001ULL, 9, 0, "nan(snan)" }, /* f-snan */
#endif
    { "%f", 0x7FFFFFFFFFFFFFFFULL, 3, 0, "nan" }, /* f-nanmax */
    { "%e", 0x7FF8000000000000ULL, 3, 0, "nan" }, /* e-nan */
    { "%g", 0x7FF8000000000000ULL, 3, 0, "nan" }, /* g-nan */
    { "%a", 0x7FF8000000000000ULL, 3, 0, "nan" }, /* a-nan */
    { "%+f", 0x3FF8000000000000ULL, 9, 0, "+1.500000" }, /* f-plus */
    { "%+f", 0x0000000000000000ULL, 9, 0, "+0.000000" }, /* f-plus0 */
    { "%+f", 0x8000000000000000ULL, 9, 0, "-0.000000" }, /* f-plusnegzero */
    { "% f", 0x3FF8000000000000ULL, 9, 0, " 1.500000" }, /* f-space */
    { "%12.2f", 0x3FF8000000000000ULL, 12, 0, "        1.50" }, /* f-width */
    { "%-12.2f|", 0x3FF8000000000000ULL, 13, 0, "1.50        |" }, /* f-left */
    { "%012.2f", 0x3FF8000000000000ULL, 12, 0, "000000001.50" }, /* f-zeropad */
    { "%012.2f", 0xBFF8000000000000ULL, 12, 0, "-00000001.50" }, /* f-zeropadneg */
    { "%012f", 0x7FF0000000000000ULL, 12, 0, "         inf" }, /* f-zeropadinf */
    { "%012f", 0x7FF8000000000000ULL, 12, 0, "         nan" }, /* f-zeropadnan */
};

START_TEST(printf_fp)
{
    size_t i;

    for (i = 0; i < sizeof(PfRows) / sizeof(PfRows[0]); i++)
    {
        const PF_ROW *Row = &PfRows[i];
        char Buf[2048];
        double Value;
        int Ret;
        int ErrorAfter;

        memcpy(&Value, &Row->InputBits, 8);
        memset(Buf, 0xAA, sizeof(Buf));
        errno = 0;
        Ret = sprintf(Buf, Row->Fmt, Value);
        ErrorAfter = errno;
        ok(Ret == Row->Ret, "pf[%d] fmt=%s: ret=%d expected %d\n",
           (int)i, Row->Fmt, Ret, Row->Ret);
        ok(ErrorAfter == Row->Errno, "pf[%d] fmt=%s: errno=%d expected %d\n",
           (int)i, Row->Fmt, ErrorAfter, Row->Errno);
        if (Ret >= 0)
            ok(strcmp(Buf, Row->Out) == 0, "pf[%d] fmt=%s: out=[%s] expected [%s]\n",
               (int)i, Row->Fmt, Buf, Row->Out);
    }
}

