#include "precomp.h"

START_TEST(RtlUTF8StringToUnicodeString)
{
    static CHAR Plain[] = "Az";
    static CHAR NonAscii[] = "A\xc3\xa9\xf0\x9f\x99\x82Z";
    static CHAR Counted[] = "q\0\xc3\xa9";
    static const struct
    {
        CHAR *Bytes;
        USHORT ByteCount;
        USHORT CharCount;
        WCHAR Chars[5];
    } Cases[] =
    {
        {Plain, 2, 2, {L'A', L'z'}},
        {NonAscii, 8, 5, {L'A', 0x00e9, 0xd83d, 0xde42, L'Z'}},
        {Counted, 4, 3, {L'q', 0, 0x00e9}},
        {Counted, 5, 4, {L'q', 0, 0x00e9, 0}},
    };
    NTSTATUS (NTAPI *Convert)(PUNICODE_STRING, PUTF8_STRING, BOOLEAN);

    Convert = (void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlUTF8StringToUnicodeString");
    if (!Convert)
    {
        skip("RtlUTF8StringToUnicodeString is unavailable\n");
        return;
    }

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        UTF8_STRING Source = {Cases[Index].ByteCount, Cases[Index].ByteCount, Cases[Index].Bytes};
        USHORT Expected = (USHORT)(Cases[Index].CharCount * sizeof(WCHAR));

        for (UINT Allocate = 0; Allocate < 2; ++Allocate)
        {
            WCHAR Buffer[8] = {0};
            UNICODE_STRING Destination = {0};
            NTSTATUS Status;

            if (!Allocate)
            {
                Destination.Buffer = Buffer;
                Destination.MaximumLength = sizeof(Buffer);
            }

            Status = Convert(&Destination, &Source, (BOOLEAN)Allocate);
            ok(Status == STATUS_SUCCESS && Destination.Buffer && Destination.Length == Expected &&
               Destination.MaximumLength >= Expected &&
               (Allocate || (Destination.Buffer == Buffer && Destination.MaximumLength == sizeof(Buffer))) &&
               !memcmp(Destination.Buffer, Cases[Index].Chars, Expected),
               "Case %u, allocate %u: status %#lx, length %u, expected %u\n",
               Index, Allocate, (ULONG)Status, (UINT)Destination.Length, (UINT)Expected);

            if (Allocate && NT_SUCCESS(Status))
                RtlFreeUnicodeString(&Destination);
        }
    }
}
