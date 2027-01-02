/*
 * PROJECT:     LiberNT Keyboard Layouts
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Persian keyboard layout
 * COPYRIGHT:   Copyright 2026 Ahmed ARIF <arif.ing@outlook.com>
 */

#define WIN32_NO_STATUS
#include <stdarg.h>
#include <windef.h>
#include <winuser.h>
#include <ndk/kbd.h>

#ifdef KBDFA_STANDARD

static USHORT variant_scancodes[] = {
    0xff, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36,
    0x37, 0x38, 0x39, 0x30, 0xbd, 0xbb, 0x08, 0x09,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49,
    0x4f, 0x50, 0xdb, 0xdd, 0x0d, 0xa2, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0xba,
    0xde, 0xc0, 0xa0, 0xdc, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0xbc, 0xbe, 0xbf, 0xa1 | KBDEXT, 0x6a | KBDMULTIVK,
    0xa4, 0x20, 0x14, 0x70, 0x71, 0x72, 0x73, 0x74,
    0x75, 0x76, 0x77, 0x78, 0x79, 0x90 | KBDEXT | KBDMULTIVK, 0x91 | KBDMULTIVK, 0x24 | KBDNUMPAD | KBDSPECIAL,
    0x26 | KBDNUMPAD | KBDSPECIAL, 0x21 | KBDNUMPAD | KBDSPECIAL, 0x6d, 0x25 | KBDNUMPAD | KBDSPECIAL, 0x0c | KBDNUMPAD | KBDSPECIAL, 0x27 | KBDNUMPAD | KBDSPECIAL, 0x6b, 0x23 | KBDNUMPAD | KBDSPECIAL,
    0x28 | KBDNUMPAD | KBDSPECIAL, 0x22 | KBDNUMPAD | KBDSPECIAL, 0x2d | KBDNUMPAD | KBDSPECIAL, 0x2e | KBDNUMPAD | KBDSPECIAL, 0x2c, 0xff, 0xe2, 0x7a,
    0x7b, 0x0c, 0xee, 0xf1, 0xea, 0xf9, 0xf5, 0xf3,
    0xff, 0xff, 0xfb, 0x2f, 0x7c, 0x7d, 0x7e, 0x7f,
    0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86, 0xed,
    0xff, 0xe9, 0xff, 0xc1, 0xff, 0xff, 0x87, 0xff,
    0xff, 0xff, 0xff, 0xeb, 0x09, 0xff, 0xc2,
};

static VSC_VK variant_e0[] = {
    { 0x10, 0xb1 | KBDEXT },
    { 0x19, 0xb0 | KBDEXT },
    { 0x1c, 0x0d | KBDEXT },
    { 0x1d, 0xa3 | KBDEXT },
    { 0x20, 0xad | KBDEXT },
    { 0x21, 0xb7 | KBDEXT },
    { 0x22, 0xb3 | KBDEXT },
    { 0x24, 0xb2 | KBDEXT },
    { 0x2e, 0xae | KBDEXT },
    { 0x30, 0xaf | KBDEXT },
    { 0x32, 0xac | KBDEXT },
    { 0x35, 0x6f | KBDEXT },
    { 0x37, 0x2c | KBDEXT },
    { 0x38, 0xa5 | KBDEXT },
    { 0x46, 0x03 | KBDEXT },
    { 0x47, 0x24 | KBDEXT },
    { 0x48, 0x26 | KBDEXT },
    { 0x49, 0x21 | KBDEXT },
    { 0x4b, 0x25 | KBDEXT },
    { 0x4d, 0x27 | KBDEXT },
    { 0x4f, 0x23 | KBDEXT },
    { 0x50, 0x28 | KBDEXT },
    { 0x51, 0x22 | KBDEXT },
    { 0x52, 0x2d | KBDEXT },
    { 0x53, 0x2e | KBDEXT },
    { 0x5b, 0x5b | KBDEXT },
    { 0x5c, 0x5c | KBDEXT },
    { 0x5d, 0x5d | KBDEXT },
    { 0x5f, 0x5f | KBDEXT },
    { 0x65, 0xaa | KBDEXT },
    { 0x66, 0xab | KBDEXT },
    { 0x67, 0xa8 | KBDEXT },
    { 0x68, 0xa9 | KBDEXT },
    { 0x69, 0xa7 | KBDEXT },
    { 0x6a, 0xa6 | KBDEXT },
    { 0x6b, 0xb6 | KBDEXT },
    { 0x6c, 0xb4 | KBDEXT },
    { 0x6d, 0xb5 | KBDEXT },
    { 0, 0 }
};

