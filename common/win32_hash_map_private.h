/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_HASH_MAP_PRIVATE
#define H_WIN32_COMMON_HASH_MAP_PRIVATE

#include "win32_hash_map.h"

struct PrivateWin32HashMapEntry
{
    /**
     * {@code NULL} when the entry is unused.
     * Points to any type of key,
     * e.g., {@code &((size_t) 123)} or {@code (const char *) "abc"} or {@code (const wchar_t *) L"abc"}
     */
    // @Nullable
    void                       *nullableKey;
    /**
     * {@code NULL} or points to any type of value,
     * e.g., {@code &((size_t) 123)} or {@code (const char *) "abc"} or {@code (const wchar_t *) L"abc"}
     */
    // @Nullable
    void                       *nullableValue;
    /**
     * Callback to free {@link #nullableValue} if not {@code NULL}.
     */
    // @Nullable
    Win32HashMapKeyOrValueFunc  nullableValueFreeFunc;
};

struct Win32HashMap
{
    /**
     * Array of key-value entries.  Unused elements will be {@code NULL}.
     * Length of this array is stored in {@link #capacity}.
     * Number of used elements is stored in {@link #len}.
     */
    struct PrivateWin32HashMapEntry      *entryArr;
    size_t                                entryCount;
    size_t                                capacity;
    const size_t                          maxCapacity;
    const double                          loadFactor;
    const Win32HashMapKeyHashFunc         keyHashFunc;
    const Win32HashMapKeyIsEqualFunc      keyIsEqualFunc;
    const Win32HashMapKeyOrValueCopyFunc  keyCopyFunc;
    const Win32HashMapKeyOrValueFunc      keyFreeFunc;
};

#endif  // H_WIN32_COMMON_HASH_MAP_PRIVATE

