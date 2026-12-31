/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_CLIPBOARD
#define H_WIN32_COMMON_CLIPBOARD

#include "win32_wstr.h"
#include <stdio.h>

/**
 * This is a convenient function to call {@link Win32ClipboardTryWriteWStr()}
 * where {@code errorStream} is {@code stderr}.  On failure, {@link abort()} is called.
 */
void
Win32ClipboardWriteWStrOrAbort(// @Nullable
                               _In_  HWND                    hNullableWnd,
                               _In_  const struct Win32WStr *wstr);

/**
 * @param hNullableWnd
 *        "A handle to the window to be associated with the open clipboard.
 *         If this parameter is NULL, the open clipboard is associated with the current task."
 *
 * @param wstr
 *        text to write to clipboard as format {@code CF_UNICODETEXT}
 *
 * @param errorStream
 *        on failure, error message is written here
 *
 * @return {@code true} on success, else {@code false} and error message is written to {@code errorStream}
 */
bool
Win32ClipboardTryWriteWStr(// @Nullable
                           _In_    HWND                    hNullableWnd,
                           _In_    const struct Win32WStr *wstr,
                           _Inout_ FILE                   *errorStream);

#endif  // H_WIN32_COMMON_CLIPBOARD

