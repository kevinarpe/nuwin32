/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_rect.h"

LONG
Win32RectGetWidth(_In_ const RECT r)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windef/ns-windef-rect
    // "right: Specifies the x-coordinate of the lower-right corner of the rectangle."
    // "left: Specifies the x-coordinate of the upper-left corner of the rectangle."
    const LONG x = r.right - r.left;
    return x;
}

LONG
Win32RectGetHeight(_In_ const RECT r)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windef/ns-windef-rect
    // "bottom: Specifies the y-coordinate of the lower-right corner of the rectangle."
    // "top: Specifies the y-coordinate of the upper-left corner of the rectangle."
    const LONG x = r.bottom - r.top;
    return x;
}

struct RECTEx
Win32RectCreateEx(_In_ const RECT r)
{
    const LONG width  = Win32RectGetWidth(r);  // _In_ const RECT r
    const LONG height = Win32RectGetHeight(r);  // _In_ const RECT r
    struct RECTEx x = {
        .r      = r,
        .width  = width,
        .height = height,
        .size   = (SIZE) { .cx = width, .cy = height },
    };
    return x;
}

