/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Shared lowio state validation helpers
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#ifndef UCRTBASE_LOWIO_STATE_TESTLIB_H
#define UCRTBASE_LOWIO_STATE_TESTLIB_H

#include <apitest.h>
#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>

static inline int CreateLowioStateFile(const char *Tag, const void *Data, size_t Size,
                                       char *Path, size_t PathSize)
{
    int Attempt;

    for (Attempt = 0; Attempt < 100; ++Attempt)
    {
        int Length = snprintf(Path, PathSize, "liostate-%lu-%s-%d.tmp",
                              (unsigned long)GetCurrentProcessId(), Tag, Attempt);
        int Fd;
        int WriteResult;
        int CloseResult;

        if (Length < 0 || (size_t)Length >= PathSize)
            return 0;

        errno = 0;
        Fd = _open(Path, _O_RDWR | _O_CREAT | _O_EXCL | _O_BINARY, 0600);
        if (Fd < 0)
        {
            if (errno == EEXIST)
                continue;
            return 0;
        }

        WriteResult = Size ? _write(Fd, Data, (unsigned int)Size) : 0;
        CloseResult = _close(Fd);
        if (WriteResult != (int)Size || CloseResult != 0)
        {
            _unlink(Path);
            return 0;
        }
        return 1;
    }
    return 0;
}

#endif
