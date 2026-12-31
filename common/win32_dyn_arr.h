/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_DYN_ARR
#define H_WIN32_COMMON_DYN_ARR

#include "win32.h"

typedef void (*Win32DynArrAssignValue)(_Out_ void       *dest,
                                       _In_  const void *src);

typedef void (*Win32DynArrFreeValueOrAbort)(_Inout_ void *item);

struct Win32DynArr
{
    void                              *arr;
    size_t                             len;
    size_t                             capacity;
    const size_t                       sizeofValue;
    const Win32DynArrAssignValue       assignValue;
    const Win32DynArrFreeValueOrAbort  freeValueOrAbort;
};

struct Win32DynArr
Win32DynArrCreate(
    _In_ const size_t                      sizeofValue,
    _In_ const Win32DynArrAssignValue      assignValue,
    _In_ const Win32DynArrFreeValueOrAbort freeValueOrAbort);

void
Win32DynArrAssertValid(
    // @EmptyContainerAllowed
    _Inout_ struct Win32DynArr *arr);

void
Win32DynArrFreeDataOrAbort(
    // @EmptyContainerAllowed
    _Inout_ struct Win32DynArr *arr);

void
Win32DynArrAppend(
    _Inout_ struct Win32DynArr *dynArr,
    _In_    const void         *value);

#endif  // H_WIN32_COMMON_DYN_ARR

