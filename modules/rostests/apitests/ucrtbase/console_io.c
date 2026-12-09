/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Test noninteractive console I/O helpers
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */

#include <apitest.h>
#include <conio.h>
#include <errno.h>
#include <wchar.h>

#define CHECK_CALL(Call, Expected) \
    do \
    { \
        int Result; \
        errno = 7; \
        Result = (int)(Call); \
        ok_hex(Result, Expected); \
        ok_hex(errno, 7); \
    } while (0)

START_TEST(console_io)
{
    CHECK_CALL(_kbhit(), 0);
    CHECK_CALL(_kbhit(), 0);

    CHECK_CALL(_cputs(""), 0);
    CHECK_CALL(_cputs("X"), 0);
    CHECK_CALL(_cputws(L""), 0);
    CHECK_CALL(_cputws(L"X"), 0);

    CHECK_CALL(_putch('A'), 'A');
    CHECK_CALL(_putch(0), 0);
    CHECK_CALL(_putch(255), 255);
    CHECK_CALL(_putch_nolock('B'), 'B');
    CHECK_CALL(_putwch(L'A'), L'A');
    CHECK_CALL(_putwch(0), 0);
    CHECK_CALL(_putwch(0x203), 0x203);
    CHECK_CALL(_putwch_nolock(L'B'), L'B');

    CHECK_CALL(_ungetch('B'), 'B');
    CHECK_CALL(_kbhit(), 1);
    CHECK_CALL(_getch(), 'B');
    CHECK_CALL(_kbhit(), 0);

    CHECK_CALL(_ungetch(EOF), EOF);
    CHECK_CALL(_kbhit(), 0);

    CHECK_CALL(_ungetch('C'), 'C');
    CHECK_CALL(_ungetch('D'), 'D');
    CHECK_CALL(_kbhit(), 1);
    CHECK_CALL(_getch(), 'C');
    CHECK_CALL(_getch(), 'D');

    CHECK_CALL(_ungetch_nolock('E'), 'E');
    CHECK_CALL(_getch_nolock(), 'E');

    CHECK_CALL(_ungetch('F'), 'F');
    CHECK_CALL(_getche(), 'F');
    CHECK_CALL(_ungetch('G'), 'G');
    CHECK_CALL(_getche_nolock(), 'G');

    CHECK_CALL(_ungetwch(L'Q'), L'Q');
    CHECK_CALL(_kbhit(), 0);
    CHECK_CALL(_getwch(), L'Q');
    CHECK_CALL(_kbhit(), 0);

    CHECK_CALL((unsigned short)_ungetwch(WEOF), 0xffff);
    CHECK_CALL(_kbhit(), 0);

    CHECK_CALL(_ungetwch_nolock(L'R'), L'R');
    CHECK_CALL(_getwch_nolock(), L'R');

    CHECK_CALL(_ungetwch(L'S'), L'S');
    CHECK_CALL(_getwche(), L'S');
    CHECK_CALL(_ungetwch(L'T'), L'T');
    CHECK_CALL(_getwche_nolock(), L'T');

    CHECK_CALL(_kbhit(), 0);
}
