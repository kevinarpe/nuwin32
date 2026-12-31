/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_clipboard.h"
#include "win32_assert.h"
#include "win32_last_error.h"
#include "win32_log.h"
#include "win32_errno.h"

void
Win32ClipboardWriteWStrOrAbort(// @Nullable
                               _In_  HWND                    hNullableWnd,
                               _In_  const struct Win32WStr *wstr)
{
    if (false == Win32ClipboardTryWriteWStr(hNullableWnd,  // _In_  HWND               hNullableWnd
                                            wstr,          // _In_  const struct WStr *wstr
                                            stderr))       // _Out_ FILE              *errorStream
    {
        abort();
    }
}

bool
Win32ClipboardTryWriteWStr(// @Nullable
                           _In_    HWND                    hNullableWnd,
                           _In_    const struct Win32WStr *wstr,
                           _Inout_ FILE                   *errorStream)
{
    Win32WStrAssertValid(wstr);  // _In_  const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != errorStream);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/dataxchg/using-the-clipboard
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-openclipboard
    if (0 == OpenClipboard(hNullableWnd))  // [in, optional] HWND hWndNewOwner
    {
        Win32LastErrorTryFPutWS(errorStream,                          // _In_    FILE          *stream
                                L"0 == OpenClipboard(hNullableWnd)",  // _In_    const wchar_t *msg
                                errorStream);                         // _Inout_ FILE          *errorStream
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-emptyclipboard
    if (0 == EmptyClipboard())
    {
        Win32LastErrorTryFPutWS(errorStream,               // _In_    FILE          *stream
                                L"0 == EmptyClipboard()",  // _In_    const wchar_t *msg
                                errorStream);              // _Inout_ FILE          *errorStream
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-globalalloc
    const size_t globalSize = sizeof(wchar_t) * (1 + wstr->len);
    // @Nullable
    const HGLOBAL hGlobal = GlobalAlloc(GMEM_MOVEABLE,  // [in] UINT   uFlags
                                        globalSize);    // [in] SIZE_T dwBytes
    if (NULL == hGlobal)
    {
        Win32LastErrorTryFPutWS(errorStream,                                        // _In_    FILE          *stream
                                L"NULL == GlobalAlloc(GMEM_MOVEABLE, globalSize)",  // _In_    const wchar_t *msg
                                errorStream);                                       // _Inout_ FILE          *errorStream
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-globallock
    // @Nullable
    wchar_t *globalWCharArr = GlobalLock(hGlobal);  // [in] HGLOBAL hMem
    if (NULL == globalWCharArr)
    {
        Win32LastErrorTryFPutWS(errorStream,                                // _In_    FILE          *stream
                                L"Win32ClipboardTryWriteWStr: GlobalLock",  // _In_    const wchar_t *msg
                                errorStream);                               // _Inout_ FILE          *errorStream
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strcpy-s-wcscpy-s-mbscpy-s?view=msvc-170
    const errno_t wcscpyErrno =
        wcscpy_s(globalWCharArr,  // [inout] wchar_t       *dest
                 // "Ensure that this size accounts for the terminating NULL following the string."
                 globalSize,      // [in]    rsize_t        dest_size
                 wstr->arr);      // [in]    const wchar_t *src

    if (0 != wcscpyErrno)
    {
        Win32ErrnoFPrintFW(wcscpyErrno,                                                        // _In_    const errno_t  errnum
                           stderr,                                                             // _Inout_ FILE          *stream
                           L"%d == wcscpy_s(globalWCharArr, globalSize:%zu, wstr->arr[%ls])",  // _In_    const wchar_t *format
                           wcscpyErrno, globalSize, wstr->arr);                                // _In_    ...
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-globalunlock
    if (0 == GlobalUnlock(hGlobal)  // [in] HGLOBAL hMem
        && NO_ERROR != GetLastError())
    {
        Win32LastErrorTryFPutWS(errorStream,                                  // _In_    FILE          *stream
                                L"Win32ClipboardTryWriteWStr: GlobalUnlock",  // _In_    const wchar_t *msg
                                errorStream);                                 // _Inout_ FILE          *errorStream
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setclipboarddata
    if (NULL == SetClipboardData(CF_UNICODETEXT,  // [in]           UINT   uFormat
                                 hGlobal))        // [in, optional] HANDLE hMem
    {
        Win32LastErrorTryFPutWS(errorStream,                                                           // _In_    FILE          *stream
                                L"Win32ClipboardTryWriteWStr: SetClipboardData(CF_UNICODETEXT, ...)",  // _In_    const wchar_t *msg
                                errorStream);                                                          // _Inout_ FILE          *errorStream
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-closeclipboard
    if (0 == CloseClipboard())
    {
        Win32LastErrorTryFPutWS(errorStream,                                    // _In_    FILE          *stream
                                L"Win32ClipboardTryWriteWStr: CloseClipboard",  // _In_    const wchar_t *msg
                                errorStream);                                   // _Inout_ FILE          *errorStream
        return false;
    }
    return true;
}

