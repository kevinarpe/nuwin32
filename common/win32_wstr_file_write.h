/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WSTR_FILE_WRITE
#define H_WIN32_COMMON_WSTR_FILE_WRITE

#include "win32.h"
#include "win32_wstr.h"

bool
Win32WStrFileWriteTry(_In_    const struct Win32WStr *filePathWStr,
//                      _In_    const DWORD             creationDisposition,
                      _In_    const UINT              win32CodePage,
                      // @EmptyStringAllowed
                      _In_    const struct Win32WStr *srcWStr,
                      _Inout_ struct Win32WStr       *errorWStr);

#endif  // H_WIN32_COMMON_WSTR_FILE_WRITE

