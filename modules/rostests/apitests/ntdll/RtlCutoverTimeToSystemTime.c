#include "precomp.h"

START_TEST(RtlCutoverTimeToSystemTime)
{
    static const struct
    {
        TIME_FIELDS Fields;
        LONGLONG CurrentTicks;
        LONGLONG CutoverTicks;
    } Cases[] =
    {
        {{2024, 2, 29, 1, 2, 3, 4, 4}, 133485408000000000LL, 133536421230040000LL},
        {{0, 3, 2, 2, 3, 4, 5, 0}, 133485408000000000LL, 133545097840050000LL},
        {{0, 10, 5, 0, 30, 0, 1, 4}, 133801632000000000LL, 134062578000010000LL},
    };

    for (unsigned int Index = 0; Index < ARRAY_SIZE(Cases); ++Index)
    {
        TIME_FIELDS Fields = Cases[Index].Fields;
        LARGE_INTEGER Current, Result;
        BOOLEAN Success;

        Current.QuadPart = Cases[Index].CurrentTicks;
        Result.QuadPart = -1;
        Success = RtlCutoverTimeToSystemTime(&Fields, &Result, &Current, TRUE);
        ok(Success && Result.QuadPart == Cases[Index].CutoverTicks,
           "Case %u: returned %u and %lld ticks, expected %lld ticks\n",
           Index, (unsigned int)Success, Result.QuadPart, Cases[Index].CutoverTicks);
    }
}
