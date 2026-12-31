/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_ICON
#define H_WIN32_COMMON_ICON

#include "win32_wstr.h"
#include <stdio.h>

bool
Win32IconTryLoad(_In_opt_ HINSTANCE      hNullableInstance,
                 _In_     const wchar_t *iconName,
                 _Out_    HICON         *hIcon,
                 _In_     FILE          *errorStream);

HICON
Win32IconLoadOrAbort(_In_opt_ HINSTANCE      hNullableInstance,
                     _In_     const wchar_t *iconName);

bool
Win32IconTryGetDimensions(_In_  HICON  hIcon,
                          _Out_ SIZE  *size,
                          _In_  FILE  *errorStream);

SIZE
Win32IconGetDimensionsOrAbort(_In_ HICON hIcon);

#endif  // H_WIN32_COMMON_ICON

