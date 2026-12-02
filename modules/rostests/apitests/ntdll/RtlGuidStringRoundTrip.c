#include "precomp.h"

START_TEST(RtlGuidStringRoundTrip)
{
    static const GUID Guids[] =
    {
        {1, 2, 3, {0, 4, 0, 5, 0, 6, 0, 7}},
        {0xa000000b, 0xc00d, 0xe00f, {0x80, 0, 0xad, 0, 0xbe, 0, 0xef, 0}},
        {0x10203040, 0x5060, 0x7080, {0x90, 0xa0, 0xb0, 0xc0, 0xd0, 0xe0, 0xf0, 0}},
        {0x01000000, 0x0001, 0x0100, {1, 0, 0, 0, 0, 0, 0, 1}},
    };

    for (UINT Index = 0; Index < ARRAYSIZE(Guids); ++Index)
    {
        UNICODE_STRING Text = {0};
        GUID Parsed = {0};
        NTSTATUS Status;

        Status = RtlStringFromGUID(&Guids[Index], &Text);
        ok(Status == STATUS_SUCCESS && Text.Buffer != NULL,
           "Case %u: formatting returned %#lx\n", Index, (ULONG)Status);
        if (Status != STATUS_SUCCESS || !Text.Buffer)
            continue;

        Status = RtlGUIDFromString(&Text, &Parsed);
        ok(Status == STATUS_SUCCESS && IsEqualGUID(&Parsed, &Guids[Index]),
           "Case %u: parsing returned %#lx, first GUID field %#lx\n", Index, (ULONG)Status, Parsed.Data1);
        RtlFreeUnicodeString(&Text);
    }
}
