/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pins scanf format interpretation edge behavior of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <errno.h>

/* Every expectation in this test was measured on Windows 11 (probe scanfmt_probe,
   rounds x164/x165). The rows pin how scanf interprets the format string itself:
   unknown conversion letters are silent no-ops that consume nothing and fail the
   scan, incomplete conversions at the end of the format are dropped, an
   unterminated scanset fails the conversion, an inverted scanset range matches
   everything, %% does not skip leading whitespace, a whitespace-only directive
   never fails even at input end, a zero width invalidates the conversion, and
   whitespace-only input makes a conversion return EOF. */

static unsigned IphCalls;

static void __cdecl CountIph(const wchar_t *expr, const wchar_t *func,
                             const wchar_t *file, unsigned line, uintptr_t res)
{
    ++IphCalls;
}

typedef struct _SCANFMT_I_CASE
{
    const char *Name;
    const char *Input;
    const char *Format;
    int ExpectedRet;
    int ExpectedErrno;
    unsigned ExpectedIph;
    int ExpectedV;
    int ExpectedW;
} SCANFMT_I_CASE;

typedef struct _SCANFMT_N_CASE
{
    const char *Name;
    const char *Input;
    const char *Format;
    int ExpectedRet;
    int ExpectedErrno;
    unsigned ExpectedIph;
    int ExpectedV;
    int ExpectedN;
} SCANFMT_N_CASE;

typedef struct _SCANFMT_B_CASE
{
    const char *Name;
    const char *Input;
    const char *Format;
    int ExpectedRet;
    int ExpectedErrno;
    unsigned ExpectedIph;
    int ExpectedByte0;
    const char *ExpectedBuf;
    int CheckBuf;
} SCANFMT_B_CASE;

typedef struct _SCANFMT_0_CASE
{
    const char *Name;
    const char *Input;
    const char *Format;
    int ExpectedRet;
    int ExpectedErrno;
    unsigned ExpectedIph;
} SCANFMT_0_CASE;
static const SCANFMT_I_CASE i_cases[] =
{
    { "unk-q", "42", "%q", 0, 0, 0, -777, -888 },
    { "unk-q-input", "q42", "%q", 0, 0, 0, -777, -888 },
    { "unk-q-width", "42", "%5q", 0, 0, 0, -777, -888 },
    { "unk-q-tail", "42x", "%q%d", 0, 0, 0, -777, -888 },
    { "unk-q-int-tail", "q42", "%q%d", 0, 0, 0, -777, -888 },
    { "inc-pct", "42", "%", 0, 0, 0, -777, -888 },
    { "inc-pct5", "42", "%5", 0, 0, 0, -777, -888 },
    { "inc-pctdot", "42", "%.", 0, 0, 0, -777, -888 },
    { "inc-pctstar", "42", "%*", 0, 0, 0, -777, -888 },
    { "inc-after-d", "42", "%d%", 1, 0, 0, 42, -888 },
    { "litpct-then-d", "%42", "%%%d", 1, 0, 0, 42, -888 },
    { "litpct-nospace", "42", "%%%d", 0, 0, 0, -777, -888 },
    { "ws-lead", "  42", " %d", 1, 0, 0, 42, -888 },
    { "ws-lead-none", "42", " %d", 1, 0, 0, 42, -888 },
    { "ws-trailing", "42", "%d ", 1, 0, 0, 42, -888 },
    { "ws-trailing-space", "42  ", "%d ", 1, 0, 0, 42, -888 },
    { "ws-tab-nl", "\t\n42", " %d", 1, 0, 0, 42, -888 },
    { "width0-d", "42", "%0d", 0, 0, 0, -777, -888 },
    { "empty-input-d", "", "%d", -1, 0, 0, -777, -888 },
    { "ws-only-input-d", "   ", "%d", -1, 0, 0, -777, -888 },
};

static const SCANFMT_N_CASE n_cases[] =
{
    { "n-alone", "abc", "%n", 0, 0, 0, 0, 0 },
    { "n-after-input", "42", "%d", 1, 0, 0, 42, 2 },
};

static const SCANFMT_B_CASE b_cases[] =
{
    { "unk-y", "42", "%y", 0, 0, 0, 0x55, "", 0 },
    { "scan-unterm", "abc", "%[abc", 0, 0, 0, 0x55, "", 0 },
    { "scan-unterm-input-x", "xyz", "%[abc", 0, 0, 0, 0x55, "", 0 },
    { "scan-empty", "x", "%[]", 0, 0, 0, 0x55, "", 0 },
    { "scan-caret-only", "x", "%[^]", 0, 0, 0, 0x55, "", 0 },
    { "scan-empty-bracket", "]", "%[]", 0, 0, 0, 0x55, "", 0 },
    { "scan-inverted-range", "m", "%[z-a]", 1, 0, 0, 0x6d, "m", 1 },
    { "scan-inverted-range-z", "z", "%[z-a]", 1, 0, 0, 0x7a, "z", 1 },
    { "scan-inverted-range-a", "a", "%[z-a]", 1, 0, 0, 0x61, "a", 1 },
    { "scan-double-caret", "^a", "%[^^]", 0, 0, 0, 0x55, "", 0 },
    { "scan-range-dash-first", "-", "%[-a]", 1, 0, 0, 0x2d, "-", 1 },
    { "scan-l-bracket", "[", "%[[]", 1, 0, 0, 0x5b, "[", 1 },
    { "width0-c", "A", "%0c", 0, 0, 0, 0x55, "", 0 },
    { "empty-input-s", "", "%s", -1, 0, 0, 0x55, "", 0 },
};

