/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Passport.
 * NuWin32/Passport is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_CONFIG_ENTRY_ARR
#define H_WIN32_COMMON_CONFIG_ENTRY_ARR

// Ex: struct ConfigEntry         = struct Win32WStr
// Ex: ConfigEntry         = Win32WStr
// Ex: CONFIG_ENTRY        = WIN32_WSTR
// Ex: config_entry.h      = win32_wstr.h
// Ex: ${include(arr(type))} = win32_wstr_arr.h
// Ex: ConfigEntryFreeDataOrAbort    = Win32WStrFreeData

// Ex: struct ConfigEntry         = struct Win32WStr *
// Ex: ConfigEntry         = Win32WStrPtr
// Ex: CONFIG_ENTRY        = WIN32_WSTR_PTR
// Ex: config_entry.h      = win32_wstr.h
// Ex: ${include(arr(type))} = win32_wstr_ptr_arr.h
// Ex: ConfigEntryFreeDataOrAbort    = Win32WStrPtrFreeData

#include "config_entry.h"

struct ConfigEntryArr
{
    /**
     * When {@code len} is zero, this field is {@code NULL}.
     */
    // @Nullable @EmptyStringAllowed
    struct ConfigEntry *arr;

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

extern const struct ConfigEntryArr CONFIG_ENTRY_ARR_EMPTY;  /* =
    {
        .arr      = NULL,
        .len      = 0,
        .capacity = 0,
    }; */

void
ConfigEntryArrAssertValid(// @EmptyContainerAllowed
    _In_ const struct ConfigEntryArr *arr);

/**
 * @param arr
 *        if necessary, free {@code arr->arr}, then set to {@link #CONFIG_ENTRY_ARR_EMPTY()}
 */
void
ConfigEntryArrFreeDataOrAbort(
    // @EmptyContainerAllowed
    _Inout_ struct ConfigEntryArr *arr);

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
ConfigEntryArrAppend(// @EmptyContainerAllowed
    _Inout_ struct ConfigEntryArr *arr,
    _In_    /*const*/ struct ConfigEntry     *value);

#endif  // H_WIN32_COMMON_CONFIG_ENTRY_ARR

