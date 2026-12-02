#include "precomp.h"

START_TEST(RtlHashUnicodeString)
{
    static WCHAR Lower[] = {L'a', 0, L'b', 0};
    static WCHAR Upper[] = {L'A', 0, L'B', 0};
    static WCHAR Different[] = {L'a', 0, L'c', 0};
    static const struct
    {
        WCHAR *Text;
        USHORT Chars;
        BOOLEAN IgnoreCase;
        ULONG Hash;
    } Cases[] =
    {
        {Lower, 3, FALSE, 0x2fc3e043},
        {Lower, 3, TRUE, 0x2001f003},
        {Upper, 3, TRUE, 0x2001f003},
        {Different, 3, FALSE, 0x2fc3e044},
        {Lower, 1, FALSE, 0x61},
    };

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        UNICODE_STRING String;
        ULONG Hash = 0;
        NTSTATUS Status;

        String.Buffer = Cases[Index].Text;
        String.Length = (USHORT)(Cases[Index].Chars * sizeof(WCHAR));
        String.MaximumLength = sizeof(Lower);
        Status = RtlHashUnicodeString(&String, Cases[Index].IgnoreCase,
                                      HASH_STRING_ALGORITHM_X65599, &Hash);
        ok(Status == STATUS_SUCCESS && Hash == Cases[Index].Hash,
           "Case %u: status %#lx and hash %#lx, expected %#lx\n",
           Index, (ULONG)Status, Hash, Cases[Index].Hash);
    }
}