static VSC_VK variant_e1[] = {
    { 0x1d, 0x13 },
    { 0, 0 }
};

static VK_TO_BIT variant_modifier_keys[] = {
    { VK_SHIFT, KBDSHIFT },
    { VK_CONTROL, KBDCTRL },
    { VK_MENU, KBDALT },
    { 0, 0 }
};

static MODIFIERS variant_modifiers = {
    variant_modifier_keys, 3, { 0, 1, 2, 3 }
};

static VK_TO_WCHARS4 variant_characters[] = {
    { VK_ESCAPE, 0, { 0x001b, 0x001b, 0x001b, WCH_NONE } },
    { '1', 0, { 0x06f1, 0x0021, WCH_NONE, 0x200d } },
    { '2', 0, { 0x06f2, 0x066c, WCH_NONE, 0x200c } },
    { '3', 0, { 0x06f3, 0x066b, WCH_NONE, 0x200e } },
    { '4', 0, { 0x06f4, WCH_LGTR, WCH_NONE, 0x200f } },
    { '5', 0, { 0x06f5, 0x066a, WCH_NONE, WCH_NONE } },
    { '6', 0, { 0x06f6, 0x00d7, WCH_NONE, WCH_NONE } },
    { '7', 0, { 0x06f7, 0x060c, WCH_NONE, WCH_NONE } },
    { '8', 0, { 0x06f8, 0x002a, WCH_NONE, WCH_NONE } },
    { '9', 0, { 0x06f9, 0x0029, WCH_NONE, WCH_NONE } },
    { '0', 0, { 0x06f0, 0x0028, WCH_NONE, WCH_NONE } },
    { VK_OEM_MINUS, 0, { 0x002d, 0x0640, WCH_NONE, WCH_NONE } },
    { VK_OEM_PLUS, 0, { 0x003d, 0x002b, WCH_NONE, WCH_NONE } },
    { VK_BACK, 0, { 0x0008, 0x0008, 0x007f, WCH_NONE } },
    { VK_TAB, 0, { 0x0009, 0x0009, WCH_NONE, WCH_NONE } },
    { 'Q', 0, { 0x0636, 0x0652, 0x0011, 0x0011 } },
    { 'W', 0, { 0x0635, 0x064c, 0x0017, 0x0017 } },
    { 'E', 0, { 0x062b, 0x064d, 0x0005, 0x0005 } },
    { 'R', 0, { 0x0642, 0x064b, 0x0012, 0x0012 } },
    { 'T', 0, { 0x0641, 0x064f, 0x0014, 0x0014 } },
    { 'Y', 0, { 0x063a, 0x0650, 0x0019, 0x0019 } },
    { 'U', 0, { 0x0639, 0x064e, 0x0015, 0x0015 } },
    { 'I', 0, { 0x0647, 0x0651, 0x0009, 0x0009 } },
    { 'O', 0, { 0x062e, 0x005d, 0x000f, 0x000f } },
    { 'P', 0, { 0x062d, 0x005b, 0x0010, 0x0010 } },
    { VK_OEM_4, 0, { 0x062c, 0x007d, 0x001b, WCH_NONE } },
    { VK_OEM_6, 0, { 0x0686, 0x007b, 0x001d, WCH_NONE } },
    { VK_RETURN, 0, { 0x000d, 0x000d, 0x000a, WCH_NONE } },
    { 'A', 0, { 0x0634, 0x0624, 0x0001, 0x0001 } },
    { 'S', 0, { 0x0633, 0x0626, 0x0013, 0x0013 } },
    { 'D', 0, { 0x06cc, 0x064a, 0x0004, 0x0004 } },
    { 'F', 0, { 0x0628, 0x0625, 0x0006, 0x0006 } },
    { 'G', 0, { 0x0644, 0x0623, 0x0007, 0x0007 } },
    { 'H', 0, { 0x0627, 0x0622, 0x0008, 0x0008 } },
    { 'J', 0, { 0x062a, 0x0629, 0x000a, 0x000a } },
    { 'K', 0, { 0x0646, 0x00bb, 0x000b, 0x000b } },
    { 'L', 0, { 0x0645, 0x00ab, 0x000c, 0x000c } },
    { VK_OEM_1, 0, { 0x06a9, 0x003a, WCH_NONE, WCH_NONE } },
    { VK_OEM_7, 0, { 0x06af, 0x061b, WCH_NONE, WCH_NONE } },
    { VK_OEM_3, 0, { 0x200d, 0x200d, WCH_NONE, WCH_NONE } },
    { VK_OEM_5, 0, { 0x005c, 0x007c, 0x001c, WCH_NONE } },
    { 'Z', 0, { 0x0638, 0x0643, 0x001a, 0x001a } },
    { 'X', 0, { 0x0637, 0x0637, 0x0018, 0x0018 } },
    { 'C', 0, { 0x0632, 0x0698, 0x0003, 0x0003 } },
    { 'V', 0, { 0x0631, 0x0670, 0x0016, 0x0016 } },
    { 'B', 0, { 0x0630, 0x200c, 0x0002, 0x0002 } },
    { 'N', 0, { 0x062f, 0x0654, 0x000e, 0x000e } },
    { 'M', 0, { 0x067e, 0x0621, 0x000d, 0x000d } },
    { VK_OEM_COMMA, 0, { 0x0648, 0x003e, WCH_NONE, WCH_NONE } },
    { VK_OEM_PERIOD, 0, { 0x002e, 0x003c, WCH_NONE, WCH_NONE } },
    { VK_OEM_2, 0, { 0x002f, 0x061f, WCH_NONE, WCH_NONE } },
    { VK_SPACE, 0, { 0x0020, 0x200c, 0x0020, WCH_NONE } },
    { VK_OEM_102, 0, { 0x005c, 0x007c, WCH_NONE, WCH_NONE } },
    { VK_DECIMAL, 0, { 0x002e, 0x002e, WCH_NONE, WCH_NONE } },
    { VK_MULTIPLY, 0, { 0x002a, 0x002a, WCH_NONE, WCH_NONE } },
    { VK_ADD, 0, { 0x002b, 0x002b, WCH_NONE, WCH_NONE } },
    { VK_SUBTRACT, 0, { 0x002d, 0x002d, WCH_NONE, WCH_NONE } },
    { VK_DIVIDE, 0, { 0x002f, 0x002f, WCH_NONE, WCH_NONE } },
    { 0, 0, { 0 } }
};

