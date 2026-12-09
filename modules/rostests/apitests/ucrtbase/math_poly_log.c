/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Tests for internal polynomial and logarithm helpers
 * COPYRIGHT:   Copyright 2026 LiberNT Contributors
 */

#include <apitest.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

static double D(uint64_t Bits)
{
    double Value;
    memcpy(&Value, &Bits, sizeof(Value));
    return Value;
}

static float F(uint32_t Bits)
{
    float Value;
    memcpy(&Value, &Bits, sizeof(Value));
    return Value;
}

static uint64_t DB(double Value)
{
    uint64_t Bits;
    memcpy(&Bits, &Value, sizeof(Bits));
    return Bits;
}

static uint32_t FB(float Value)
{
    uint32_t Bits;
    memcpy(&Bits, &Value, sizeof(Bits));
    return Bits;
}

static void CheckDpoly(uint64_t Input, int Count, uint64_t Expected, int ExpectedErrno)
{
    static const double Table[] = {1.0, 2.0, 3.0, 4.0};
    double Result;

    errno = 7;
    Result = _dpoly(D(Input), Table, Count);
    ok_eq_hex64(DB(Result), Expected);
    ok_eq_int(errno, ExpectedErrno);
}

static void CheckFdpoly(uint32_t Input, int Count, uint32_t Expected, int ExpectedErrno)
{
    static const float Table[] = {1.0f, 2.0f, 3.0f, 4.0f};
    float Result;

    errno = 7;
    Result = _fdpoly(F(Input), Table, Count);
    ok_eq_hex(FB(Result), Expected);
    ok_eq_int(errno, ExpectedErrno);
}

static void CheckDlog(uint64_t Input, int Baseflag, uint64_t Expected, int ExpectedErrno)
{
    double Result;

    errno = 7;
    Result = _dlog(D(Input), Baseflag);
    ok_eq_hex64(DB(Result), Expected);
    ok_eq_int(errno, ExpectedErrno);
}

static void CheckFdlog(uint32_t Input, int Baseflag, uint32_t Expected, int ExpectedErrno)
{
    float Result;

    errno = 7;
    Result = _fdlog(F(Input), Baseflag);
    ok_eq_hex(FB(Result), Expected);
    ok_eq_int(errno, ExpectedErrno);
}

START_TEST(math_poly_log)
{
    CheckDpoly(0x4000000000000000ULL, -1, 0x3ff0000000000000ULL, 7);
    CheckDpoly(0x4000000000000000ULL, 0, 0x3ff0000000000000ULL, 7);
    CheckDpoly(0x4000000000000000ULL, 1, 0x4010000000000000ULL, 7);
    CheckDpoly(0x4000000000000000ULL, 2, 0x4026000000000000ULL, 7);
    CheckDpoly(0x7ff0000000000000ULL, 2, 0x7ff0000000000000ULL, 7);
    CheckDpoly(0xfff0000000000000ULL, 1, 0xfff0000000000000ULL, 7);
    CheckDpoly(0x7ff8000000000001ULL, 2, 0x7ff8000000000001ULL, 7);
    CheckDpoly(0x7ff0000000000001ULL, 0, 0x3ff0000000000000ULL, 7);
    CheckDpoly(0x7ff0000000000001ULL, 1, 0x7ff8000000000001ULL, 7);

    CheckFdpoly(0x40000000U, -1, 0x3f800000U, 7);
    CheckFdpoly(0x40000000U, 1, 0x40800000U, 7);
    CheckFdpoly(0x40000000U, 2, 0x41300000U, 7);
    CheckFdpoly(0xff800000U, 1, 0xff800000U, 7);
    CheckFdpoly(0x7fc00001U, 2, 0x7fc00001U, 7);
    CheckFdpoly(0x7f800001U, 0, 0x3f800000U, 7);
    CheckFdpoly(0x7f800001U, 1, 0x7fc00001U, 7);

    CheckDlog(0x0000000000000000ULL, 0, 0xfff0000000000000ULL, ERANGE);
    CheckDlog(0x8000000000000000ULL, 1, 0xfff0000000000000ULL, ERANGE);
    CheckDlog(0xbff0000000000000ULL, 0, 0x7ff8000000000000ULL, EDOM);
    CheckDlog(0xfff0000000000000ULL, -1, 0x7ff8000000000000ULL, EDOM);
    CheckDlog(0x7ff0000000000000ULL, 1, 0x7ff0000000000000ULL, 7);
    CheckDlog(0x7ff8000000000001ULL, 0, 0x7ff8000000000001ULL, 7);
    CheckDlog(0x7ff0000000000001ULL, 1, 0x7ff0000000000001ULL, 7);
    CheckDlog(0x3ff0000000000000ULL, 0, 0x0000000000000000ULL, 7);
    CheckDlog(0x4000000000000000ULL, -1, 0x3ff0000000000000ULL, 7);
    CheckDlog(0x4024000000000000ULL, 1, 0x3ff0000000000000ULL, 7);

    CheckFdlog(0x00000000U, 0, 0xff800000U, ERANGE);
    CheckFdlog(0x80000000U, 1, 0xff800000U, ERANGE);
    CheckFdlog(0xbf800000U, 0, 0x7fc00000U, EDOM);
    CheckFdlog(0xff800000U, -1, 0x7fc00000U, EDOM);
    CheckFdlog(0x7f800000U, 1, 0x7f800000U, 7);
    CheckFdlog(0x7fc00001U, 0, 0x7fc00001U, 7);
    CheckFdlog(0x7f800001U, 1, 0x7f800001U, 7);
    CheckFdlog(0x3f800000U, 0, 0x00000000U, 7);
    CheckFdlog(0x40000000U, -1, 0x3f800000U, 7);
    CheckFdlog(0x41200000U, 1, 0x3f800000U, 7);
}
