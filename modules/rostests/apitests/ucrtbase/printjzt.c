/*
 * PROJECT:     LiberNT CRT regression suite
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Pin printf j/z/t length modifier output of Windows 11
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 *
 * Measured on Windows 11 24H2 ucrtbase.dll (x197 probe, December 2026):
 * bitwise identical on Windows 11 and candidate LiberNT, i386 and amd64.
 *
 * %j conversion width is intmax_t (64-bit) on every architecture. %z and %t
 * follow size_t/ptrdiff_t: on i386 the CRT reads 32 bits and truncates
 * (0xDEADBEEFCAFE prints as "beefcafe"), on amd64 it reads all 64.
 */
#include <apitest.h>

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>

static void TestPrintJzt(void)
{
    static const struct {
        const char *Name;
        const char *Format;
        unsigned long long Value;
        char Length;
        const char *Out32;
        const char *Out64;
        int Len32;
        int Len64;
    } Cases[] =
    {
        { "p-jd-max", "%jd", 0x7FFFFFFFFFFFFFFFull, 'j',
          "9223372036854775807", "9223372036854775807", 19, 19 },
        { "p-jd-min", "%jd", 0x8000000000000000ull, 'j',
          "-9223372036854775808", "-9223372036854775808", 20, 20 },
        { "p-jx", "%jx", 0xDEADBEEFCAFEull, 'j',
          "deadbeefcafe", "deadbeefcafe", 12, 12 },
        { "p-zd-neg1", "%zd", 0xFFFFFFFFFFFFFFFFull, 'z',
          "-1", "-1", 2, 2 },
        { "p-zx", "%zx", 0xDEADBEEFCAFEull, 'z',
          "beefcafe", "deadbeefcafe", 8, 12 },
        { "p-td-neg1", "%td", 0xFFFFFFFFFFFFFFFFull, 't',
          "-1", "-1", 2, 2 },
        { "p-tx", "%tx", 0xDEADBEEFCAFEull, 't',
          "beefcafe", "deadbeefcafe", 8, 12 },
        { "p-zd-pad", "%09zd", 42ull, 'z',
          "000000042", "000000042", 9, 9 },
    };
    char Buffer[256];
    int Index;
    int Len;
    int Is64 = sizeof(void *) > 4;

    for (Index = 0; Index < (int)(sizeof(Cases) / sizeof(Cases[0])); ++Index)
    {
        const char *Expected = Is64 ? Cases[Index].Out64 : Cases[Index].Out32;
        int ExpectedLen = Is64 ? Cases[Index].Len64 : Cases[Index].Len32;

        memset(Buffer, 0, sizeof(Buffer));
        switch (Cases[Index].Length)
        {
        case 'j':
            if (Cases[Index].Format[1] == 'j' && Cases[Index].Format[2] == 'x')
                Len = sprintf(Buffer, Cases[Index].Format, (uintmax_t)Cases[Index].Value);
            else
                Len = sprintf(Buffer, Cases[Index].Format, (intmax_t)Cases[Index].Value);
            break;
        case 'z':
            Len = sprintf(Buffer, Cases[Index].Format, (size_t)Cases[Index].Value);
            break;
        default:
            Len = sprintf(Buffer, Cases[Index].Format, (ptrdiff_t)Cases[Index].Value);
            break;
        }

        ok(strcmp(Buffer, Expected) == 0, "printf %s out [%s] expected [%s]\n",
           Cases[Index].Name, Buffer, Expected);
        ok(Len == ExpectedLen, "printf %s len %d expected %d\n",
           Cases[Index].Name, Len, ExpectedLen);
    }
}

START_TEST(printjzt)
{
    TestPrintJzt();
}
