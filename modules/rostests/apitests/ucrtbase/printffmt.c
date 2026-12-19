/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pins printf format interpretation edge behavior of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */
#include <apitest.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <wchar.h>

/* Every expectation in this test was measured on Windows 11 (probe printffmt_probe,
   rounds x159/x160). The rows pin how printf interprets the format string itself:
   the narrow/wide inversion of the string and character conversions in both
   directions, unknown conversion letters printing literally with their flags and
   width dropped, incomplete conversions at the end of the format vanishing,
   conversion-encoding failure returning -1 with empty output, and the size
   prefixes. The legacy %Z conversion is not pinned: it crashes the process with
   an access violation on Windows 11 with or without a matching argument, so no
   test that must survive can observe it. */

static unsigned IphCalls;

static void __cdecl CountIph(const wchar_t *expr, const wchar_t *func,
                             const wchar_t *file, unsigned line, uintptr_t res)
{
    ++IphCalls;
}

static void widen(wchar_t *dst, const char *src, size_t cap)
{
    size_t i;
    for (i = 0; src[i] && i + 1 < cap; i++)
        dst[i] = (wchar_t)src[i];
    dst[i] = 0;
}

static void hexout(char *out, const wchar_t *w, size_t outsz)
{
    size_t i, n = 0;
    for (i = 0; w[i] && n + 5 < outsz; i++)
        n += sprintf(out + n, "%04x", (unsigned)w[i]);
    out[n] = 0;
}

