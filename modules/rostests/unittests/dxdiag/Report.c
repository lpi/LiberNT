/*
 * PROJECT:     LiberNT API tests
 * LICENSE:     GPL-2.0-or-later (https://spdx.org/licenses/GPL-2.0-or-later)
 * PURPOSE:     Test the report that the DirectX Diagnostic Tool saves
 * COPYRIGHT:   Copyright 2027 LiberNT
 */

#include <apitest.h>
#include "precomp.h"

static PWSTR ReadReport(PCWSTR Path)
{
    HANDLE File;
    PWSTR Text = NULL;
    DWORD Size, Read;

    File = CreateFileW(Path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    ok(File != INVALID_HANDLE_VALUE, "the report does not open, error %lu\n", GetLastError());
    if (File == INVALID_HANDLE_VALUE)
        return NULL;
    Size = GetFileSize(File, NULL);
    ok(Size != INVALID_FILE_SIZE && Size % sizeof(WCHAR) == 0, "size %lu\n", Size);
    if (Size != INVALID_FILE_SIZE)
        Text = HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, Size + sizeof(WCHAR));
    if (Text)
        ok(ReadFile(File, Text, Size, &Read, NULL) && Read == Size, "read %lu of %lu\n", Read, Size);
    CloseHandle(File);
    return Text;
}

static UINT CountFiles(PCWSTR Directory)
{
    WCHAR Pattern[MAX_PATH];
    WIN32_FIND_DATAW Data;
    HANDLE Find;
    UINT Count = 0;

    StringCchPrintfW(Pattern, ARRAYSIZE(Pattern), L"%s\\*", Directory);
    Find = FindFirstFileW(Pattern, &Data);
    if (Find == INVALID_HANDLE_VALUE)
        return 0;
    do
    {
        if (wcscmp(Data.cFileName, L".") && wcscmp(Data.cFileName, L".."))
            Count++;
    } while (FindNextFileW(Find, &Data));
    FindClose(Find);
    return Count;
}

static void CheckDriverModel(PCWSTR Text)
{
    DISPLAY_DEVICEW Device;
    WCHAR Model[16], Line[64];
    UINT Version;
    DWORD i;

    for (i = 0; ; i++)
    {
        Device.cb = sizeof(Device);
        if (!EnumDisplayDevicesW(NULL, i, &Device, 0))
        {
            skip("no primary display\n");
            return;
        }
        if (Device.StateFlags & DISPLAY_DEVICE_PRIMARY_DEVICE)
            break;
    }
    ok(QueryDisplayDriverModel(Device.DeviceName, &Version), "%S: no driver model\n", Device.DeviceName);
    ok(FormatDriverModel(Version, Model, ARRAYSIZE(Model)), "%S: version %u\n", Device.DeviceName, Version);
    StringCchPrintfW(Line, ARRAYSIZE(Line), L"\r\nszDriverModelEnglish: %s\r\n", Model);
    ok(wcsstr(Text, Line) != NULL, "the report lacks the driver model %S\n", Model);
}

START_TEST(Report)
{
    static const PCWSTR Sections[] =
    {
        L"DxDiag_SystemInfo", L"DxDiag_DisplayDevices", L"DxDiag_DirectSound", L"DxDiag_DirectMusic",
        L"DxDiag_DirectInput", L"DxDiag_DirectPlay", L"DxDiag_SystemDevices", L"DxDiag_DirectXFiles",
        L"DxDiag_DirectShowFilters", L"DxDiag_LogicalDisks"
    };
    static const WCHAR Title[] = L"\xFEFF" L"LiberX Diagnostic Report\r\n";
    WCHAR Temp[MAX_PATH], Directory[MAX_PATH], Path[MAX_PATH], Taken[MAX_PATH], Section[64];
    HANDLE File;
    PWSTR Text;
    HRESULT hr;
    WORD Offset;
    UINT i;

    if (!GetTempPathW(ARRAYSIZE(Temp), Temp))
    {
        skip("no temporary directory\n");
        return;
    }
    StringCchPrintfW(Directory, ARRAYSIZE(Directory), L"%sdxreport-%lu", Temp, GetCurrentProcessId());
    ok(CreateDirectoryW(Directory, NULL), "error %lu\n", GetLastError());
    Offset = (WORD)(wcslen(Directory) + 1);
    StringCchPrintfW(Path, ARRAYSIZE(Path), L"%s\\DxDiag.txt", Directory);
    StringCchPrintfW(Taken, ARRAYSIZE(Taken), L"%s\\Taken", Directory);

    hr = SaveReportFile(Path, 0);
    ok(hr == HRESULT_FROM_WIN32(ERROR_INVALID_NAME), "no file name: 0x%lx\n", hr);
    ok(CountFiles(Directory) == 0, "%u files\n", CountFiles(Directory));

    hr = SaveReportFile(Path, Offset);
    ok(hr == S_OK, "new file: 0x%lx\n", hr);
    ok(CountFiles(Directory) == 1, "%u files\n", CountFiles(Directory));
    Text = ReadReport(Path);
    if (Text)
    {
        ok(!wcsncmp(Text, Title, ARRAYSIZE(Title) - 1), "the report does not start with its title\n");
        for (i = 0; i < ARRAYSIZE(Sections); i++)
        {
            StringCchPrintfW(Section, ARRAYSIZE(Section), L"\r\n[%s]\r\n", Sections[i]);
            ok(wcsstr(Text, Section) != NULL, "the report lacks %S\n", Sections[i]);
        }
        CheckDriverModel(Text);
        HeapFree(GetProcessHeap(), 0, Text);
    }

    File = CreateFileW(Path, GENERIC_WRITE, 0, NULL, TRUNCATE_EXISTING, 0, NULL);
    ok(File != INVALID_HANDLE_VALUE, "error %lu\n", GetLastError());
    CloseHandle(File);
    hr = SaveReportFile(Path, Offset);
    ok(hr == S_OK, "existing file: 0x%lx\n", hr);
    ok(CountFiles(Directory) == 1, "%u files\n", CountFiles(Directory));
    Text = ReadReport(Path);
    if (Text)
    {
        ok(!wcsncmp(Text, Title, ARRAYSIZE(Title) - 1), "the existing file was not replaced\n");
        HeapFree(GetProcessHeap(), 0, Text);
    }

    ok(CreateDirectoryW(Taken, NULL), "error %lu\n", GetLastError());
    hr = SaveReportFile(Taken, Offset);
    ok(FAILED(hr), "a directory was replaced: 0x%lx\n", hr);
    ok(GetFileAttributesW(Taken) == FILE_ATTRIBUTE_DIRECTORY, "the directory is gone\n");
    ok(CountFiles(Directory) == 2, "%u files\n", CountFiles(Directory));

    ok(DeleteFileW(Path), "error %lu\n", GetLastError());
    ok(RemoveDirectoryW(Taken), "error %lu\n", GetLastError());
    ok(RemoveDirectoryW(Directory), "error %lu\n", GetLastError());
}
