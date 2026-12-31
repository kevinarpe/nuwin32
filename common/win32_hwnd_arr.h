/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WIN32_HWND_ARR
#define H_WIN32_COMMON_WIN32_HWND_ARR

// Ex: HWND         = struct Win32WStr
// Ex: HWND         = Win32WStr
// Ex: WIN32_HWND        = WIN32_WSTR
// Ex: win32.h      = win32_wstr.h
// Ex: ${include(arr(type))} = win32_wstr_arr.h
// Ex: Win32DoNotFreeData    = Win32WStrFreeData

// Ex: HWND         = struct Win32WStr *
// Ex: HWND         = Win32WStrPtr
// Ex: WIN32_HWND        = WIN32_WSTR_PTR
// Ex: win32.h      = win32_wstr.h
// Ex: ${include(arr(type))} = win32_wstr_ptr_arr.h
// Ex: Win32DoNotFreeData    = Win32WStrPtrFreeData

#include "win32.h"

struct HWNDArr
{
    /**
     * When {@code len} is zero, this field is {@code NULL}.
     */
    // @Nullable @EmptyStringAllowed
    HWND *arr;

    /**
     * Number of elements in {@link #arr}.
     * Always less than or equal to {@link #capacity}.
     */
    size_t len;

    /**
     * Maximum number of elements that can be stored in {@link #arr}.
     * Always greater than or equal to {@link #len}.
     */
    size_t capacity;
};

extern const struct HWNDArr WIN32_HWND_ARR_EMPTY;  /* =
    {
        .arr      = NULL,
        .len      = 0,
        .capacity = 0,
    }; */

void
HWNDArrAssertValid(// @EmptyContainerAllowed
    _In_ const struct HWNDArr *arr);

/**
 * @param arr
 *        if necessary, free {@code arr->arr}, then set to {@link #WIN32_HWND_ARR_EMPTY()}
 */
void
HWNDArrFreeDataOrAbort(
    // @EmptyContainerAllowed
    _Inout_ struct HWNDArr *arr);

/**
 * Ensure sufficient capacity (alloc, copy, free {@code arr->code}), then append one element.
 *
 * @param arr
 *        array to modify
 *
 * @param value
 *        element to add
 */
void
HWNDArrAppend(// @EmptyContainerAllowed
    _Inout_ struct HWNDArr *arr,
    _In_    /*const*/ HWND     *value);

#endif  // H_WIN32_COMMON_WIN32_HWND_ARR

