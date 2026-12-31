/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_window_handle.h"
#include "win32_assert.h"
#include "win32_last_error.h"

void
Win32WindowHandleSetWindowPtr(_In_ const HWND     hWnd,
                              _In_ const int      index,
                              // @Nullable
                              _In_ const void    *nullablePtr,
                              _In_ const wchar_t *description)
{
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != description);  // _In_ const bool assertResult
    WIN32_ASSERT(L'\0' != description[0]);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
    SetLastError(0);  // [in] DWORD dwErrCode
    
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowlongptrw
    // "To determine success or failure, clear the last error information by calling SetLastError with 0, then call SetWindowLongPtr.
    //  Function failure will be indicated by a return value of zero and a GetLastError result that is nonzero."
    if (0 == SetWindowLongPtrW(hWnd,                     // [in] HWND     hWnd
                               index,                    // [in] int      nIndex
                               (LONG_PTR) nullablePtr))  // [in] LONG_PTR dwNewLong
    {   
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror
        const DWORD lastError = GetLastError();
        if (0 != lastError)
        {   
            Win32LastErrorFPutWSThenAbort(stderr,          // _In_ FILE          *lpStream
                                          description);  // _In_ const wchar_t *lpMessage
        }
    }
}

// @Nullable
void *
Win32WindowHandleTryGetWindowPtr(_In_ const HWND     hWnd,
                                 _In_ const int      index,
                                 _In_ const wchar_t *description)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
    SetLastError(0);  // [in] DWORD dwErrCode

    const LONG_PTR x = GetWindowLongPtrW(hWnd,    // [in] HWND hWnd
                                         index);  // [in] int  nIndex
    if (0 == x)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror
        const DWORD lastError = GetLastError();
        if (0 != lastError)
        {
            Win32LastErrorFPutWSThenAbort(stderr,        // _In_ FILE          *stream
                                          description);  // _In_ const wchar_t *msg
        }
    }
    return (void *) x;
}

void *
Win32WindowHandleGetWindowPtrOrAbort(_In_ const HWND     hWnd,
                                     _In_ const int      index,
                                     _In_ const wchar_t *description)
{
    // @Nullable
    void *x = Win32WindowHandleTryGetWindowPtr(hWnd,          // _In_ const HWND     hWnd
                                               index,         // _In_ const int      index
                                               description);  // _In_ const wchar_t *description
    if (NULL == x)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,          // _In_ FILE          *stream
                                        L"NULL == %ls",  // _In_ const wchar_t *format
                                        description);    // ...
    }
    return x;
}

