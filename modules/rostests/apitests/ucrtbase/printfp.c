/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pins the _sprintf_p positional formatting results of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Every expectation in this test was measured on Windows 11 (probe printfp_probe,
   rounds x133/x134/x135): positional arguments reorder, reuse and consume
   correctly including the *N$ width and precision forms, positional floats
   render like their narrow pinning counterparts, and plain conversions still
   work inside _sprintf_p. Referencing a position without the lower positions
   or mixing positional and non-positional conversions is an invalid parameter:
   the call invokes the invalid-parameter handler exactly once, returns -1 and
   writes nothing. Verified arch-uniform across x86 and amd64. */

static unsigned IphCalls;

static void __cdecl CountIph(const wchar_t *Expression,
                             const wchar_t *Function,
                             const wchar_t *File,
                             unsigned Line,
                             uintptr_t Reserved)
{
    ++IphCalls;
}

typedef struct
{
    const char *Format;
    int A;
    int B;
    int C;
    int Ret;
    const char *Out;
    unsigned Iph;
} PP3_ROW;

static const PP3_ROW Rows3[] =
{
    { "%3$d %2$d %1$d", 11, 22, 33, 8, "33 22 11", 0 }, /* reorder-321 */
    { "%1$d %2$d %3$d", 11, 22, 33, 8, "11 22 33", 0 }, /* reorder-123 */
    { "%1$d %1$d %2$d", 11, 22, 33, 8, "11 11 22", 0 }, /* reuse-arg */
    { "%3$d", 11, 22, 33, -1, "", 1 }, /* skip-arg */
    { "%2$d %1$d %3$d %1$d", 11, 22, 33, 11, "22 11 33 11", 0 }, /* mixed-order */
    { "%1$5d|", 7, 0, 0, 6, "    7|", 0 }, /* pos-width */
    { "%1$.3d", 7, 0, 0, 3, "007", 0 }, /* pos-prec */
    { "%1$*2$d|", 7, 5, 0, 6, "    7|", 0 }, /* pos-widthstar */
    { "%1$.*2$d", 7, 3, 0, 3, "007", 0 }, /* pos-precstar */
    { "%1$+05d|", 7, 0, 0, 6, "+0007|", 0 }, /* pos-flags */
    { "%d %d %d", 11, 22, 33, 8, "11 22 33", 0 }, /* plain-in-p */
    { "%1$d %d", 11, 22, 33, -1, "", 1 }, /* mixed-plain-pos */
    { "%1$c", 65, 0, 0, 1, "A", 0 }, /* pos-char */
    { "%1$x %1$X %1$#x", 57005, 0, 0, 16, "dead DEAD 0xdead", 0 }, /* pos-hex */
};

typedef struct
{
    const char *Format;
    int A;
    unsigned long long Bits;
    int Ret;
    const char *Out;
    unsigned Iph;
} PP2_ROW;

static const PP2_ROW Rows2[] =
{
    { "%2$.2f %1$d", 42, 0x3FF8000000000000ULL, 7, "1.50 42", 0 }, /* pos-float */
    { "%2$+.3e %1$04d", 7, 0xC008000000000000ULL, 15, "-3.000e+00 0007", 0 }, /* pos-float-neg */
    { "%2$g %2$g %1$d", 42, 0x3FF0000000000000ULL, 6, "1 1 42", 0 }, /* pos-float-reuse */
};

START_TEST(printfp)
{
    char Buffer[512];
    size_t i;

    _set_invalid_parameter_handler(CountIph);

    for (i = 0; i < sizeof(Rows3) / sizeof(Rows3[0]); i++)
    {
        const PP3_ROW *Row = &Rows3[i];
        int Ret;

        IphCalls = 0;
        memset(Buffer, 0, sizeof(Buffer));
        Ret = _sprintf_p(Buffer, sizeof(Buffer) - 1, Row->Format, Row->A, Row->B, Row->C);
        ok(Ret == Row->Ret, "pp3[%d] fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Format, Ret, Row->Ret);
        ok(strcmp(Buffer, Row->Out) == 0, "pp3[%d] fmt[%s]: out=[%s] expected [%s]\n",
           (int)i, Row->Format, Buffer, Row->Out);
        ok(IphCalls == Row->Iph, "pp3[%d] fmt[%s]: iph=%u expected %u\n",
           (int)i, Row->Format, IphCalls, Row->Iph);
    }

    for (i = 0; i < sizeof(Rows2) / sizeof(Rows2[0]); i++)
    {
        const PP2_ROW *Row = &Rows2[i];
        double Value;
        int Ret;

        memcpy(&Value, &Row->Bits, 8);
        IphCalls = 0;
        memset(Buffer, 0, sizeof(Buffer));
        Ret = _sprintf_p(Buffer, sizeof(Buffer) - 1, Row->Format, Row->A, Value);
        ok(Ret == Row->Ret, "pp2[%d] fmt[%s]: ret=%d expected %d\n",
           (int)i, Row->Format, Ret, Row->Ret);
        ok(strcmp(Buffer, Row->Out) == 0, "pp2[%d] fmt[%s]: out=[%s] expected [%s]\n",
           (int)i, Row->Format, Buffer, Row->Out);
        ok(IphCalls == Row->Iph, "pp2[%d] fmt[%s]: iph=%u expected %u\n",
           (int)i, Row->Format, IphCalls, Row->Iph);
    }
}

