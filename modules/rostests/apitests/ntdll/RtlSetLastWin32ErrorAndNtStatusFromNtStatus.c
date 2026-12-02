#include "precomp.h"

START_TEST(RtlSetLastWin32ErrorAndNtStatusFromNtStatus)
{
    static const struct
    {
        NTSTATUS Status;
        ULONG Error;
    } Cases[] =
    {
        {STATUS_INVALID_HANDLE, ERROR_INVALID_HANDLE},
        {STATUS_ACCESS_DENIED, ERROR_ACCESS_DENIED},
        {STATUS_OBJECT_NAME_NOT_FOUND, ERROR_FILE_NOT_FOUND},
        {STATUS_SUCCESS, ERROR_SUCCESS},
    };
    DWORD SavedError = GetLastError();
    NTSTATUS SavedStatus = RtlGetLastNtStatus();

    for (UINT Index = 0; Index < ARRAYSIZE(Cases); ++Index)
    {
        DWORD Error;
        NTSTATUS Status;

        RtlSetLastWin32ErrorAndNtStatusFromNtStatus(Cases[Index].Status);
        Error = GetLastError();
        Status = RtlGetLastNtStatus();
        ok(Error == Cases[Index].Error && Status == Cases[Index].Status,
           "Case %u: last error %lu, last status %#lx\n", Index, Error, (ULONG)Status);
    }

    RtlSetLastWin32ErrorAndNtStatusFromNtStatus(SavedStatus);
    SetLastError(SavedError);
}
