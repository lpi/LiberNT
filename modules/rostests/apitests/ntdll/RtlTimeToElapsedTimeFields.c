#include "precomp.h"

NTSYSAPI VOID NTAPI RtlTimeToElapsedTimeFields(PLARGE_INTEGER Time, PTIME_FIELDS TimeFields);

START_TEST(RtlTimeToElapsedTimeFields)
{
    static const struct
    {
        LONGLONG Ticks;
        SHORT Day;
        SHORT Hour;
        SHORT Minute;
        SHORT Second;
        SHORT Millisecond;
    } Cases[] =
    {
        {0, 0, 0, 0, 0, 0},
        {9999, 0, 0, 0, 0, 0},
        {10000, 0, 0, 0, 0, 1},
        {(2 * 86400 + 3 * 3600 + 4 * 60 + 5) * 10000000LL + 69999, 2, 3, 4, 5, 6},
    };

    for (unsigned int Index = 0; Index < ARRAY_SIZE(Cases); ++Index)
    {
        LARGE_INTEGER Time;
        TIME_FIELDS Fields = {-1, -1, -1, -1, -1, -1, -1, -1};

        Time.QuadPart = Cases[Index].Ticks;
        RtlTimeToElapsedTimeFields(&Time, &Fields);
        ok(Fields.Day == Cases[Index].Day && Fields.Hour == Cases[Index].Hour &&
           Fields.Minute == Cases[Index].Minute && Fields.Second == Cases[Index].Second &&
           Fields.Milliseconds == Cases[Index].Millisecond,
           "Case %u: got %d day(s) %d:%d:%d.%d, expected %d day(s) %d:%d:%d.%d\n",
           Index, Fields.Day, Fields.Hour, Fields.Minute, Fields.Second, Fields.Milliseconds,
           Cases[Index].Day, Cases[Index].Hour, Cases[Index].Minute, Cases[Index].Second,
           Cases[Index].Millisecond);
    }
}
