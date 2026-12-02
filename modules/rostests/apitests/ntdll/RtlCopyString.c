#include "precomp.h"

START_TEST(RtlCopyString)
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
    CHAR Text[] = {'a', 0, 'b', 0};
    STRING Source = {3 * sizeof(CHAR), sizeof(Text), Text};

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        CHAR Buffer[] = {'Z', 'Z', 'Z', 'Z', 'Z', 'Z'};
        USHORT Capacity = (USHORT)(Cases[Index].Capacity * sizeof(CHAR));
        USHORT CopiedBytes = (USHORT)(Cases[Index].CopiedChars * sizeof(CHAR));
        STRING Destination = {sizeof(CHAR), Capacity, Buffer};

        RtlCopyString(&Destination, Cases[Index].HasSource ? &Source : NULL);
        ok(Destination.Buffer == Buffer && Destination.MaximumLength == Capacity &&
           Destination.Length == CopiedBytes && !memcmp(Buffer, Text, CopiedBytes) &&
           Buffer[Cases[Index].Capacity] == 'Z',
           "Case %u: length %u, capacity %u, expected %u and %u\n",
           Index, (UINT)Destination.Length, (UINT)Destination.MaximumLength,
           (UINT)CopiedBytes, (UINT)Capacity);
    }
}
