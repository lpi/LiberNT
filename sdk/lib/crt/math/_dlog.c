/*
 * PROJECT:     ReactOS CRT
 * LICENSE:     MIT (https://spdx.org/licenses/MIT)
 * PURPOSE:     Implementation of _dlog and _fdlog.
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */

#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

static double PositiveQNaN(void)
{
    const uint64_t Bits = 0x7ff8000000000000ULL;
    double Value;
    memcpy(&Value, &Bits, sizeof(Value));
    return Value;
}

static float PositiveQNaNF(void)
{
    const uint32_t Bits = 0x7fc00000U;
    float Value;
    memcpy(&Value, &Bits, sizeof(Value));
    return Value;
}

double __cdecl _dlog(double X, int Baseflag)
{
    if (isnan(X))
        return X;
    if (isinf(X))
    {
        if (X > 0.0)
            return X;
        errno = EDOM;
        return PositiveQNaN();
    }
    if (X == 0.0)
    {
        errno = ERANGE;
        return -INFINITY;
    }
    if (X < 0.0)
    {
        errno = EDOM;
        return PositiveQNaN();
    }

    if (Baseflag == 0)
        return log(X);
    if (Baseflag < 0)
        return log(X) / log(2.0);
    return log10(X);
}

float __cdecl _fdlog(float X, int Baseflag)
{
    if (isnan(X))
        return X;
    if (isinf(X))
    {
        if (X > 0.0f)
            return X;
        errno = EDOM;
        return PositiveQNaNF();
    }
    if (X == 0.0f)
    {
        errno = ERANGE;
        return -INFINITY;
    }
    if (X < 0.0f)
    {
        errno = EDOM;
        return PositiveQNaNF();
    }

    if (Baseflag == 0)
        return (float)log((double)X);
    if (Baseflag < 0)
        return (float)(log((double)X) / log(2.0));
    return (float)log10((double)X);
}