static VK_TO_WCHARS1 variant_keypad[] = {
    { VK_NUMPAD0, 0, { '0' } },
    { VK_NUMPAD1, 0, { '1' } },
    { VK_NUMPAD2, 0, { '2' } },
    { VK_NUMPAD3, 0, { '3' } },
    { VK_NUMPAD4, 0, { '4' } },
    { VK_NUMPAD5, 0, { '5' } },
    { VK_NUMPAD6, 0, { '6' } },
    { VK_NUMPAD7, 0, { '7' } },
    { VK_NUMPAD8, 0, { '8' } },
    { VK_NUMPAD9, 0, { '9' } },
    { 0, 0, { 0 } }
};

static VK_TO_WCHAR_TABLE variant_character_tables[] = {
    { (PVK_TO_WCHARS1)variant_characters, 4, sizeof(variant_characters[0]) },
    { (PVK_TO_WCHARS1)variant_keypad, 1, sizeof(variant_keypad[0]) },
    { NULL, 0, 0 }
};

static LIGATURE4 variant_ligatures[] = {
    { '4', 1, { 0x0631, 0x06cc, 0x0627, 0x0644 } },
    { 0, 0, { 0 } }
};

static VSC_LPWSTR variant_key_names[] = {
    { 0x01, L"Esc" },
    { 0x02, L"\u06f1" },
    { 0x03, L"\u06f2" },
    { 0x04, L"\u06f3" },
    { 0x05, L"\u06f4" },
    { 0x06, L"\u06f5" },
    { 0x07, L"\u06f6" },
    { 0x08, L"\u06f7" },
    { 0x09, L"\u06f8" },
    { 0x0a, L"\u06f9" },
    { 0x0b, L"\u06f0" },
    { 0x0c, L"-" },
    { 0x0d, L"=" },
    { 0x0e, L"Backspace" },
    { 0x0f, L"Tab" },
    { 0x10, L"Q" },
    { 0x11, L"W" },
    { 0x12, L"E" },
    { 0x13, L"R" },
    { 0x14, L"T" },
    { 0x15, L"Y" },
    { 0x16, L"U" },
    { 0x17, L"I" },
    { 0x18, L"O" },
    { 0x19, L"P" },
    { 0x1a, L"\u062c" },
    { 0x1b, L"\u0686" },
    { 0x1c, L"Enter" },
    { 0x1d, L"Ctrl" },
    { 0x1e, L"A" },
    { 0x1f, L"S" },
    { 0x20, L"D" },
    { 0x21, L"F" },
    { 0x22, L"G" },
    { 0x23, L"H" },
    { 0x24, L"J" },
    { 0x25, L"K" },
    { 0x26, L"L" },
    { 0x27, L"\u06a9" },
    { 0x28, L"\u06af" },
    { 0x29, L"\u200d" },
    { 0x2a, L"Shift" },
    { 0x2b, L"\\" },
    { 0x2c, L"Z" },
    { 0x2d, L"X" },
    { 0x2e, L"C" },
    { 0x2f, L"V" },
    { 0x30, L"B" },
    { 0x31, L"N" },
    { 0x32, L"M" },
    { 0x33, L"\u0648" },
    { 0x34, L"." },
    { 0x35, L"/" },
    { 0x36, L"Right Shift" },
    { 0x37, L"Num *" },
    { 0x38, L"Alt" },
    { 0x39, L"Space" },
    { 0x3a, L"Caps Lock" },
    { 0x3b, L"F1" },
    { 0x3c, L"F2" },
    { 0x3d, L"F3" },
    { 0x3e, L"F4" },
    { 0x3f, L"F5" },
    { 0x40, L"F6" },
    { 0x41, L"F7" },
    { 0x42, L"F8" },
    { 0x43, L"F9" },
    { 0x44, L"F10" },
    { 0x45, L"Pause" },
    { 0x46, L"Scroll Lock" },
    { 0x47, L"Num 7" },
    { 0x48, L"Num 8" },
    { 0x49, L"Num 9" },
    { 0x4a, L"Num -" },
    { 0x4b, L"Num 4" },
    { 0x4c, L"Num 5" },
    { 0x4d, L"Num 6" },
    { 0x4e, L"Num +" },
    { 0x4f, L"Num 1" },
    { 0x50, L"Num 2" },
    { 0x51, L"Num 3" },
    { 0x52, L"Num 0" },
    { 0x53, L"Num Del" },
    { 0x54, L"Sys Req" },
    { 0x56, L"\\" },
    { 0x57, L"F11" },
    { 0x58, L"F12" },
    { 0x7c, L"F13" },
    { 0x7e, L"F15" },
    { 0, NULL }
};