typedef struct _PFFMT_NS_CASE
{
    const char *Name;
    const char *Format;
    const char *Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_NS_CASE;

typedef struct _PFFMT_NW_CASE
{
    const char *Name;
    const char *Format;
    const wchar_t *Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_NW_CASE;

typedef struct _PFFMT_NI_CASE
{
    const char *Name;
    const char *Format;
    int Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_NI_CASE;

typedef struct _PFFMT_NSZ_CASE
{
    const char *Name;
    const char *Format;
    size_t Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_NSZ_CASE;

typedef struct _PFFMT_NLL_CASE
{
    const char *Name;
    const char *Format;
    long long Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_NLL_CASE;

typedef struct _PFFMT_N0_CASE
{
    const char *Name;
    const char *Format;
    int Unused;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_N0_CASE;

typedef struct _PFFMT_WS_CASE
{
    const char *Name;
    const char *Format;
    const char *Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_WS_CASE;

typedef struct _PFFMT_WW_CASE
{
    const char *Name;
    const char *Format;
    const wchar_t *Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_WW_CASE;

typedef struct _PFFMT_WI_CASE
{
    const char *Name;
    const char *Format;
    int Arg;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_WI_CASE;

typedef struct _PFFMT_W0_CASE
{
    const char *Name;
    const char *Format;
    int Unused;
    int ExpectedRet;
    const char *Expected;
    unsigned ExpectedIph;
} PFFMT_W0_CASE;

static const PFFMT_NS_CASE ns_cases[] =
{
    { "n-s-narrow", "%s", "abc", 3, "abc", 0 },
    { "n-ls-wide-via-nstr", "%ls", "ignored-narrow", -1, "", 0 },
    { "n-hs-narrow", "%hs", "abc", 3, "abc", 0 },
    { "n-hs-narrow-prec", "%.2hs", "abcdef", 2, "ab", 0 },
};

static const PFFMT_NW_CASE nw_cases[] =
{
    { "n-SS-wide", "%S", L"abc", 3, "abc", 0 },
    { "n-ls-wide", "%ls", L"abc", 3, "abc", 0 },
    { "n-S-wide-prec", "%.2S", L"abcdef", 2, "ab", 0 },
    { "n-S-wide-width", "%6S", L"ab", 6, "    ab", 0 },
    { "n-S-wide-width-minus", "%-6S|", L"ab", 7, "ab    |", 0 },
    { "n-ls-wide-prec", "%.2ls", L"abcdef", 2, "ab", 0 },
};

static const PFFMT_NI_CASE ni_cases[] =
{
    { "n-c", "%c", 'A', 1, "A", 0 },
    { "n-CC", "%C", 'B', 1, "B", 0 },
    { "n-lc", "%lc", 'D', 1, "D", 0 },
    { "n-hc", "%hc", 'E', 1, "E", 0 },
    { "n-c-width", "%5c", 'A', 5, "    A", 0 },
    { "n-CC-width", "%5C", 'B', 5, "    B", 0 },
    { "size-I32d", "%I32d", 42, 2, "42", 0 },
    { "esc-mixed", "a%%b%dc", 7, 5, "a%b7c", 0 },
    { "zero-width-zero", "%00d", 5, 1, "5", 0 },
};

static const PFFMT_NSZ_CASE nsz_cases[] =
{
    { "size-zd", "%zd", (size_t)42, 2, "42", 0 },
    { "size-td", "%td", (size_t)42, 2, "42", 0 },
    { "size-zu", "%zu", (size_t)42, 2, "42", 0 },
};

static const PFFMT_NLL_CASE nll_cases[] =
{
    { "size-jd", "%jd", 42, 2, "42", 0 },
};

static const PFFMT_N0_CASE n0_cases[] =
{
    { "unk-q", "%q", 0, 1, "q", 0 },
    { "unk-y", "%y", 0, 1, "y", 0 },
    { "unk-q-width", "%5q", 0, 1, "q", 0 },
    { "unk-q-text", "a%qb", 0, 3, "aqb", 0 },
    { "inc-pct", "abc%", 0, 3, "abc", 0 },
    { "inc-pct5", "abc%5", 0, 3, "abc", 0 },
    { "inc-pctdot", "abc%.", 0, 3, "abc", 0 },
    { "inc-pctminus", "abc%-", 0, 3, "abc", 0 },
    { "inc-pcthash", "abc%#", 0, 3, "abc", 0 },
    { "inc-pctplus", "abc%+", 0, 3, "abc", 0 },
    { "inc-only-pct", "%", 0, 0, "", 0 },
    { "esc-pctpct", "%%d", 0, 2, "%d", 0 },
    { "lone-text", "plain", 0, 5, "plain", 0 },
};

static const PFFMT_WS_CASE ws_cases[] =
{
    { "w-s-narrow", "%s", "abc", 3, "006100620063", 0 },
    { "w-hs-narrow", "%hs", "abc", 3, "006100620063", 0 },
    { "w-s-narrow-prec", "%.2s", "abcdef", 2, "00610062", 0 },
    { "w-s-narrow-width", "%6s", "ab", 6, "002000200020002000610062", 0 },
    { "w-s-narrow-widthprec", "%8.3s", "abcdef", 8, "00200020002000200020006100620063", 0 },
};

static const PFFMT_WW_CASE ww_cases[] =
{
    { "w-SS-wide", "%S", L"abc", 3, "006100620063", 0 },
    { "w-ls-wide", "%ls", L"abc", 3, "006100620063", 0 },
    { "w-S-wide-prec", "%.2S", L"abcdef", 2, "00610062", 0 },
    { "w-ls-wide-prec", "%.2ls", L"abcdef", 2, "00610062", 0 },
    { "w-S-wide-width", "%6S", L"ab", 6, "002000200020002000610062", 0 },
    { "w-S-wide-widthprec", "%8.3S", L"abcdef", 8, "00200020002000200020006100620063", 0 },
};

static const PFFMT_WI_CASE wi_cases[] =
{
    { "w-c", "%c", 'A', 1, "0041", 0 },
    { "w-CC", "%C", 'B', 1, "0042", 0 },
    { "w-lc", "%lc", 'D', 1, "0044", 0 },
    { "w-hc", "%hc", 'E', 1, "0045", 0 },
    { "w-c-width", "%5c", 'A', 5, "00200020002000200041", 0 },
    { "w-CC-width", "%5C", 'B', 5, "00200020002000200042", 0 },
};

static const PFFMT_W0_CASE w0_cases[] =
{
    { "wunk-q", "%q", 0, 1, "0071", 0 },
    { "wunk-q-text", "a%qb", 0, 3, "006100710062", 0 },
    { "winc-pct", "abc%", 0, 3, "006100620063", 0 },
    { "winc-pct5", "abc%5", 0, 3, "006100620063", 0 },
};

START_TEST(printffmt)
{
    char Buffer[512];
    wchar_t WBuffer[512];
    char Hex[1024];
    wchar_t Format[64];
    size_t i;
    unsigned Calls;

    _set_invalid_parameter_handler(CountIph);

    for (i = 0; i < sizeof(ns_cases) / sizeof(ns_cases[0]); i++)
    {
        const PFFMT_NS_CASE *Row = &ns_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        IphCalls = 0;
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Arg);
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "printffmt-ns[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printffmt-ns[%d] %s: out=[%s] expected [%s]\n",
           (int)i, Row->Name, Buffer, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-ns[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(nw_cases) / sizeof(nw_cases[0]); i++)
    {
        const PFFMT_NW_CASE *Row = &nw_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        IphCalls = 0;
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Arg);
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "printffmt-nw[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printffmt-nw[%d] %s: out=[%s] expected [%s]\n",
           (int)i, Row->Name, Buffer, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-nw[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(ni_cases) / sizeof(ni_cases[0]); i++)
    {
        const PFFMT_NI_CASE *Row = &ni_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        IphCalls = 0;
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Arg);
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "printffmt-ni[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printffmt-ni[%d] %s: out=[%s] expected [%s]\n",
           (int)i, Row->Name, Buffer, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-ni[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(nsz_cases) / sizeof(nsz_cases[0]); i++)
    {
        const PFFMT_NSZ_CASE *Row = &nsz_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        IphCalls = 0;
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Arg);
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "printffmt-nsz[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printffmt-nsz[%d] %s: out=[%s] expected [%s]\n",
           (int)i, Row->Name, Buffer, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-nsz[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(nll_cases) / sizeof(nll_cases[0]); i++)
    {
        const PFFMT_NLL_CASE *Row = &nll_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        IphCalls = 0;
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format, Row->Arg);
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "printffmt-nll[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printffmt-nll[%d] %s: out=[%s] expected [%s]\n",
           (int)i, Row->Name, Buffer, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-nll[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(n0_cases) / sizeof(n0_cases[0]); i++)
    {
        const PFFMT_N0_CASE *Row = &n0_cases[i];
        int Ret;

        memset(Buffer, 0, sizeof(Buffer));
        IphCalls = 0;
        Ret = snprintf(Buffer, sizeof(Buffer) - 1, Row->Format);
        Calls = IphCalls;
        ok(Ret == Row->ExpectedRet, "printffmt-n0[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Buffer, Row->Expected) == 0, "printffmt-n0[%d] %s: out=[%s] expected [%s]\n",
           (int)i, Row->Name, Buffer, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-n0[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(ws_cases) / sizeof(ws_cases[0]); i++)
    {
        const PFFMT_WS_CASE *Row = &ws_cases[i];
        int Ret;

        widen(Format, Row->Format, sizeof(Format) / sizeof(Format[0]));
        memset(WBuffer, 0, sizeof(WBuffer));
        IphCalls = 0;
        Ret = swprintf(WBuffer, sizeof(WBuffer) / sizeof(WBuffer[0]) - 1, Format, Row->Arg);
        Calls = IphCalls;
        hexout(Hex, WBuffer, sizeof(Hex));
        ok(Ret == Row->ExpectedRet, "printffmt-ws[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Hex, Row->Expected) == 0, "printffmt-ws[%d] %s: hex=[%s] expected [%s]\n",
           (int)i, Row->Name, Hex, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-ws[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(ww_cases) / sizeof(ww_cases[0]); i++)
    {
        const PFFMT_WW_CASE *Row = &ww_cases[i];
        int Ret;

        widen(Format, Row->Format, sizeof(Format) / sizeof(Format[0]));
        memset(WBuffer, 0, sizeof(WBuffer));
        IphCalls = 0;
        Ret = swprintf(WBuffer, sizeof(WBuffer) / sizeof(WBuffer[0]) - 1, Format, Row->Arg);
        Calls = IphCalls;
        hexout(Hex, WBuffer, sizeof(Hex));
        ok(Ret == Row->ExpectedRet, "printffmt-ww[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Hex, Row->Expected) == 0, "printffmt-ww[%d] %s: hex=[%s] expected [%s]\n",
           (int)i, Row->Name, Hex, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-ww[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(wi_cases) / sizeof(wi_cases[0]); i++)
    {
        const PFFMT_WI_CASE *Row = &wi_cases[i];
        int Ret;

        widen(Format, Row->Format, sizeof(Format) / sizeof(Format[0]));
        memset(WBuffer, 0, sizeof(WBuffer));
        IphCalls = 0;
        Ret = swprintf(WBuffer, sizeof(WBuffer) / sizeof(WBuffer[0]) - 1, Format, Row->Arg);
        Calls = IphCalls;
        hexout(Hex, WBuffer, sizeof(Hex));
        ok(Ret == Row->ExpectedRet, "printffmt-wi[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Hex, Row->Expected) == 0, "printffmt-wi[%d] %s: hex=[%s] expected [%s]\n",
           (int)i, Row->Name, Hex, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-wi[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }

    for (i = 0; i < sizeof(w0_cases) / sizeof(w0_cases[0]); i++)
    {
        const PFFMT_W0_CASE *Row = &w0_cases[i];
        int Ret;

        widen(Format, Row->Format, sizeof(Format) / sizeof(Format[0]));
        memset(WBuffer, 0, sizeof(WBuffer));
        IphCalls = 0;
        Ret = swprintf(WBuffer, sizeof(WBuffer) / sizeof(WBuffer[0]) - 1, Format);
        Calls = IphCalls;
        hexout(Hex, WBuffer, sizeof(Hex));
        ok(Ret == Row->ExpectedRet, "printffmt-w0[%d] %s: ret=%d expected %d\n",
           (int)i, Row->Name, Ret, Row->ExpectedRet);
        ok(strcmp(Hex, Row->Expected) == 0, "printffmt-w0[%d] %s: hex=[%s] expected [%s]\n",
           (int)i, Row->Name, Hex, Row->Expected);
        ok(Calls == Row->ExpectedIph, "printffmt-w0[%d] %s: iph=%u expected %u\n",
           (int)i, Row->Name, Calls, Row->ExpectedIph);
    }
}
