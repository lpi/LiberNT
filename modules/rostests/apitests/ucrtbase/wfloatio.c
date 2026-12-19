/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pins wide float swprintf/swscanf results of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>

/* Every expectation in this test was measured on Windows 11 (probe
   wfloatio_probe, rounds x129/x130), covering the wide rendering and
   parsing of the same floating-point rows the narrow printf2.c/scanfp.c
   tests pin. */

typedef struct
{
    const char *Format;
    unsigned long long Bits;
    int Ret;
    const char *Out;
} WFP_ROW;

static const WFP_ROW FRows[] =
{
    { "%f", 0x3FF8000000000000ULL, 8, "1.500000" }, /* basic-f */
    { "%a", 0x0000000000000001ULL, 23, "0x0.0000000000001p-1022" }, /* denorm-a */
    { "%.0f", 0x3FE0000000000000ULL, 1, "1" }, /* halfway-exact */
    { "%#g", 0x3FF0000000000000ULL, 7, "1.00000" }, /* hash-g */
    { "%a", 0x3FF8000000000000ULL, 20, "0x1.8000000000000p+0" }, /* hex-a */
    { "%f", 0x7FF0000000000000ULL, 3, "inf" }, /* inf */
    { "%8f", 0x7FF0000000000000ULL, 8, "     inf" }, /* inf-width */
    { "%.17g", 0x7FEFFFFFFFFFFFFFULL, 23, "1.7976931348623157e+308" }, /* max17 */
    { "%+-9.2f|", 0xC008000000000000ULL, 10, "-3.00    |" }, /* minus-plus */
    { "%f", 0x7FFFFFFFFFFFFFFFULL, 3, "nan" }, /* nan */
    { "%f", 0xFFF8000000000000ULL, 9, "-nan(ind)" }, /* nan-ind */
    { "%f", 0x8000000000000000ULL, 9, "-0.000000" }, /* neg-zero */
    { "%.0e", 0x4004000000000000ULL, 5, "3e+00" }, /* prec0-e-25 */
#if defined(_M_IX86)
    { "%f", 0x7FF0000000000001ULL, 3, "nan" }, /* snan */
#else
    { "%f", 0x7FF0000000000001ULL, 9, "nan(snan)" }, /* snan */
#endif
    { "%f", 0x3FB999999999999AULL, 8, "0.100000" }, /* tenth */
    { "%.0f", 0x3FE0000000000000ULL, 1, "1" }, /* tie-05 */
    { "%.0f", 0x4004000000000000ULL, 1, "3" }, /* tie-25 */
    { "%.0f", 0x400C000000000000ULL, 1, "4" }, /* tie-35 */
    { "%012.3f", 0x3FF8000000000000ULL, 12, "00000001.500" }, /* width-zero */
};

typedef struct
{
    const char *Input;
    const char *Format;
    int Ret;
    unsigned long long Bits;
    int Errno;
    int N;
} WSD_ROW;

static const WSD_ROW SRows[] =
{
    { "1.5x", "%lf", 1, 0x3FF8000000000000ULL, 0, 3 }, /* sd-basic */
    { "", "%lf", -1, 0xC08F380000000000ULL, 0, -77 }, /* sd-empty */
    { "1ex", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* sd-exp-inval */
    { "abc", "%lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* sd-garbage */
    { "0.50000000000000011102230246"
        "251565404236316680908203125x", "%lf", 1, 0x3FE0000000000001ULL, 0, 55 }, /* sd-halfway */
    { "0x1.8p+0x", "%lf", 1, 0x3FF8000000000000ULL, 0, 8 }, /* sd-hex */
    { "0x1.00000000000008p0x", "%lf", 1, 0x3FF0000000000000ULL, 0, 20 }, /* sd-hex-half */
    { "infx", "%lf", 1, 0x7FF0000000000000ULL, 0, 3 }, /* sd-inf */
    { "2.2250738585072011e-308x", "%lf", 1, 0x000FFFFFFFFFFFFFULL, 0, 23 }, /* sd-jdk */
    { "nanx", "%lf", 1, 0x7FFFFFFFFFFFFFFFULL, 0, 3 }, /* sd-nan */
    { "nan(snan)x", "%lf", 1, 0x7FF0000000000001ULL, 0, 9 }, /* sd-nan-snan */
    { "1e309x", "%lf", 1, 0x7FF0000000000000ULL, 0, 5 }, /* sd-overflow */
    { "0.1x", "%lf", 1, 0x3FB999999999999AULL, 0, 3 }, /* sd-tenth */
    { "1e-400x", "%lf", 1, 0x0000000000000000ULL, 0, 6 }, /* sd-underflow */
    { "nan(snan)x", "%5lf", 0, 0xC08F380000000000ULL, 0, -77 }, /* sd-width-nan */
};

static void Widen(wchar_t *Out, const char *In, size_t Count)
{
    size_t i;

    for (i = 0; i < Count - 1 && In[i]; i++)
        Out[i] = (unsigned char)In[i];
    Out[i] = 0;
}

START_TEST(wfloatio)
{
    wchar_t WideFmt[64];
    wchar_t WideIn[128];
    wchar_t Buffer[512];
    char Narrow[512];
    size_t i;
    size_t k;

    for (i = 0; i < sizeof(FRows) / sizeof(FRows[0]); i++)
    {
        const WFP_ROW *Row = &FRows[i];
        double Value;
        int Ret;

        memcpy(&Value, &Row->Bits, 8);
        Widen(WideFmt, Row->Format, sizeof(WideFmt) / sizeof(WideFmt[0]));
        memset(Buffer, 0, sizeof(Buffer));
        Ret = swprintf(Buffer, sizeof(Buffer) / sizeof(Buffer[0]) - 1, WideFmt, Value);
        for (k = 0; Buffer[k] && k < sizeof(Narrow) - 1; k++)
            Narrow[k] = (char)(Buffer[k] < 128 ? Buffer[k] : '?');
        Narrow[k] = 0;
        ok(Ret == Row->Ret, "wfp[%d] fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Format, Ret, Row->Ret);
        ok(strcmp(Narrow, Row->Out) == 0, "wfp[%d] fmt[%s]: out=[%s] expected [%s]\n",
           (int)i, Row->Format, Narrow, Row->Out);
    }

    for (i = 0; i < sizeof(SRows) / sizeof(SRows[0]); i++)
    {
        const WSD_ROW *Row = &SRows[i];
        double Value = -999.0;
        int N = -77;
        int Ret;
        int ErrorAfter;
        unsigned long long Bits;

        Widen(WideFmt, Row->Format, sizeof(WideFmt) / sizeof(WideFmt[0]) - 3);
        wcscat(WideFmt, L"%n");
        Widen(WideIn, Row->Input, sizeof(WideIn) / sizeof(WideIn[0]));
        errno = 0;
        Ret = swscanf(WideIn, WideFmt, &Value, &N);
        ErrorAfter = errno;
        memcpy(&Bits, &Value, 8);
        ok(Ret == Row->Ret, "wsd[%d] [%s]: ret=%d expected %d\n",
           (int)i, Row->Input, Ret, Row->Ret);
        ok(Bits == Row->Bits, "wsd[%d] [%s]: bits=%016llx expected %016llx\n",
           (int)i, Row->Input, Bits, Row->Bits);
        ok(ErrorAfter == Row->Errno, "wsd[%d] [%s]: errno=%d expected %d\n",
           (int)i, Row->Input, ErrorAfter, Row->Errno);
        ok(N == Row->N, "wsd[%d] [%s]: n=%d expected %d\n",
           (int)i, Row->Input, N, Row->N);
    }
}