static VSC_LPWSTR variant_key_names_extended[] = {
    { 0x10, L"Q" },
    { 0x19, L"P" },
    { 0x1c, L"Num Enter" },
    { 0x1d, L"Right Ctrl" },
    { 0x20, L"D" },
    { 0x21, L"F" },
    { 0x22, L"G" },
    { 0x24, L"J" },
    { 0x2e, L"C" },
    { 0x30, L"B" },
    { 0x32, L"M" },
    { 0x35, L"Num /" },
    { 0x37, L"Prnt Scrn" },
    { 0x38, L"Right Alt" },
    { 0x46, L"Break" },
    { 0x47, L"Home" },
    { 0x48, L"Up" },
    { 0x49, L"Page Up" },
    { 0x4b, L"Left" },
    { 0x4d, L"Right" },
    { 0x4f, L"End" },
    { 0x50, L"Down" },
    { 0x51, L"Page Down" },
    { 0x52, L"Insert" },
    { 0x53, L"Delete" },
    { 0x5b, L"Left <LiberNT>" },
    { 0x5c, L"Right <LiberNT>" },
    { 0x5d, L"Application" },
    { 0, NULL }
};

static KBDTABLES variant_layout = {
    &variant_modifiers, variant_character_tables, NULL,
    variant_key_names, variant_key_names_extended, NULL,
    variant_scancodes, RTL_NUMBER_OF(variant_scancodes), variant_e0, variant_e1,
    MAKELONG(0, KBD_VERSION), 4, sizeof(variant_ligatures[0]), (PLIGATURE1)variant_ligatures, 0, 0
};

