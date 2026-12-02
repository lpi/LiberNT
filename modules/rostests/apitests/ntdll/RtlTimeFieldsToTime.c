#include "precomp.h"

START_TEST(RtlTimeFieldsToTime)
{
    static const struct
    {
        TIME_FIELDS Fields;
        BOOLEAN Success;
        LONGLONG Ticks;
    } Cases[] =
    {
        {{1601, 1, 1, 0, 0, 0, 0, 6}, TRUE, 0},
        {{1601, 1, 2, 1, 2, 3, 4, 5}, TRUE, 901230040000LL},
        {{2000, 2, 29, 0, 0, 0, 0, 0}, TRUE, 125962560000000000LL},
        {{1900, 2, 29, 0, 0, 0, 0, 0}, FALSE, 0},
        {{1601, 13, 1, 0, 0, 0, 0, 0}, FALSE, 0},
    };

    for (unsigned int Index = 0; Index < ARRAY_SIZE(Cases); ++Index)
    {
        TIME_FIELDS Fields = Cases[Index].Fields;
        LARGE_INTEGER Time;
        BOOLEAN Success;

        Time.QuadPart = -1;
        Success = RtlTimeFieldsToTime(&Fields, &Time);
        ok(Success == Cases[Index].Success && (!Success || Time.QuadPart == Cases[Index].Ticks),
           "Case %u: returned %u and %lld ticks, expected %u and %lld ticks\n",
           Index, (unsigned int)Success, Time.QuadPart, (unsigned int)Cases[Index].Success,
           Cases[Index].Ticks);
    }
}
