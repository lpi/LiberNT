/*
 * PROJECT:     LiberNT host-native tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Verify the characters of split rows, ligatures, directional marks and Caps Lock rows of keyboard layouts
 * COPYRIGHT:   Copyright 2027 LiberNT
 */

#include "subsystems/win/win32k/win32kbase/kbdlayout.c"
#include <hostrt.h>
#include <string.h>

#define KEYS_SHIFT 0x01
#define KEYS_CTRL 0x02
#define KEYS_ALT 0x04
#define KEYS_CAPS 0x08
#define KEYS_RIGHT_SHIFT 0x10

static VK_TO_BIT Bits[] = { { VK_SHIFT, KBDSHIFT }, { VK_CONTROL, KBDCTRL }, { VK_MENU, KBDALT }, { 0, 0 } };

static struct
{
    PVK_TO_BIT pVkToBit;
    WORD wMaxModBits;
    BYTE ModNumber[8];
} Modifiers = { Bits, 7, { 0, 1, 2, SHFT_INVALID, SHFT_INVALID, SHFT_INVALID, 3, 4 } };

static VK_TO_WCHARS5 Wide[] =
{
    /* Only the AltGr character stands here, the letters are in the second table */
    { 'Q', 0, { WCH_NONE, WCH_NONE, WCH_NONE, L'\\', WCH_NONE } },
    { 'L', CAPLOK, { WCH_LGTR, L'L', WCH_NONE, WCH_NONE, WCH_NONE } },
    { VK_OEM_6, 0, { WCH_DEAD, L'{', 0x1b, WCH_NONE, WCH_NONE } },
    { W32K_KBD_NONE, 0, { L'^', WCH_NONE, WCH_NONE, WCH_NONE, WCH_NONE } },
    /* A control character of the layout itself */
    { 'G', CAPLOK, { L'g', L'G', 0x07, WCH_NONE, WCH_NONE } },
    { VK_ESCAPE, 0, { 0x1b, 0x1b, 0x1b, WCH_NONE, WCH_NONE } },
    { 0 }
};

static VK_TO_WCHARS2 Narrow[] =
{
    { 'Q', CAPLOK, { L'q', L'Q' } },
    { 'A', CAPLOK, { L'a', L'A' } },
    { VK_BACK, 0, { L'\b', L'\b' } },
    /* Caps Lock takes the next row, the dead characters here */
    { 'D', SGCAPS, { WCH_DEAD, L'D' } },
    { W32K_KBD_NONE, 0, { L'd', 0x0110 } },
    { 'E', SGCAPS, { L'e', L'E' } },
    { 'E', 0, { 0x0259, 0x018f } },
    { 0 }
};

static VK_TO_WCHAR_TABLE Tables[] =
{
    { (PVK_TO_WCHARS1)Wide, 5, sizeof(Wide[0]) },
    { (PVK_TO_WCHARS1)Narrow, 2, sizeof(Narrow[0]) },
    { NULL, 0, 0 }
};

static DEADKEY DeadKeys[] =
{
    { MAKELONG(L'a', L'^'), 0x00e2, 0 },
    { MAKELONG(L'd', L'^'), 0x02dd, DKF_DEAD },
    { MAKELONG(L'a', 0x02dd), 0x1ea5, 0 },
    { MAKELONG(L'm', L'^'), 0x1e3f, 0 },
    { 0, 0, 0 }
};

static LIGATURE2 Ligatures[] = { { 'L', 0, { L'm', 0x0301 } }, { 0, 0, { 0 } } };

static KBDTABLES Table;
static W32K_KBD_LAYOUT Layout;
static WCHAR DeadChar;
static WCHAR Out[8];

static INT Press(UCHAR Vk, ULONG Keys)
{
    UCHAR State[256] = { 0 };

    if (Keys & KEYS_SHIFT)
        State[VK_SHIFT] = State[VK_LSHIFT] = 0x80;
    if (Keys & KEYS_RIGHT_SHIFT)
        State[VK_SHIFT] = State[VK_RSHIFT] = 0x80;
    if (Keys & KEYS_CTRL)
        State[VK_CONTROL] = 0x80;
    if (Keys & KEYS_ALT)
        State[VK_MENU] = 0x80;
    if (Keys & KEYS_CAPS)
        State[VK_CAPITAL] = 0x01;
    memset(Out, 0, sizeof(Out));
    return W32kTranslateKey(&Layout, &DeadChar, Vk, 0, State, Out, 0);
}

