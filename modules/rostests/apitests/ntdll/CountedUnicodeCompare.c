#include "precomp.h"

START_TEST(CountedUnicodeCompare)
{
    static WCHAR Lower[] = {L'a', 0, L'b', 0};
    static WCHAR Upper[] = {L'A', 0, L'B', 0};
    static WCHAR Different[] = {L'a', 0, L'c', 0};
    static const struct
    {
        WCHAR *First;
        WCHAR *Second;
        USHORT FirstChars;
        USHORT SecondChars;
        BOOLEAN IgnoreCase;
        LONG Sign;
    } Cases[] =
    {
        {Lower, Upper, 0, 0, FALSE, 0},
        {Lower, Upper, 3, 3, TRUE, 0},
        {Lower, Upper, 3, 3, FALSE, 1},
        {Lower, Different, 3, 3, TRUE, -1},
        {Lower, Different, 2, 3, TRUE, -1},
    };

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        UNICODE_STRING First, Second;
        LONG Result;
        BOOLEAN Equal;

        First.Buffer = Cases[Index].First;
        First.Length = Cases[Index].FirstChars * sizeof(WCHAR);
        First.MaximumLength = sizeof(Lower);
        Second.Buffer = Cases[Index].Second;
        Second.Length = Cases[Index].SecondChars * sizeof(WCHAR);
        Second.MaximumLength = sizeof(Lower);

        Result = RtlCompareUnicodeStrings(First.Buffer, Cases[Index].FirstChars,
                                          Second.Buffer, Cases[Index].SecondChars, Cases[Index].IgnoreCase);
        ok((Result > 0) - (Result < 0) == Cases[Index].Sign,
           "Case %u: array comparison returned %ld, expected sign %ld\n", Index, Result, Cases[Index].Sign);

        Result = RtlCompareUnicodeString(&First, &Second, Cases[Index].IgnoreCase);
        ok((Result > 0) - (Result < 0) == Cases[Index].Sign,
           "Case %u: string comparison returned %ld, expected sign %ld\n", Index, Result, Cases[Index].Sign);

        Equal = RtlEqualUnicodeString(&First, &Second, Cases[Index].IgnoreCase);
        ok(Equal == (Cases[Index].Sign == 0), "Case %u: equality returned %u\n", Index, (UINT)Equal);
    }
}
