/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_RECT
#define H_WIN32_COMMON_RECT

#include "win32.h"

LONG
Win32RectGetWidth(_In_ const RECT r);

LONG
Win32RectGetHeight(_In_ const RECT r);

struct RECTEx
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windef/ns-windef-rect
    // struct { LONG left; LONG top; LONG right; LONG bottom; };
    RECT r;
    // Pre-compute width and height
// TODO(REMOVE ME)
    LONG width;
// TODO(REMOVE ME)
    LONG height;
    SIZE size;
};

struct RECTEx
Win32RectCreateEx(_In_ const RECT r);

#endif  // H_WIN32_COMMON_RECT

