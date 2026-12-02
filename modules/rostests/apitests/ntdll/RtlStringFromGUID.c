#include "precomp.h"

START_TEST(RtlStringFromGUID)
{
    static const struct
    {
        GUID Guid;
        const WCHAR *Text;
    } Cases[] =
    {
        {{0}, L"{00000000-0000-0000-0000-000000000000}"},
        {{0x00112233, 0x4455, 0x6677, {0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff}},
            L"{00112233-4455-6677-8899-AABBCCDDEEFF}"},
        {{0xffffffff, 0xffff, 0xffff, {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}},
            L"{FFFFFFFF-FFFF-FFFF-FFFF-FFFFFFFFFFFF}"},
    };

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        UNICODE_STRING Actual = {0};
        UNICODE_STRING Expected;
        NTSTATUS Status;

        RtlInitUnicodeString(&Expected, Cases[Index].Text);
        Status = RtlStringFromGUID(&Cases[Index].Guid, &Actual);
        ok(Status == STATUS_SUCCESS, "Case %u: status %#lx\n", Index, (ULONG)Status);
        if (Status != STATUS_SUCCESS)
            continue;

        ok(Actual.Buffer && Actual.Length == Expected.Length &&
           Actual.MaximumLength >= Actual.Length + sizeof(WCHAR) &&
           Actual.Buffer[Actual.Length / sizeof(WCHAR)] == 0,
           "Case %u: length %u, maximum length %u\n",
           Index, (UINT)Actual.Length, (UINT)Actual.MaximumLength);
        ok(Actual.Buffer && Actual.Length == Expected.Length &&
           Actual.MaximumLength >= Actual.Length && RtlEqualUnicodeString(&Actual, &Expected, TRUE),
           "Case %u: unexpected string contents\n", Index);
        RtlFreeUnicodeString(&Actual);
    }
}
