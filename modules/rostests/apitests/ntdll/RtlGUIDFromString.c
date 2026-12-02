#include "precomp.h"

START_TEST(RtlGUIDFromString)
{
    static const struct
    {
        const WCHAR *Text;
        GUID Guid;
    } Cases[] =
    {
        {L"{00000000-0000-0000-0000-000000000000}", {0}},
        {L"{00112233-4455-6677-8899-aAbBcCdDeEfF}",
            {0x00112233, 0x4455, 0x6677, {0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff}}},
        {L"{ffffffff-ffff-ffff-ffff-ffffffffffff}",
            {0xffffffff, 0xffff, 0xffff, {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff}}},
    };

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        UNICODE_STRING String;
        GUID Guid = {0};
        NTSTATUS Status;

        RtlInitUnicodeString(&String, Cases[Index].Text);
        Status = RtlGUIDFromString(&String, &Guid);
        ok(Status == STATUS_SUCCESS && IsEqualGUID(&Guid, &Cases[Index].Guid),
           "Case %u: status %#lx, first GUID field %#lx\n", Index, (ULONG)Status, Guid.Data1);
    }
}
