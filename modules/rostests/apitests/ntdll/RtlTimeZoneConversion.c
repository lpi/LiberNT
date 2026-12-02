#include "precomp.h"

typedef NTSTATUS (NTAPI *TIME_CONVERSION)(PLARGE_INTEGER, PLARGE_INTEGER);

START_TEST(RtlTimeZoneConversion)
{
    static const LONGLONG Times[] = {116444736001234567LL, 132537600000000001LL};
    HMODULE Ntdll = GetModuleHandleW(L"ntdll.dll");
    TIME_CONVERSION LocalToSystem = (TIME_CONVERSION)GetProcAddress(Ntdll, "RtlLocalTimeToSystemTime");
    TIME_CONVERSION SystemToLocal = (TIME_CONVERSION)GetProcAddress(Ntdll, "RtlSystemTimeToLocalTime");
    TIME_ZONE_INFORMATION Zone;
    DWORD ZoneId;
    LONGLONG Bias;

    if (!LocalToSystem || !SystemToLocal)
    {
        skip("NTDLL time zone conversion functions are unavailable\n");
        return;
    }

    ZoneId = GetTimeZoneInformation(&Zone);
    if (ZoneId == TIME_ZONE_ID_INVALID)
    {
        skip("Current time zone is unavailable\n");
        return;
    }

    Bias = Zone.Bias;
    if (ZoneId == TIME_ZONE_ID_STANDARD)
        Bias += Zone.StandardBias;
    else if (ZoneId == TIME_ZONE_ID_DAYLIGHT)
        Bias += Zone.DaylightBias;
    Bias *= 600000000LL;

    for (unsigned int Index = 0; Index < ARRAY_SIZE(Times); ++Index)
    {
        LARGE_INTEGER SystemTime, LocalTime, Result;
        NTSTATUS Status;

        SystemTime.QuadPart = Times[Index];
        LocalTime.QuadPart = Times[Index] - Bias;
        Result.QuadPart = -1;
        Status = SystemToLocal(&SystemTime, &Result);
        ok(Status == STATUS_SUCCESS && Result.QuadPart == LocalTime.QuadPart,
           "Case %u: SystemToLocal returned %#lx and %lld ticks, expected %lld ticks\n",
           Index, (ULONG)Status, Result.QuadPart, LocalTime.QuadPart);

        Result.QuadPart = -1;
        Status = LocalToSystem(&LocalTime, &Result);
        ok(Status == STATUS_SUCCESS && Result.QuadPart == SystemTime.QuadPart,
           "Case %u: LocalToSystem returned %#lx and %lld ticks, expected %lld ticks\n",
           Index, (ULONG)Status, Result.QuadPart, SystemTime.QuadPart);
    }
}
