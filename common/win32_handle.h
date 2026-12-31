/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_HANDLE
#define H_WIN32_COMMON_HANDLE

#include "win32.h"
#include "win32_wstr.h"

bool
Win32HandleTryClose(_Inout_ HANDLE            hObject,
                    _In_    const wchar_t    *handleDescription,
                    _Inout_ struct Win32WStr *errorWStr);

#endif  // H_WIN32_COMMON_HANDLE

