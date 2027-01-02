/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Test the characters of keys with control, dead keys, Caps Lock and the number pad
 * COPYRIGHT:   Copyright 2027 LiberNT
 */

#include "precomp.h"

#define KEYS_SHIFT 0x01
#define KEYS_CTRL 0x02
#define KEYS_ALT 0x04
#define KEYS_CAPS 0x08
#define NO_STATE_CHANGE 0x04

static const WCHAR Us[] = L"00000409";
static const WCHAR French[] = L"0000040c";
static const WCHAR German[] = L"00000407";
static const WCHAR Hebrew[] = L"0000040d";
static const WCHAR Russian[] = L"00000419";
static const WCHAR SerbianCyrillic[] = L"00000c1a";
static const WCHAR Spanish[] = L"0000040a";

struct KeyCase
{
    const WCHAR *Layout;
    UCHAR Vk;
    UCHAR Keys;
    INT Count;
    WCHAR Char;
};

static const struct KeyCase KeyCases[] =
{
    { Us, 'A', 0, 1, L'a' },
    { Us, 'A', KEYS_CTRL, 1, 0x01 },
    { Us, 'A', KEYS_CTRL | KEYS_SHIFT, 1, 0x01 },
    /* A letter with a third character keeps its control character */
    { Spanish, 'E', KEYS_CTRL, 1, 0x05 },
    { Spanish, 'E', KEYS_CTRL | KEYS_CAPS, 1, 0x05 },
    { Spanish, 'E', KEYS_CTRL | KEYS_ALT, 1, 0x20ac },
    { German, 'Q', KEYS_CTRL, 1, 0x11 },
    { German, 'Q', KEYS_CTRL | KEYS_ALT, 1, L'@' },
    { French, 'E', KEYS_CTRL, 1, 0x05 },
    { Hebrew, 'E', KEYS_CTRL, 1, 0x05 },
    { Hebrew, 'E', KEYS_CTRL | KEYS_SHIFT, 1, 0x05 },
    /* Letters next to a third character of their own */
    { SerbianCyrillic, 'Q', 0, 1, 0x0459 },
    { SerbianCyrillic, 'W', 0, 1, 0x045a },
    { SerbianCyrillic, 'F', KEYS_SHIFT, 1, 0x0424 },
    { SerbianCyrillic, 'G', KEYS_CAPS, 1, 0x0413 },
    { SerbianCyrillic, 'V', 0, 1, 0x0432 },
    { SerbianCyrillic, 'B', 0, 1, 0x0431 },
    { SerbianCyrillic, 'N', 0, 1, 0x043d },
    { SerbianCyrillic, 'M', 0, 1, 0x043c },
    /* Alt with the number pad writes a code */
    { Us, VK_NUMPAD0, 0, 1, L'0' },
    { Us, VK_NUMPAD0, KEYS_ALT, 0, 0 },
    { Us, VK_NUMPAD9, KEYS_ALT, 0, 0 },
    { Us, VK_NUMPAD9, KEYS_SHIFT, 0, 0 },
    { Us, '9', KEYS_ALT, 1, L'9' },
};

static HKL Known[64];
static INT KnownCount;

static void UnloadNewLayouts(void)
{
    HKL Layouts[64];
    INT Count = GetKeyboardLayoutList(_countof(Layouts), Layouts);
    INT i, j;

    for (i = 0; i < Count; i++)
    {
        for (j = 0; j < KnownCount && Known[j] != Layouts[i]; j++)
            ;
        if (j == KnownCount)
            ok(UnloadKeyboardLayout(Layouts[i]), "layout %p was not unloaded, error %lu\n", Layouts[i], GetLastError());
    }
}

static HKL Load(const WCHAR *Name)
{
    HKL Layout = LoadKeyboardLayoutW(Name, KLF_NOTELLSHELL);

    ok(Layout != NULL, "LoadKeyboardLayoutW(%S) failed with %lu\n", Name, GetLastError());
    return Layout;
}

static INT Translate(HKL Layout, UINT Vk, UCHAR Keys, UINT Flags, WCHAR *Text, INT Size)
{
    BYTE State[256] = { 0 };

    if (Keys & KEYS_SHIFT)
        State[VK_SHIFT] = State[VK_LSHIFT] = 0x80;
    if (Keys & KEYS_CTRL)
        State[VK_CONTROL] = State[VK_LCONTROL] = 0x80;
    if (Keys & KEYS_ALT)
        State[VK_MENU] = State[VK_RMENU] = 0x80;
    if (Keys & KEYS_CAPS)
        State[VK_CAPITAL] = 0x01;
    ZeroMemory(Text, Size * sizeof(WCHAR));
    return ToUnicodeEx(Vk, MapVirtualKeyExW(Vk, MAPVK_VK_TO_VSC, Layout), State, Text, Size, Flags, Layout);
}