static const SCANFMT_0_CASE z_cases[] =
{
    { "litpct-match", "%", "%%", 0, 0, 0 },
    { "litpct-mismatch", "x", "%%", 0, 0, 0 },
    { "litpct-space-before", " %", "%%", 0, 0, 0 },
    { "litpct-empty", "", "%%", -1, 0, 0 },
    { "ws-only-empty", "", " ", 0, 0, 0 },
    { "ws-only-input", "   ", " ", 0, 0, 0 },
};

START_TEST(scanfmt)
{
    size_t i;
    unsigned Calls;

    _set_invalid_parameter_handler(CountIph);

    for (i = 0; i < sizeof(i_cases) / sizeof(i_cases[0]); i++)
    {
        const SCANFMT_I_CASE *Row = &i_cases[i];
        int v = -777, w = -888;
        int Ret, e;

        IphCalls = 0;
        errno = 0;
        Ret = sscanf(Row->Input, Row->Format, &v, &w);
        e = errno;
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "scanfmt-i[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(e == Row->ExpectedErrno, "scanfmt-i[%d] %s: errno=%d expected %d\n",
           (int)i, Row->Name, e, Row->ExpectedErrno);
        ok(Calls == Row->ExpectedIph, "scanfmt-i[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
        ok(v == Row->ExpectedV, "scanfmt-i[%d] %s: v=%d expected %d\n",
           (int)i, Row->Name, v, Row->ExpectedV);
        ok(w == Row->ExpectedW, "scanfmt-i[%d] %s: w=%d expected %d\n",
           (int)i, Row->Name, w, Row->ExpectedW);
    }

    for (i = 0; i < sizeof(n_cases) / sizeof(n_cases[0]); i++)
    {
        const SCANFMT_N_CASE *Row = &n_cases[i];
        char Format[64];
        int v = -777, n = -777;
        int Ret, e;

        snprintf(Format, sizeof(Format), "%s%%n", Row->Format);
        IphCalls = 0;
        errno = 0;
        Ret = sscanf(Row->Input, Format, &v, &n);
        e = errno;
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "scanfmt-n[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(e == Row->ExpectedErrno, "scanfmt-n[%d] %s: errno=%d expected %d\n",
           (int)i, Row->Name, e, Row->ExpectedErrno);
        ok(Calls == Row->ExpectedIph, "scanfmt-n[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
        ok(v == Row->ExpectedV, "scanfmt-n[%d] %s: v=%d expected %d\n",
           (int)i, Row->Name, v, Row->ExpectedV);
        ok(n == Row->ExpectedN, "scanfmt-n[%d] %s: n=%d expected %d\n",
           (int)i, Row->Name, n, Row->ExpectedN);
    }

    for (i = 0; i < sizeof(b_cases) / sizeof(b_cases[0]); i++)
    {
        const SCANFMT_B_CASE *Row = &b_cases[i];
        char b[64];
        int Ret, e;

        memset(b, 0x55, sizeof(b));
        IphCalls = 0;
        errno = 0;
        Ret = sscanf(Row->Input, Row->Format, b);
        e = errno;
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "scanfmt-b[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(e == Row->ExpectedErrno, "scanfmt-b[%d] %s: errno=%d expected %d\n",
           (int)i, Row->Name, e, Row->ExpectedErrno);
        ok(Calls == Row->ExpectedIph, "scanfmt-b[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
        ok((unsigned char)b[0] == Row->ExpectedByte0, "scanfmt-b[%d] %s: "
           "byte0=%02x expected %02x\n",
           (int)i, Row->Name, (unsigned char)b[0], Row->ExpectedByte0);
        if (Row->CheckBuf)
            ok(strcmp(b, Row->ExpectedBuf) == 0, "scanfmt-b[%d] %s: buf=[%s] expected [%s]\n",
               (int)i, Row->Name, b, Row->ExpectedBuf);
    }

    for (i = 0; i < sizeof(z_cases) / sizeof(z_cases[0]); i++)
    {
        const SCANFMT_0_CASE *Row = &z_cases[i];
        int Ret, e;

        IphCalls = 0;
        errno = 0;
        Ret = sscanf(Row->Input, Row->Format);
        e = errno;
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "scanfmt-0[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(e == Row->ExpectedErrno, "scanfmt-0[%d] %s: errno=%d expected %d\n",
           (int)i, Row->Name, e, Row->ExpectedErrno);
        ok(Calls == Row->ExpectedIph, "scanfmt-0[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }
}
