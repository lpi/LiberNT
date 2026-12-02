#include "precomp.h"

START_TEST(RtlSetLastWin32Error)
{
    static const ULONG Errors[] =
    {
        ERROR_SUCCESS, ERROR_FILE_NOT_FOUND, ERROR_ALREADY_EXISTS, ERROR_NO_MORE_ITEMS,
    };
    ULONG SavedError = RtlGetLastWin32Error();
    NTSTATUS SavedStatus = RtlGetLastNtStatus();

    RtlSetLastWin32ErrorAndNtStatusFromNtStatus(STATUS_ACCESS_DENIED);
    for (UINT Index = 0; Index < ARRAYSIZE(Errors); ++Index)
    {
        ULONG RtlError;
        DWORD Win32Error;
        NTSTATUS Status;

        RtlSetLastWin32Error(Errors[Index]);
        RtlError = RtlGetLastWin32Error();
        Win32Error = GetLastError();
        Status = RtlGetLastNtStatus();
        ok(RtlError == Errors[Index] && Win32Error == Errors[Index] && Status == STATUS_ACCESS_DENIED,
           "Case %u: Rtl error %lu, Win32 error %lu, NT status %#lx\n",
           Index, RtlError, Win32Error, (ULONG)Status);
    }

    RtlSetLastWin32ErrorAndNtStatusFromNtStatus(SavedStatus);
    RtlSetLastWin32Error(SavedError);
}