PKBDTABLES WINAPI KbdLayerDescriptor(VOID)
{
    return &variant_layout;
}

#else

#if defined(_MSC_VER) && defined(_M_IA64)
#define LAYOUT static __declspec(allocate(".data"))
#elif defined(_MSC_VER)
#pragma data_seg(".data")
#define LAYOUT static
#else
#define LAYOUT static __attribute__((section(".data")))
#endif

/* win32k reads the tables straight from .data, and a virtual key of 0xff means that the scan code has none. */
#define NONE    0xff
#define PAD(vk) ((vk) | KBDNUMPAD | KBDSPECIAL)

/* Persian letters, by their Unicode names */
enum
{
    COMMA = 0x060c, SEMICOLON = 0x061b, QUESTION = 0x061f, HAMZA = 0x0621, ALEF_MADDA = 0x0622, ALEF_HAMZA = 0x0623,
    WAW_HAMZA = 0x0624, ALEF_HAMZA_BELOW = 0x0625, YEH_HAMZA = 0x0626, ALEF = 0x0627, BEH = 0x0628, TEH_MARBUTA = 0x0629,
    TEH = 0x062a, THEH = 0x062b, JEEM = 0x062c, HAH = 0x062d, KHAH = 0x062e, DAL = 0x062f, THAL = 0x0630, REH = 0x0631,
    ZAIN = 0x0632, SEEN = 0x0633, SHEEN = 0x0634, SAD = 0x0635, DAD = 0x0636, TAH = 0x0637, ZAH = 0x0638, AIN = 0x0639,
    GHAIN = 0x063a, TATWEEL = 0x0640, FEH = 0x0641, QAF = 0x0642, LAM = 0x0644, MEEM = 0x0645, NOON = 0x0646, HEH = 0x0647,
    WAW = 0x0648, YEH = 0x064a, FATHATAN = 0x064b, DAMMATAN = 0x064c, KASRATAN = 0x064d, FATHA = 0x064e, DAMMA = 0x064f,
    KASRA = 0x0650, SHADDA = 0x0651, PEH = 0x067e, TCHEH = 0x0686, JEH = 0x0698, KEHEH = 0x06a9, GAF = 0x06af,
    HEH_YEH = 0x06c0, HEH_GOAL = 0x06c1, FARSI_YEH = 0x06cc,
    ZWNJ = 0x200c, ZWJ = 0x200d, LRM = 0x200e, RLM = 0x200f, DIVISION = 0x00f7, TIMES = 0x00d7, LAQUO = 0x00ab, RAQUO = 0x00bb
};

LAYOUT USHORT FaVirtualKey[] =
{
    [0x00] = NONE, VK_ESCAPE, '1', '2', '3', '4', '5', '6',
    [0x08] = '7', '8', '9', '0', VK_OEM_MINUS, VK_OEM_PLUS, VK_BACK, VK_TAB,
    [0x10] = 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I',
    [0x18] = 'O', 'P', VK_OEM_4, VK_OEM_6, VK_RETURN, VK_LCONTROL, 'A', 'S',
    [0x20] = 'D', 'F', 'G', 'H', 'J', 'K', 'L', VK_OEM_1,
    [0x28] = VK_OEM_7, VK_OEM_3, VK_LSHIFT, VK_OEM_5, 'Z', 'X', 'C', 'V',
    [0x30] = 'B', 'N', 'M', VK_OEM_COMMA, VK_OEM_PERIOD, VK_OEM_2, VK_RSHIFT | KBDEXT, VK_MULTIPLY | KBDMULTIVK,
    [0x38] = VK_LMENU, VK_SPACE, VK_CAPITAL, VK_F1, VK_F2, VK_F3, VK_F4, VK_F5,
    [0x40] = VK_F6, VK_F7, VK_F8, VK_F9, VK_F10, VK_NUMLOCK | KBDEXT | KBDMULTIVK, VK_SCROLL | KBDMULTIVK, PAD(VK_HOME),
    [0x48] = PAD(VK_UP), PAD(VK_PRIOR), VK_SUBTRACT, PAD(VK_LEFT), PAD(VK_CLEAR), PAD(VK_RIGHT), VK_ADD, PAD(VK_END),
    [0x50] = PAD(VK_DOWN), PAD(VK_NEXT), PAD(VK_INSERT), PAD(VK_DELETE), VK_SNAPSHOT, NONE, VK_OEM_102, VK_F11,
    [0x58] = VK_F12, VK_CLEAR, VK_OEM_WSCTRL, VK_OEM_FINISH, VK_OEM_JUMP, VK_EREOF, VK_OEM_BACKTAB, VK_OEM_AUTO,
    [0x60] = NONE, VK_ZOOM, VK_HELP, VK_F13, VK_F14, VK_F15, VK_F16, VK_F17,
    [0x68] = VK_F18, VK_F19, VK_F20, VK_F21, VK_F22, VK_F23, VK_OEM_PA3, NONE,
    [0x70] = VK_OEM_RESET, NONE, 0xc1, NONE, NONE, VK_F24, NONE, NONE,
    [0x78] = NONE, NONE, VK_OEM_PA1, VK_TAB, 0xc2, NONE, NONE,
};

