/*
 * PROJECT:     LiberNT ucrtbase apitests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pin snprintf-family truncation and return-value semantics of Windows 11.
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */
#include <apitest.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <locale.h>
#include <wchar.h>

/* measured on Windows 11 (ucrtbase.dll) 2026-12; candidate matched bit-for-bit */

typedef struct _TRUNC_CASE
{
    const char *Name;
    size_t Count;
    int Ret;
    int OutLen;      /* number of leading buffer bytes pinned */
    const char *Out; /* hex of the leading bytes, two chars per byte */
} TRUNC_CASE;

static const TRUNC_CASE SnTruncCases[] =
{
    { "fit-exact", 7, 6, 8, "6162636465660055" },
    { "one-over", 6, 6, 8, "6162636465005555" },
    { "half", 4, 6, 8, "6162630055555555" },
    { "one", 1, 6, 8, "0055555555555555" },
    { "zero", 0, 6, 8, "5555555555555555" },
};
static const TRUNC_CASE UsnTruncCases[] =
{
    { "fit-exact", 7, 6, 8, "6162636465660055" },
    { "one-over", 6, 6, 8, "6162636465665555" },
    { "half", 4, -1, 8, "6162636455555555" },
    { "one", 1, -1, 8, "6155555555555555" },
    { "zero", 0, -1, 8, "5555555555555555" },
};
static const TRUNC_CASE SnwTruncCases[] =
{
    { "wide-fit", 7, 6, 14, "6100620063006400650066000000" },
    { "wide-trunc", 5, -1, 14, "6100620063006400650055555555" },
    { "wide-one", 1, -1, 14, "6100555555555555555555555555" },
    { "wide-zero", 0, -1, 14, "5555555555555555555555555555" },
};
static const TRUNC_CASE SwpTruncCases[] =
{
    { "sw-fit", 7, 6, 14, "6100620063006400650066000000" },
    { "sw-trunc", 5, -1, 14, "6100620063006400000055555555" },
    { "sw-one", 1, -1, 14, "0000555555555555555555555555" },
    { "sw-zero", 0, -1, 14, "5555555555555555555555555555" },
};

static void check_trunc(const TRUNC_CASE *Cases, unsigned int ncases, int which)
{
    unsigned int Index;
    for (Index = 0; Index < ncases; ++Index)
    {
        const TRUNC_CASE *Row = &Cases[Index];
        char buf[16];
        wchar_t wbuf[8];
        int ret = -999;
        int i;

        memset(buf, 'U', sizeof(buf));
        memset(wbuf, 0x55, sizeof(wbuf));
        if (which == 0)
            ret = snprintf(buf, Row->Count, "%s", "abcdef");
        else if (which == 1)
            ret = _snprintf(buf, Row->Count, "%s", "abcdef");
        else if (which == 2)
            ret = _snwprintf(wbuf, Row->Count, L"%hs", "abcdef");
        else
            ret = swprintf(wbuf, Row->Count, L"%hs", "abcdef");

        ok(ret == Row->Ret, "trunc-%d %s: ret=%d expected %d\n", which, Row->Name, ret, Row->Ret);
        for (i = 0; i < Row->OutLen; i++)
        {
            unsigned int expect = (unsigned int)Row->Out[i * 2];
            unsigned int val;
            expect = expect >= 'a' ? expect - 'a' + 10 : expect - '0';
            val = (unsigned int)Row->Out[i * 2 + 1];
            val = val >= 'a' ? val - 'a' + 10 : val - '0';
            expect = (expect << 4) | val;
            if (which < 2)
            {
                ok((unsigned char)buf[i] == expect, "trunc-%d %s: byte%d=%02x expected %02x\n",
                   which, Row->Name, i, (unsigned char)buf[i], expect);
            }
            else
            {
                const unsigned char *raw = (const unsigned char *)wbuf;
                ok(raw[i] == expect, "trunc-%d %s: byte%d=%02x expected %02x\n",
                   which, Row->Name, i, raw[i], expect);
            }
        }
    }
}

START_TEST(snprintf_trunc)
{
    int r1, r2, r3;

    setlocale(LC_ALL, "C");

    check_trunc(SnTruncCases, ARRAYSIZE(SnTruncCases), 0);
    check_trunc(UsnTruncCases, ARRAYSIZE(UsnTruncCases), 1);
    check_trunc(SnwTruncCases, ARRAYSIZE(SnwTruncCases), 2);
    check_trunc(SwpTruncCases, ARRAYSIZE(SwpTruncCases), 3);

    /* count-only NULL-buffer calls all return the needed count */
    errno = 0;
    r1 = snprintf(NULL, 0, "%s", "abcdef");
    r2 = _snprintf(NULL, 0, "%s", "abcdef");
    r3 = _scprintf("%s", "abcdef");
    ok(r1 == 6, "nullbuf snprintf %d expected 6\n", r1);
    ok(r2 == 6, "nullbuf _snprintf %d expected 6\n", r2);
    ok(r3 == 6, "nullbuf _scprintf %d expected 6\n", r3);
}
