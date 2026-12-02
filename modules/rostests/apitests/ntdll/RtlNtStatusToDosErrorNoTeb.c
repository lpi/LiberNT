#include "precomp.h"

START_TEST(RtlNtStatusToDosErrorNoTeb)
{
    static const struct
    {
        NTSTATUS Status;
        ULONG Error;
    } Cases[] =
    {
        {STATUS_SUCCESS, ERROR_SUCCESS},
        {STATUS_ACCESS_DENIED, ERROR_ACCESS_DENIED},
        {STATUS_OBJECT_NAME_NOT_FOUND, ERROR_FILE_NOT_FOUND},
        {STATUS_INVALID_PARAMETER, ERROR_INVALID_PARAMETER},
    };
    ULONG (NTAPI *Convert)(NTSTATUS);
    DWORD SavedError;
    NTSTATUS SavedStatus;

    Convert = (void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlNtStatusToDosErrorNoTeb");
    if (!Convert)
    {
        skip("RtlNtStatusToDosErrorNoTeb is unavailable\n");
        return;
    }

    SavedError = GetLastError();
    SavedStatus = RtlGetLastNtStatus();
    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        ULONG Converted;
        DWORD Error;
        NTSTATUS Status;

        RtlSetLastWin32ErrorAndNtStatusFromNtStatus(STATUS_INVALID_HANDLE);
        SetLastError(ERROR_BUSY);
        Converted = Convert(Cases[Index].Status);
        Error = GetLastError();
        Status = RtlGetLastNtStatus();
        ok(Converted == Cases[Index].Error && Error == ERROR_BUSY && Status == STATUS_INVALID_HANDLE,
           "Case %u: returned %lu, last error %lu, last status %#lx\n",
           Index, Converted, Error, (ULONG)Status);
    }

    RtlSetLastWin32ErrorAndNtStatusFromNtStatus(SavedStatus);
    SetLastError(SavedError);
}
