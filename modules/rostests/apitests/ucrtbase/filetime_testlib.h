/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Shared file timestamp fixture helpers
 * COPYRIGHT:   Copyright 2026 Li Pi <lpi@outlook.com>
 */

#ifndef UCRTBASE_FILETIME_TESTLIB_H
#define UCRTBASE_FILETIME_TESTLIB_H

#include <apitest.h>
#include <direct.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#ifdef CreateMetaFile
#undef CreateMetaFile
#endif

static char FileTimeRunDirectory[MAX_PATH];
static char FileTimeOriginalDirectory[MAX_PATH];
static int FileTimeInside;

static void FileTimeRemoveTree(const char *Path, int Depth)
{
    char Pattern[MAX_PATH];
    char Child[MAX_PATH];
    WIN32_FIND_DATAA Data;
    HANDLE Handle;
    int Count = 0;

    if (Depth > 4)
        return;
    snprintf(Pattern, sizeof(Pattern), "%s\\*", Path);
    Handle = FindFirstFileA(Pattern, &Data);
    if (Handle != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!strcmp(Data.cFileName, ".") || !strcmp(Data.cFileName, ".."))
                continue;
            snprintf(Child, sizeof(Child), "%s\\%s", Path, Data.cFileName);
            SetFileAttributesA(Child, FILE_ATTRIBUTE_NORMAL);
            if (Data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                FileTimeRemoveTree(Child, Depth + 1);
            else
                DeleteFileA(Child);
        } while (++Count < 100 && FindNextFileA(Handle, &Data));
        FindClose(Handle);
    }
    RemoveDirectoryA(Path);
}

static int FileTimeEnter(void)
{
    int Attempt;

    if (!_getcwd(FileTimeOriginalDirectory, sizeof(FileTimeOriginalDirectory)))
        return 0;

    for (Attempt = 0; Attempt < 100; ++Attempt)
    {
        int Length = snprintf(FileTimeRunDirectory, sizeof(FileTimeRunDirectory),
                              "filetime-run-%lu-%d", (unsigned long)GetCurrentProcessId(), Attempt);

        if (Length < 0 || (size_t)Length >= sizeof(FileTimeRunDirectory))
            return 0;
        if (_mkdir(FileTimeRunDirectory) != 0)
        {
            if (errno == EEXIST)
                continue;
            return 0;
        }
        if (_chdir(FileTimeRunDirectory) == 0)
        {
            FileTimeInside = 1;
            return 1;
        }
        _rmdir(FileTimeRunDirectory);
        return 0;
    }
    return 0;
}

static void FileTimeLeave(void)
{
    if (!FileTimeInside)
        return;
    _chdir(FileTimeOriginalDirectory);
    FileTimeRemoveTree(FileTimeRunDirectory, 0);
    FileTimeInside = 0;
}

#endif