static void TestKeys(void)
{
    WCHAR Text[8];
    UINT i;
    INT Count;
    HKL Layout;

    for (i = 0; i < _countof(KeyCases); i++)
    {
        Layout = Load(KeyCases[i].Layout);
        Count = Translate(Layout, KeyCases[i].Vk, KeyCases[i].Keys, NO_STATE_CHANGE, Text, _countof(Text));
        ok(Count == KeyCases[i].Count, "%S key %#x with %#x gives %d characters, expected %d\n", KeyCases[i].Layout,
           KeyCases[i].Vk, KeyCases[i].Keys, Count, KeyCases[i].Count);
        ok(Text[0] == KeyCases[i].Char, "%S key %#x with %#x gives U+%04x, expected U+%04x\n", KeyCases[i].Layout,
           KeyCases[i].Vk, KeyCases[i].Keys, Text[0], KeyCases[i].Char);
    }
}

static void TestDeadKey(void)
{
    WCHAR Text[8];
    INT Count;
    HKL Layout = Load(French);

    Count = Translate(Layout, VK_OEM_6, 0, 0, Text, _countof(Text));
    ok(Count == -1 && Text[0] == L'^', "the dead key gives %d, U+%04x\n", Count, Text[0]);
    Count = Translate(Layout, 'A', KEYS_CTRL, 0, Text, _countof(Text));
    ok(Count == 1 && Text[0] == 0x01, "Ctrl+A gives %d, U+%04x\n", Count, Text[0]);
    Count = Translate(Layout, 'A', 0, 0, Text, _countof(Text));
    ok(Count == 1 && Text[0] == 0x00e2, "A after Ctrl+A gives %d, U+%04x\n", Count, Text[0]);
    Count = Translate(Layout, 'A', 0, 0, Text, _countof(Text));
    ok(Count == 1 && Text[0] == L'a', "the next A gives %d, U+%04x\n", Count, Text[0]);

    Count = Translate(Layout, VK_OEM_6, 0, 0, Text, _countof(Text));
    ok(Count == -1, "the dead key gives %d\n", Count);
    Count = Translate(Layout, 'E', KEYS_CTRL, 0, Text, _countof(Text));
    ok(Count == 1 && Text[0] == 0x05, "Ctrl+E gives %d, U+%04x\n", Count, Text[0]);
    Count = Translate(Layout, 'X', 0, 0, Text, _countof(Text));
    ok(Count == 2 && Text[0] == L'^' && Text[1] == L'x', "X gives %d, U+%04x U+%04x\n", Count, Text[0], Text[1]);
}

static void TestMapToChar(void)
{
    static const struct { const WCHAR *Layout; UINT Vk; UINT Char; } Cases[] =
    {
        { Us, 'A', 'A' },
        { Us, '1', '1' },
        { Us, VK_OEM_1, ';' },
        { Us, VK_F1, 0 },
        { Russian, 'A', 'A' },
        { Russian, 'Z', 'Z' },
        { Russian, VK_OEM_1, 0x0436 },
        { Russian, VK_OEM_COMMA, 0x0431 },
        { German, VK_OEM_1, 0x00fc },
        { German, VK_OEM_5, 0x80000000 | '^' },
        { French, VK_OEM_6, 0x80000000 | '^' },
        { French, '2', 0x00e9 },
        { Hebrew, 'E', 'E' },
        { SerbianCyrillic, 'Q', 'Q' },
    };
    UINT i, Char;

    for (i = 0; i < _countof(Cases); i++)
    {
        Char = MapVirtualKeyExW(Cases[i].Vk, MAPVK_VK_TO_CHAR, Load(Cases[i].Layout));
        ok(Char == Cases[i].Char, "%S key %#x is %#x, expected %#x\n", Cases[i].Layout, Cases[i].Vk, Char, Cases[i].Char);
    }
}

static void TestKeyScan(void)
{
    static const struct { const WCHAR *Layout; WCHAR Char; USHORT Key; } Cases[] =
    {
        { Us, L'a', 0x0041 },
        { Us, L'A', 0x0141 },
        { Us, L'\b', 0x0008 },
        { Us, L'\t', 0x0009 },
        { Us, L'\r', 0x000d },
        { Us, L'\n', 0x020d },
        { Us, 0x01, 0x0241 },
        { Us, 0x1a, 0x025a },
        { Us, 0x1b, 0x001b },
        { German, 0x1b, 0x001b },
        { German, L'^', 0x00dc },
        { German, L'`', 0x01dd },
        { German, 0x00b4, 0x00dd },
        { German, L'@', 0x0651 },
        { French, 0x1b, 0x001b },
        { French, L'^', 0x00dd },
        { French, 0x00a8, 0x01dd },
        { Spanish, 0x1f, 0x025f },
        { Russian, 0x1d, 0x025d },
        { Us, 0x0431, 0xffff },
    };
    USHORT Key;
    UINT i;

    for (i = 0; i < _countof(Cases); i++)
    {
        Key = (USHORT)VkKeyScanExW(Cases[i].Char, Load(Cases[i].Layout));
        ok(Key == Cases[i].Key, "%S U+%04x is key %#x, expected %#x\n", Cases[i].Layout, Cases[i].Char, Key, Cases[i].Key);
    }
}

START_TEST(KeyTranslation)
{
    KnownCount = GetKeyboardLayoutList(_countof(Known), Known);
    TestKeys();
    TestDeadKey();
    TestMapToChar();
    TestKeyScan();
    UnloadNewLayouts();
}
