/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_focus.h"
#include "win32_assert.h"
#include "win32_last_error.h"

// @Nullable
HWND
Win32SetFocusOrAbort(// @Nullable
                     _In_opt_ HWND           hNullableWnd,
                     _In_     const wchar_t *errorFormat,
                     _In_     ...)
{
    WIN32_ASSERT(NULL != errorFormat);
    WIN32_ASSERT(L'\0' != errorFormat[0]);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
    SetLastError(0);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setfocus
    // Before this function returns, the following window messages are received by wndproc:
    // WM_QUERYNEWPALETTE, WM_ACTIVATEAPP, WM_NCACTIVATE, WM_ACTIVATE(, WM_SETFOCUS, WM_KILLFOCUS), WM_COMMAND

    // @Nullable
    const HWND nullableHWndLostFocus = SetFocus(hNullableWnd);

    if (NULL == nullableHWndLostFocus  // [in, optional] HWND hWnd
        && 0 != GetLastError())
    {
        // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
        va_list ap;
        va_start(ap, errorFormat);
        Win32LastErrorFPrintFWVThenAbort(stderr,       // _In_  FILE          *stream
                                         errorFormat,  // _In_  const wchar_t *format
                                         ap);          // _In_  va_list        ap
    }
    return nullableHWndLostFocus;
}


