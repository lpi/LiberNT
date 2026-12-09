/*
 * PROJECT:     ReactOS CRT
 * LICENSE:     MIT (https://spdx.org/licenses/MIT)
 * PURPOSE:     Implementation of _dscale and _fdscale.
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */

#include <math.h>

double __cdecl scalbn(double X, int N);
float __cdecl scalbnf(float X, int N);

static short ScaleClassify(double X)
{
    if (isnan(X))
        return _NANCODE;
    if (isinf(X))
        return _INFCODE;
    if (X == 0.0)
        return 0;
    return _FINITE;
}

static short ScaleClassifyF(float X)
{
    if (isnan(X))
        return _NANCODE;
    if (isinf(X))
        return _INFCODE;
    if (X == 0.0f)
        return 0;
    return _FINITE;
}

short __cdecl _dscale(double *Px, long Lexp)
{
    if (isnan(*Px))
        return _NANCODE;
    if (isinf(*Px))
        return _INFCODE;

    *Px = scalbn(*Px, (int)Lexp);
    return ScaleClassify(*Px);
}

short __cdecl _fdscale(float *Px, long Lexp)
{
    if (isnan(*Px))
        return _NANCODE;
    if (isinf(*Px))
        return _INFCODE;

    *Px = scalbnf(*Px, (int)Lexp);
    return ScaleClassifyF(*Px);
}
