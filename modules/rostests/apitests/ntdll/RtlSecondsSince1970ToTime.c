#include "precomp.h"

NTSYSAPI VOID NTAPI RtlSecondsSince1970ToTime(ULONG ElapsedSeconds, PLARGE_INTEGER Time);

START_TEST(RtlSecondsSince1970ToTime)
{
    static const struct
    {
        ULONG Seconds;
        LONGLONG Time;
    } Cases[] =
    {
        {0u, 116444736000000000LL},
        {1u, 116444736010000000LL},
        {59u, 116444736590000000LL},
        {60u, 116444736600000000LL},
        {86400u, 116445600000000000LL},
        {315619200u, 119600928000000000LL},
        {0x7fffffffu, 137919572470000000LL},
        {0x80000000u, 137919572480000000LL},
        {0xfffffffeu, 159394408940000000LL},
        {0xffffffffu, 159394408950000000LL},
    };

    for (unsigned int Index = 0; Index < ARRAY_SIZE(Cases); ++Index)
    {
        LARGE_INTEGER Time;

        Time.QuadPart = -1;
        RtlSecondsSince1970ToTime(Cases[Index].Seconds, &Time);
        ok(Time.QuadPart == Cases[Index].Time,
           "Case %u for %#lx seconds: expected %I64d, got %I64d\n",
           Index, Cases[Index].Seconds, Cases[Index].Time, Time.QuadPart);
    }
}
