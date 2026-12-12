/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Tests for ucrtbase lowio length and EOF queries
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include <apitest.h>

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <wchar.h>
#include "lowio_state_testlib.h"

static unsigned InvalidParameters;

static void __cdecl
CountInvalidParameter(const wchar_t *Expression, const wchar_t *Function,
                      const wchar_t *File, unsigned Line, uintptr_t Reserved)
{
    ++InvalidParameters;
}

static void ResetState(void)
{
    InvalidParameters = 0;
    errno = 0;
    _doserrno = 0;
}

static int CreateLengthFile(char *Path, size_t PathSize)
{
    return CreateLowioStateFile("length", "abcdefghij", 10, Path, PathSize);
}

static void CheckLength32(int Fd, __int64 Position)
{
    long Result;
    __int64 After;

    if (_lseeki64(Fd, Position, SEEK_SET) != Position)
    {
        ok(FALSE, "length32 seek failed errno %d\n", errno);
        return;
    }
    int ErrnoAfter;
    unsigned long DosErrnoAfter;
    unsigned InvalidAfter;

    ResetState();
    Result = _filelength(Fd);
    ErrnoAfter = errno;
    DosErrnoAfter = _doserrno;
    InvalidAfter = InvalidParameters;
    After = _lseeki64(Fd, 0, SEEK_CUR);
    ok(Result == 10, "length32 rc %ld\n", Result);
    ok(After == Position, "length32 position %lld expected %lld\n",
       (long long)After, (long long)Position);
    ok(ErrnoAfter == 0, "length32 errno %d\n", ErrnoAfter);
    ok(DosErrnoAfter == 0, "length32 doserrno %lu\n", DosErrnoAfter);
    ok(InvalidAfter == 0, "length32 invalid %u\n", InvalidAfter);
}

static void CheckLength64(int Fd, __int64 Position)
{
    __int64 Result;
    __int64 After;

    if (_lseeki64(Fd, Position, SEEK_SET) != Position)
    {
        ok(FALSE, "length64 seek failed errno %d\n", errno);
        return;
    }
    int ErrnoAfter;
    unsigned long DosErrnoAfter;
    unsigned InvalidAfter;

    ResetState();
    Result = _filelengthi64(Fd);
    ErrnoAfter = errno;
    DosErrnoAfter = _doserrno;
    InvalidAfter = InvalidParameters;
    After = _lseeki64(Fd, 0, SEEK_CUR);
    ok(Result == 10, "length64 rc %lld\n", (long long)Result);
    ok(After == Position, "length64 position %lld expected %lld\n",
       (long long)After, (long long)Position);
    ok(ErrnoAfter == 0, "length64 errno %d\n", ErrnoAfter);
    ok(DosErrnoAfter == 0, "length64 doserrno %lu\n", DosErrnoAfter);
    ok(InvalidAfter == 0, "length64 invalid %u\n", InvalidAfter);
}

static void CheckEof(int Fd, __int64 Position, int Expected)
{
    int Result;

    if (_lseeki64(Fd, Position, SEEK_SET) != Position)
    {
        ok(FALSE, "eof seek failed errno %d\n", errno);
        return;
    }
    ResetState();
    Result = _eof(Fd);
    ok(Result == Expected, "eof pos %lld rc %d expected %d\n",
       (long long)Position, Result, Expected);
    ok(errno == 0, "eof pos %lld errno %d\n", (long long)Position, errno);
    ok((unsigned long)_doserrno == 0, "eof pos %lld doserrno %lu\n",
       (long long)Position, (unsigned long)_doserrno);
    ok(InvalidParameters == 0, "eof pos %lld invalid %u\n", (long long)Position, InvalidParameters);
}

static void CheckBadDescriptor(const char *Label, int Fd)
{
    long Result32;
    __int64 Result64;
    int ResultEof;

    ResetState();
    Result32 = _filelength(Fd);
    ok(Result32 == -1, "%s length32 rc %ld\n", Label, Result32);
    ok(errno == EBADF, "%s length32 errno %d\n", Label, errno);
    ok((unsigned long)_doserrno == 0, "%s length32 doserrno %lu\n", Label, (unsigned long)_doserrno);
    ok(InvalidParameters == 1, "%s length32 invalid %u\n", Label, InvalidParameters);

    ResetState();
    Result64 = _filelengthi64(Fd);
    ok(Result64 == -1, "%s length64 rc %lld\n", Label, (long long)Result64);
    ok(errno == EBADF, "%s length64 errno %d\n", Label, errno);
    ok((unsigned long)_doserrno == 0, "%s length64 doserrno %lu\n", Label, (unsigned long)_doserrno);
    ok(InvalidParameters == 1, "%s length64 invalid %u\n", Label, InvalidParameters);

    ResetState();
    ResultEof = _eof(Fd);
    ok(ResultEof == -1, "%s eof rc %d\n", Label, ResultEof);
    ok(errno == EBADF, "%s eof errno %d\n", Label, errno);
    ok((unsigned long)_doserrno == 0, "%s eof doserrno %lu\n", Label, (unsigned long)_doserrno);
    ok(InvalidParameters == 1, "%s eof invalid %u\n", Label, InvalidParameters);
}

START_TEST(lowio_length)
{
    _invalid_parameter_handler Previous;
    char Path[64];
    int Fd;

    int Created;

    Previous = _set_thread_local_invalid_parameter_handler(CountInvalidParameter);
    Created = CreateLengthFile(Path, sizeof(Path));
    ok(Created, "failed to create the length fixture\n");
    if (!Created)
    {
        _set_thread_local_invalid_parameter_handler(Previous);
        return;
    }

    Fd = _open(Path, _O_RDWR | _O_BINARY);
    ok(Fd >= 0, "open fd %d errno %d\n", Fd, errno);
    if (Fd >= 0)
    {
        CheckLength32(Fd, 3);
        CheckLength32(Fd, 10);
        CheckLength64(Fd, 4);
        CheckLength64(Fd, 0);
        CheckEof(Fd, 0, 0);
        CheckEof(Fd, 5, 0);
        CheckEof(Fd, 10, 1);
        CheckBadDescriptor("badfd", -1);
        ok(_close(Fd) == 0, "close errno %d\n", errno);
        CheckBadDescriptor("closed", Fd);
    }
    _unlink(Path);
    _set_thread_local_invalid_parameter_handler(Previous);
}
