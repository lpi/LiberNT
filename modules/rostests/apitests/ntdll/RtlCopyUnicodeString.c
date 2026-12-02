#include "precomp.h"

START_TEST(RtlCopyUnicodeString)
{
    static const struct
    {
        USHORT Capacity;
        USHORT CopiedChars;
        BOOLEAN HasSource;
    } Cases[] =
    {
        {4, 0, FALSE},
        {2, 2, TRUE},
        {3, 3, TRUE},
        {4, 3, TRUE},
    };
    WCHAR Text[] = {L'a', 0, L'b', 0};
    UNICODE_STRING Source = {3 * sizeof(WCHAR), sizeof(Text), Text};

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        WCHAR Buffer[] = {0x55aa, 0x55aa, 0x55aa, 0x55aa, 0x55aa, 0x55aa};
        USHORT Capacity = (USHORT)(Cases[Index].Capacity * sizeof(WCHAR));
        USHORT CopiedBytes = (USHORT)(Cases[Index].CopiedChars * sizeof(WCHAR));
        UNICODE_STRING Destination = {sizeof(WCHAR), Capacity, Buffer};

        RtlCopyUnicodeString(&Destination, Cases[Index].HasSource ? &Source : NULL);
        ok(Destination.Buffer == Buffer && Destination.MaximumLength == Capacity &&
           Destination.Length == CopiedBytes && !memcmp(Buffer, Text, CopiedBytes) &&
           Buffer[Cases[Index].Capacity] == 0x55aa,
           "Case %u: length %u, capacity %u, expected %u and %u\n",
           Index, (UINT)Destination.Length, (UINT)Destination.MaximumLength,
           (UINT)CopiedBytes, (UINT)Capacity);
    }
}
