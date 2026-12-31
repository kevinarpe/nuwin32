/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WINDOW_HANDLE
#define H_WIN32_COMMON_WINDOW_HANDLE

#include "win32.h"

void
Win32WindowHandleSetWindowPtr(_In_ const HWND     hWnd,
                              _In_ const int      index,
                              // @Nullable
                              _In_ const void    *nullablePtr,
                              _In_ const wchar_t *description);

/**
 * @return if unset, result is {@code null}
 */
// @Nullable
void *
Win32WindowHandleTryGetWindowPtr(_In_ const HWND     hWnd,
                                 _In_ const int      index,
                                 _In_ const wchar_t *description);

/**
 * If unset, abort with error.
 */
void *
Win32WindowHandleGetWindowPtrOrAbort(_In_ const HWND     hWnd,
                                     _In_ const int      index,
                                     _In_ const wchar_t *description);

#endif  // H_WIN32_COMMON_WINDOW_HANDLE

