#include "precomp.h"

START_TEST(RtlTimeToTimeFields)
{
    static const struct
    {
        LONGLONG Ticks;
        TIME_FIELDS Fields;
    } Cases[] =
    {
        {0, {1601, 1, 1, 0, 0, 0, 0, 1}},
        {125963423999999999LL, {2000, 2, 29, 23, 59, 59, 999, 2}},
        {125963424000000000LL, {2000, 3, 1, 0, 0, 0, 0, 3}},
        {133536877451279876LL, {2024, 2, 29, 13, 42, 25, 127, 4}},
    };

    for (unsigned int Index = 0; Index < ARRAY_SIZE(Cases); ++Index)
    {
        const TIME_FIELDS *Expected = &Cases[Index].Fields;
        TIME_FIELDS Actual = {0};
        LARGE_INTEGER Time;

        Time.QuadPart = Cases[Index].Ticks;
        RtlTimeToTimeFields(&Time, &Actual);
        ok(Actual.Year == Expected->Year && Actual.Month == Expected->Month &&
           Actual.Day == Expected->Day && Actual.Hour == Expected->Hour &&
           Actual.Minute == Expected->Minute && Actual.Second == Expected->Second &&
           Actual.Milliseconds == Expected->Milliseconds && Actual.Weekday == Expected->Weekday,
           "Case %u: got %04d-%02d-%02d %02d:%02d:%02d.%03d, weekday %d, "
           "expected %04d-%02d-%02d %02d:%02d:%02d.%03d, weekday %d\n",
           Index, Actual.Year, Actual.Month, Actual.Day, Actual.Hour,
           Actual.Minute, Actual.Second, Actual.Milliseconds, Actual.Weekday,
           Expected->Year, Expected->Month, Expected->Day, Expected->Hour,
           Expected->Minute, Expected->Second, Expected->Milliseconds, Expected->Weekday);
    }
}