/* Scan codes behind an E0 prefix */
#define E0(code, vk) { code, (vk) | KBDEXT }
LAYOUT VSC_VK FaPrefixE0[] =
{
    /* Media and browser keys */
    E0(0x10, VK_MEDIA_PREV_TRACK), E0(0x19, VK_MEDIA_NEXT_TRACK), E0(0x1d, VK_RCONTROL), E0(0x20, VK_VOLUME_MUTE),
    E0(0x21, VK_LAUNCH_APP2), E0(0x22, VK_MEDIA_PLAY_PAUSE), E0(0x24, VK_MEDIA_STOP), E0(0x2e, VK_VOLUME_DOWN),
    E0(0x30, VK_VOLUME_UP), E0(0x32, VK_BROWSER_HOME), E0(0x35, VK_DIVIDE), E0(0x37, VK_SNAPSHOT), E0(0x38, VK_RMENU),
    /* Navigation block */
    E0(0x47, VK_HOME), E0(0x48, VK_UP), E0(0x49, VK_PRIOR), E0(0x4b, VK_LEFT), E0(0x4d, VK_RIGHT), E0(0x4f, VK_END),
    E0(0x50, VK_DOWN), E0(0x51, VK_NEXT), E0(0x52, VK_INSERT), E0(0x53, VK_DELETE),
    /* System keys, and the rest of the media keys */
    E0(0x5b, VK_LWIN), E0(0x5c, VK_RWIN), E0(0x5d, VK_APPS), E0(0x5f, VK_SLEEP), E0(0x65, VK_BROWSER_SEARCH),
    E0(0x66, VK_BROWSER_FAVORITES), E0(0x67, VK_BROWSER_REFRESH), E0(0x68, VK_BROWSER_STOP), E0(0x69, VK_BROWSER_FORWARD),
    E0(0x6a, VK_BROWSER_BACK), E0(0x6b, VK_LAUNCH_APP1), E0(0x6c, VK_LAUNCH_MAIL), E0(0x6d, VK_LAUNCH_MEDIA_SELECT),
    E0(0x1c, VK_RETURN), E0(0x46, VK_CANCEL),
    { 0 }
};

LAYOUT VSC_VK FaPrefixE1[] = { { 0x1d, VK_PAUSE }, { 0 } };

/* Columns of the character tables: plain, Shift, Ctrl, Shift+Ctrl */
LAYOUT VK_TO_BIT FaShiftKeys[] = { { VK_SHIFT, KBDSHIFT }, { VK_CONTROL, KBDCTRL }, { VK_MENU, KBDALT }, { 0 } };
LAYOUT MODIFIERS FaColumns = { FaShiftKeys, 3, { 0, 1, 2, 3 } };

