/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_API_MACRO
#define H_WIN32_COMMON_API_MACRO

#include "win32.h"

// Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-appendmenuw
#define WIN32_API_MACRO_APPEND_MENUW( \
        /* HMENU */ hMenu, \
        /* UINT */ uFlags, \
        /* UINT_PTR */ uIDNewItem, \
        /* LPCWSTR */ lpNewItem) \
    do { \
        if (0 == AppendMenuW(hMenu, uFlags, uIDNewItem, lpNewItem)) \
        { \
            Win32LastErrorFPrintFWThenAbort( \
                stderr, \
                L"0 == AppendMenuW(L## #hMenu, L## #uFlags, L## #uIDNewItem, L## #lpNewItem)"); \
        } \
    } \
    while (0)

#endif  // H_WIN32_COMMON_API_MACRO