#define CHECK_KEY(Vk, Keys, Expected, First, Second) \
    do \
    { \
        INT Count = Press(Vk, Keys); \
        HOST_CHECK_MSG(Count == (Expected) && Out[0] == (First) && Out[1] == (Second), \
                       "line %d: %d characters, U+%04x U+%04x", __LINE__, Count, Out[0], Out[1]); \
    } while (0)

int main(void)
{
    Table.pCharModifiers = (PMODIFIERS)&Modifiers;
    Table.pVkToWcharTable = Tables;
    Table.pDeadKey = DeadKeys;
    Table.nLgMax = 2;
    Table.cbLgEntry = sizeof(Ligatures[0]);
    Table.pLigature = (PLIGATURE1)Ligatures;
    Layout.Tables = &Table;

    CHECK_KEY('Q', 0, 1, L'q', 0);
    CHECK_KEY('Q', KEYS_SHIFT, 1, L'Q', 0);
    CHECK_KEY('Q', KEYS_CAPS, 1, L'Q', 0);
    CHECK_KEY('Q', KEYS_CTRL | KEYS_ALT, 1, L'\\', 0);
    CHECK_KEY('Q', KEYS_CTRL, 1, 0x11, 0);
    CHECK_KEY('Q', KEYS_CTRL | KEYS_SHIFT, 0, 0, 0);
    HOST_CHECK(W32kVkToChar(&Table, 'Q') == 'Q' && W32kVkToChar(&Table, VK_OEM_6) == (0x80000000 | '^'));
    HOST_CHECK(W32kCharToVk(&Table, L'q') == 'Q' && W32kCharToVk(&Table, L'^') == VK_OEM_6);
    HOST_CHECK(W32kCharToVk(&Table, 0x1b) == VK_ESCAPE && W32kCharToVk(&Table, 0x1f) == MAKEWORD('_', KBDCTRL));

    CHECK_KEY('L', 0, 2, L'm', 0x0301);
    CHECK_KEY(VK_OEM_6, 0, -1, L'^', 0);
    CHECK_KEY('L', 0, 3, 0x1e3f, L'^');
    HOST_CHECK(Out[2] == 0x0301 && DeadChar == 0);

    CHECK_KEY('D', 0, -1, L'd', 0);
    CHECK_KEY('A', KEYS_CTRL, 1, 0x01, 0);
    CHECK_KEY('Z', KEYS_CTRL, 0, 0, 0);
    HOST_CHECK(DeadChar == L'd');
    CHECK_KEY('G', KEYS_CTRL, 2, L'd', 0x07);
    HOST_CHECK(DeadChar == 0);
    CHECK_KEY('G', KEYS_CTRL, 1, 0x07, 0);
    CHECK_KEY('D', KEYS_CAPS, 1, L'd', 0);
    CHECK_KEY('D', KEYS_CAPS | KEYS_SHIFT, 1, 0x0110, 0);
    CHECK_KEY('E', KEYS_CAPS, 1, 0x0259, 0);
    CHECK_KEY('E', KEYS_SHIFT, 1, L'E', 0);
    CHECK_KEY(VK_OEM_6, 0, -1, L'^', 0);
    CHECK_KEY('D', 0, -1, 0, 0);
    HOST_CHECK(DeadChar == 0x02dd);
    CHECK_KEY('A', 0, 1, 0x1ea5, 0);
    HOST_CHECK(DeadChar == 0);

    CHECK_KEY(VK_BACK, KEYS_SHIFT, 1, L'\b', 0);
    Table.fLocaleFlags = MAKELONG(KLLF_LRM_RLM, 1);
    CHECK_KEY(VK_BACK, 0, 1, L'\b', 0);
    CHECK_KEY(VK_BACK, KEYS_SHIFT, 1, 0x200e, 0);
    CHECK_KEY(VK_BACK, KEYS_RIGHT_SHIFT, 1, 0x200f, 0);
    CHECK_KEY(VK_BACK, KEYS_SHIFT | KEYS_RIGHT_SHIFT, 1, 0x200e, 0);
    return HOST_CHECK_DONE();
}
