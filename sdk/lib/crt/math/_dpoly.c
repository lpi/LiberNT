/*
 * PROJECT:     ReactOS CRT
 * LICENSE:     MIT (https://spdx.org/licenses/MIT)
 * PURPOSE:     Implementation of _dpoly and _fdpoly.
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */

#include <math.h>

double __cdecl _dpoly(double X, const double *Tab, int N)
{
    double Result = Tab[0];
    int Index;

    for (Index = 1; Index <= N; Index++)
        Result = Result * X + Tab[Index];
    return Result;
}

float __cdecl _fdpoly(float X, const float *Tab, int N)
{
    float Result = Tab[0];
    int Index;

    for (Index = 1; Index <= N; Index++)
        Result = Result * X + Tab[Index];
    return Result;
}