LAYOUT VK_TO_WCHARS2 FaPlainShift[] =
{
    { VK_OEM_3, 0, { DIVISION, TIMES } },
    { '5', 0, { '5', '%' } }, { '7', 0, { '7', '&' } }, { '8', 0, { '8', '*' } }, { '9', 0, { '9', ')' } },
    { VK_OEM_PLUS, 0, { '=', '+' } },

    { 'Q', 0, { DAD, FATHATAN } }, { 'W', 0, { SAD, DAMMATAN } }, { 'E', 0, { THEH, KASRATAN } }, { 'R', 0, { QAF, WCH_LGTR } },
    { 'T', 0, { FEH, COMMA } }, { 'Y', 0, { GHAIN, SEMICOLON } }, { 'U', 0, { AIN, ',' } }, { 'I', 0, { HEH, ']' } },
    { 'O', 0, { KHAH, '[' } }, { 'P', 0, { HAH, '\\' } },

    { 'A', 0, { SHEEN, FATHA } }, { 'S', 0, { SEEN, DAMMA } }, { 'D', 0, { FARSI_YEH, KASRA } }, { 'F', 0, { BEH, SHADDA } },
    { 'G', 0, { LAM, HEH_YEH } }, { 'H', 0, { ALEF, ALEF_MADDA } }, { 'J', 0, { TEH, TATWEEL } }, { 'K', 0, { NOON, LAQUO } },
    { 'L', 0, { MEEM, RAQUO } }, { VK_OEM_1, 0, { KEHEH, ':' } }, { VK_OEM_7, 0, { GAF, '"' } },

    { 'Z', 0, { ZAH, TEH_MARBUTA } }, { 'X', 0, { TAH, YEH } }, { 'C', 0, { ZAIN, JEH } }, { 'V', 0, { REH, WAW_HAMZA } },
    { 'B', 0, { THAL, ALEF_HAMZA_BELOW } }, { 'N', 0, { DAL, ALEF_HAMZA } }, { 'M', 0, { YEH_HAMZA, HAMZA } },
    { VK_OEM_COMMA, 0, { WAW, '<' } }, { VK_OEM_PERIOD, 0, { '.', '>' } }, { VK_OEM_2, 0, { '/', QUESTION } },
    { VK_OEM_102, 0, { PEH, '|' } },

    { VK_DECIMAL, 0, { '.', '.' } }, { VK_TAB, 0, { '\t', '\t' } }, { VK_ADD, 0, { '+', '+' } },
    { VK_DIVIDE, 0, { '/', '/' } }, { VK_MULTIPLY, 0, { '*', '*' } }, { VK_SUBTRACT, 0, { '-', '-' } },
    { 0 }
};

LAYOUT VK_TO_WCHARS3 FaPlainShiftCtrl[] =
{
    { '0', 0, { '0', '(', HEH_GOAL } },
    { VK_OEM_4, 0, { JEEM, '}', 0x1b } }, { VK_OEM_6, 0, { TCHEH, '{', 0x1d } }, { VK_OEM_5, 0, { PEH, '|', 0x1c } },
    { VK_BACK, 0, { 0x08, 0x08, 0x7f } }, { VK_ESCAPE, 0, { 0x1b, 0x1b, 0x1b } }, { VK_RETURN, 0, { '\r', '\r', '\n' } },
    { VK_SPACE, 0, { ' ', ' ', ' ' } }, { VK_CANCEL, 0, { 0x03, 0x03, 0x03 } },
    { 0 }
};

LAYOUT VK_TO_WCHARS4 FaAllColumns[] =
{
    { '1', 0, { '1', '!', WCH_NONE, ZWJ } }, { '2', 0, { '2', '@', WCH_NONE, ZWNJ } },
    { '3', 0, { '3', '#', WCH_NONE, LRM } }, { '4', 0, { '4', '$', WCH_NONE, RLM } },
    { '6', 0, { '6', '^', WCH_NONE, 0x1e } }, { VK_OEM_MINUS, 0, { '-', '_', WCH_NONE, 0x1f } },
    { 0 }
};

LAYOUT VK_TO_WCHARS1 FaNumericPad[] =
{
    { VK_NUMPAD0, 0, { '0' } }, { VK_NUMPAD1, 0, { '1' } }, { VK_NUMPAD2, 0, { '2' } }, { VK_NUMPAD3, 0, { '3' } },
    { VK_NUMPAD4, 0, { '4' } }, { VK_NUMPAD5, 0, { '5' } }, { VK_NUMPAD6, 0, { '6' } }, { VK_NUMPAD7, 0, { '7' } },
    { VK_NUMPAD8, 0, { '8' } }, { VK_NUMPAD9, 0, { '9' } },
    { 0 }
};

/* The pad comes last, so that a character finds its key in the main block first. */
LAYOUT VK_TO_WCHAR_TABLE FaCharacters[] =
{
    { (PVK_TO_WCHARS1)FaPlainShiftCtrl, 3, sizeof(FaPlainShiftCtrl[0]) },
    { (PVK_TO_WCHARS1)FaAllColumns, 4, sizeof(FaAllColumns[0]) },
    { (PVK_TO_WCHARS1)FaPlainShift, 2, sizeof(FaPlainShift[0]) },
    { FaNumericPad, 1, sizeof(FaNumericPad[0]) },
    { NULL }
};

