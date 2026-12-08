/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Test low-level file output
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#include <apitest.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>

static unsigned InvalidCalls;

static void __cdecl InvalidHandler(const wchar_t *Expression, const wchar_t *Function,
                                   const wchar_t *File, unsigned Line, uintptr_t Reserved)
{
    ++InvalidCalls;
}

static unsigned long DosError(void)
{
    unsigned long Value = 0;
    _get_doserrno(&Value);
    return Value;
}

static void ResetState(void)
{
    errno = 7;
    _set_doserrno(8);
    InvalidCalls = 0;
}

static int FileBytesEqual(const char *Path, const unsigned char *Expected, size_t Count)
{
    unsigned char Actual[32];
    HANDLE File;
    DWORD Length = 0;
    int Result = 0;

    memset(Actual, 0xa5, sizeof(Actual));
    File = CreateFileA(Path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (File == INVALID_HANDLE_VALUE)
        return 0;
    if (ReadFile(File, Actual, sizeof(Actual), &Length, NULL) && Length == Count)
        Result = memcmp(Actual, Expected, Count) == 0;
    CloseHandle(File);
    return Result;
}

static void RunWriteMode(int Flags, const unsigned char *Expected, size_t ExpectedCount, const char *Name)
{
    const char *Path = Flags & _O_TEXT ? "lw_write_text.tmp" : "lw_write_binary.tmp";
    int Fd;
    int Result;

    DeleteFileA(Path);
    Fd = _open(Path, Flags | _O_CREAT | _O_TRUNC | _O_WRONLY, _S_IREAD | _S_IWRITE);
    ok(Fd >= 0, "%s open failed\n", Name);
    if (Fd < 0)
        return;

    ResetState();
    Result = _write(Fd, "a\n", 2);
    ok(Result == 2 && errno == 7 && DosError() == 8 && InvalidCalls == 0,
       "%s write failed\n", Name);
    ok(_close(Fd) == 0, "%s close failed\n", Name);
    ok(FileBytesEqual(Path, Expected, ExpectedCount), "%s file bytes failed\n", Name);
    DeleteFileA(Path);
}

static void RunWriteZero(const void *Buffer, const char *Name)
{
    const char *Path = "lw_write_zero.tmp";
    int Fd;
    int Result;

    DeleteFileA(Path);
    Fd = _open(Path, _O_BINARY | _O_CREAT | _O_TRUNC | _O_WRONLY, _S_IREAD | _S_IWRITE);
    ok(Fd >= 0, "%s open failed\n", Name);
    if (Fd < 0)
        return;

    ResetState();
    Result = _write(Fd, Buffer, 0);
    ok(Result == 0 && errno == 7 && DosError() == 8 && InvalidCalls == 0,
       "%s zero write failed\n", Name);
    ok(_close(Fd) == 0, "%s close failed\n", Name);
    DeleteFileA(Path);
}

static void RunInvalidFdWrite(int Fd, const char *Name)
{
    int Result;

    ResetState();
    Result = _write(Fd, "x", 1);
    ok(Result == -1 && errno == EBADF && DosError() == 0 && InvalidCalls == 1,
       "%s invalid write failed\n", Name);
}

START_TEST(lowio_write)
{
    static const unsigned char BinaryBytes[] = { 'a', '\n' };
    static const unsigned char TextBytes[] = { 'a', '\r', '\n' };
    const char *Path = "lw_write_valid.tmp";
    _invalid_parameter_handler OldHandler = _set_invalid_parameter_handler(InvalidHandler);
    int Fd;
    int Result;

    RunWriteMode(_O_BINARY, BinaryBytes, sizeof(BinaryBytes), "binary");
    RunWriteMode(_O_TEXT, TextBytes, sizeof(TextBytes), "text");
    RunWriteZero("x", "zero-nonnull");
    RunWriteZero(NULL, "zero-null");

    RunInvalidFdWrite(-1, "negative");
    RunInvalidFdWrite(8192, "high");

    DeleteFileA(Path);
    Fd = _open(Path, _O_BINARY | _O_CREAT | _O_TRUNC | _O_RDWR, _S_IREAD | _S_IWRITE);
    ok(Fd >= 0, "validation open failed\n");
    if (Fd >= 0)
    {
        ResetState();
        Result = _write(Fd, NULL, 1);
        ok(Result == -1 && errno == EINVAL && DosError() == 0 && InvalidCalls == 1,
           "null buffer write failed\n");
        ok(_close(Fd) == 0, "validation close failed\n");
        RunInvalidFdWrite(Fd, "closed");
    }

    Fd = _open(Path, _O_RDONLY | _O_BINARY, _S_IREAD | _S_IWRITE);
    ok(Fd >= 0, "read-only open failed\n");
    if (Fd >= 0)
    {
        ResetState();
        Result = _write(Fd, "x", 1);
        ok(Result == -1 && errno == EBADF && DosError() == ERROR_ACCESS_DENIED && InvalidCalls == 0,
           "read-only write failed\n");
        ok(_close(Fd) == 0, "read-only close failed\n");
    }
    DeleteFileA(Path);

    _set_invalid_parameter_handler(OldHandler);
}
