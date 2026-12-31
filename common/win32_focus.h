/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_FOCUS
#define H_WIN32_COMMON_FOCUS

#include "win32.h"

/**
 * @param hNullableWnd
 *        window (widget) handle to set focus
 *        if NULL, no windows will be in focus and all keystrokes are ignored
 *
 * @param errorFormat
 *        printf-style format string when set focus fails.
 *        may be empty; usually does NOT end with newline: L"\r\n"
 *        Ex: L"my error message: %d %d %c"
 *
 * @param ...
 *        zero or more args used by {@code errorFormat}
 *        Ex: 123, -456, 'b'
 *
 * @return nullable window (widget) handle that *lost* focus
 */
// @Nullable
HWND
Win32SetFocusOrAbort(// @Nullable
                     _In_opt_ HWND           hNullableWnd,
                     _In_     const wchar_t *errorFormat,
                     _In_     ...);

#endif  // H_WIN32_COMMON_FOCUS