LAYOUT VSC_LPWSTR FaKeyNames[] =
{
    { 0x01, L"Esc" }, { 0x0e, L"Backspace" }, { 0x0f, L"Tab" }, { 0x1c, L"Enter" }, { 0x1d, L"Ctrl" }, { 0x2a, L"Shift" },
    { 0x36, L"Right Shift" }, { 0x37, L"Num *" }, { 0x38, L"Alt" }, { 0x39, L"Space" }, { 0x3a, L"CAPLOK Lock" },
    { 0x3b, L"F1" }, { 0x3c, L"F2" }, { 0x3d, L"F3" }, { 0x3e, L"F4" }, { 0x3f, L"F5" },
    { 0x40, L"F6" }, { 0x41, L"F7" }, { 0x42, L"F8" }, { 0x43, L"F9" }, { 0x44, L"F10" },
    { 0x45, L"Pause" }, { 0x46, L"Scroll Lock" },
    { 0x47, L"Num 7" }, { 0x48, L"Num 8" }, { 0x49, L"Num 9" }, { 0x4a, L"Num -" },
    { 0x4b, L"Num 4" }, { 0x4c, L"Num 5" }, { 0x4d, L"Num 6" }, { 0x4e, L"Num +" },
    { 0x4f, L"Num 1" }, { 0x50, L"Num 2" }, { 0x51, L"Num 3" }, { 0x52, L"Num 0" }, { 0x53, L"Num Del" },
    { 0x54, L"Sys Req" }, { 0x57, L"F11" }, { 0x58, L"F12" },
    { 0x7c, L"F13" }, { 0x7d, L"F14" }, { 0x7e, L"F15" }, { 0x7f, L"F16" }, { 0x80, L"F17" }, { 0x81, L"F18" },
    { 0x82, L"F19" }, { 0x83, L"F20" }, { 0x84, L"F21" }, { 0x85, L"F22" }, { 0x86, L"F23" }, { 0x87, L"F24" },
    { 0 }
};

LAYOUT VSC_LPWSTR FaPrefixedKeyNames[] =
{
    { 0x1c, L"Num Enter" }, { 0x1d, L"Right Control" }, { 0x35, L"Num /" }, { 0x37, L"Prnt Scrn" }, { 0x38, L"Right Alt" },
    { 0x45, L"Num Lock" }, { 0x46, L"Break" }, { 0x47, L"Home" }, { 0x48, L"Up" }, { 0x49, L"Page Up" }, { 0x4b, L"Left" },
    { 0x4d, L"Right" }, { 0x4f, L"End" }, { 0x50, L"Down" }, { 0x51, L"Page Down" }, { 0x52, L"Insert" }, { 0x53, L"Delete" },
    { 0x54, L"<LiberNT>" }, { 0x56, L"Help" }, { 0x5b, L"Left <LiberNT>" }, { 0x5c, L"Right <LiberNT>" },
    { 0x5d, L"Application" },
    { 0 }
};

/* Shift+R types the word "rial". */
LAYOUT LIGATURE4 FaLigatures[] = { { 'R', 1, { REH, YEH, ALEF, LAM } }, { 0 } };

LAYOUT KBDTABLES FaLayout =
{
    .pCharModifiers = &FaColumns,
    .pVkToWcharTable = FaCharacters,
    .pKeyNames = FaKeyNames,
    .pKeyNamesExt = FaPrefixedKeyNames,
    .pusVSCtoVK = FaVirtualKey,
    .bMaxVSCtoVK = RTL_NUMBER_OF(FaVirtualKey),
    .pVSCtoVK_E0 = FaPrefixE0,
    .pVSCtoVK_E1 = FaPrefixE1,
    .fLocaleFlags = MAKELONG(0, KBD_VERSION),
    .nLgMax = 4,
    .cbLgEntry = sizeof(FaLigatures[0]),
    .pLigature = (PLIGATURE1)FaLigatures,
};

PKBDTABLES
WINAPI
KbdLayerDescriptor(VOID)
{
    return &FaLayout;
}

#endif
