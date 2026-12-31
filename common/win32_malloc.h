/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_MALLOC
#define H_WIN32_COMMON_MALLOC

#include "win32.h"
#include <stddef.h>  // required for size_t

/**
 * Allocates {@code numItem * sizeOfEachItem} bytes of memory, then sets all bytes to zero.
 * Throws an exception on failure to allocate requested memory.
 * Logs error and aborts if {@code numItem * sizeOfEachItem} causes 64-bit unsigned long long int (size_t) overflow.
 */
void *
Win32CAllocOrAbort(_In_ const size_t numItem,
                   _In_ const size_t sizeOfEachItem);

/**
 * Re-allocates (or frees) the memory pointed to by {@code origPtr}.
 * If {@code numItem * sizeOfEachItem} is larger than original allocation, all new bytes are set to zero.
 * Throws an exception on failure to allocate requested memory.
 * Logs error and aborts if {@code numItem * sizeOfEachItem} causes 64-bit unsigned long long int (size_t) overflow.
 *
 * @param numItem
 *        if zero, then memory pointed to by {@code origPtr} will be freed via {@link Win32Free()}
 *
 * @param sizeOfEachItem
 *        if zero, then memory pointed to by {@code origPtr} will be freed via {@link Win32Free()}
 *
 * @return {@code origPtr} if the allocation was not relocated, or a new point to relocated allocation.
 *         If {@code numItem} or {@code sizeOfEachItem} is zero, then {@code NULL} is returned.
 */
// @Nullable
void *
Win32ReAllocOrAbort(_In_ void         *origPtr,
                    _In_ const size_t  numItem,
                    _In_ const size_t  sizeOfEachItem);

/**
 * Frees memory pointed to by {@code p}, then sets: {@code *p = NULL}.
 *
 * @param p
 *        if {@code NULL == *p}, no action is taken
 */
void
Win32FreeOrAbort(_Inout_ void **p);

/**
 * This is useful for dynamic array classes that do not require items to free (internal) data.
 */
void
Win32DoNotFreeData(__attribute__((unused))
                   _In_ void *key);

#endif  // #ifndef H_WIN32_COMMON_MALLOC

