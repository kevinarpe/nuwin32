/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_dyn_arr.h"
#include "win32_assert.h"
#include "win32_malloc.h"
#include "win32_errno.h"

struct Win32DynArr
Win32DynArrCreate(
    _In_ const size_t                      sizeofValue,
    _In_ const Win32DynArrAssignValue      assignValue,
    _In_ const Win32DynArrFreeValueOrAbort freeValueOrAbort)
{
    WIN32_ASSERT(sizeofValue > 0);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != assignValue);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != freeValueOrAbort);  // _In_ const bool assertResult

    struct Win32DynArr x = {
        .arr              = NULL,
        .len              = 0,
        .capacity         = 0,
        .sizeofValue      = sizeofValue,
        .assignValue      = assignValue,
        .freeValueOrAbort = freeValueOrAbort,
    };

    return x;
}

void
Win32DynArrAssertValid(
    // @EmptyContainerAllowed
    _Inout_ struct Win32DynArr *arr)
{
    WIN32_ASSERT(NULL != arr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL == arr->arr || 0 != arr->len);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL == arr->arr || 0 != arr->capacity);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL == arr->arr || arr->sizeofValue > 0);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL == arr->arr || NULL != arr->assignValue);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL == arr->arr || NULL != arr->freeValueOrAbort);  // _In_ const bool assertResult
}

void
Win32DynArrFreeDataOrAbort(
    // @EmptyContainerAllowed
    _Inout_ struct Win32DynArr *arr)
{
    Win32DynArrAssertValid(arr);  // _Inout_ struct Win32DynArr *arr

    if (NULL != arr->arr)
    {
        for (size_t i = 0; i < arr->len; ++i)
        {
            void *item = arr->arr + i;
            (arr->freeValueOrAbort)(item);
        }
    }

    arr->len = 0;
}

static size_t
StaticCalcNewCapacity0(
    _Inout_ struct Win32DynArr *arr,
    _In_    const size_t        minCapacity)
{
    Win32DynArrAssertValid(arr);  // _Inout_ struct Win32DynArr *arr
    WIN32_ASSERT(minCapacity > 0);  // _In_ const bool assertResult

    // Important: Can be zero.
    const size_t targetCapacity = 2 * arr->capacity;

    const bool hasOverflow = (targetCapacity < arr->capacity);

    if (hasOverflow || targetCapacity < minCapacity)
    {
        return minCapacity;
    }
    else {
        return targetCapacity;
    }
}

static size_t
StaticCalcNewCapacity(
    _Inout_ struct Win32DynArr *arr,
    _In_    const size_t        minCapacity)
{
    Win32DynArrAssertValid(arr);  // _Inout_ struct Win32DynArr *arr
    WIN32_ASSERT(minCapacity > 0);  // _In_ const bool assertResult

    const size_t newCapacity = StaticCalcNewCapacity0(arr,           // _Inout_ struct ${name(type)}Arr *arr
                                                      minCapacity);  // _In_    const size_t       minCapacity

    WIN32_ASSERTF(newCapacity > arr->capacity,             // _In_ const bool     assertResult
                  L"newCapacity:%zu > arr->capacity:%zu",  // _In_ const wchar_t *format
                  newCapacity, arr->capacity);             // _In_ ...

    return newCapacity;
}

/**
 * Expands builder capacity to the greater of: one, {@code minCapacity}, or {@code 2 * b->capacity}.
 *
 * @param minCapacity
 *        must be positive
 *
 */
// Inspired by: https://github.com/openjdk/jdk/blob/master/src/java.base/share/classes/java/util/ArrayList.java#L216
static void
StaticEnsureCapacity(
    _Inout_ struct Win32DynArr *arr,
    _In_    const size_t        minCapacity)
{
    Win32DynArrAssertValid(arr);  // _Inout_ struct Win32DynArr *arr
    WIN32_ASSERT(minCapacity > 0);  // _In_ const bool assertResult

    if (minCapacity <= arr->capacity)
    {
        return;
    }

    const size_t newCapacity = StaticCalcNewCapacity(arr,           // _Inout_ struct ${name(type)}Arr *arr
                                                     minCapacity);  // _In_    const size_t       minCapacity
    void *newArr =
        Win32CAllocOrAbort(
            newCapacity,       // _In_ const size_t numValue
            arr->sizeofValue);  // _In_ const size_t sizeOfEachValue

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/memcpy-s-wmemcpy-s?view=msvc-170
    const errno_t e = memcpy_s(newArr,                         // void       *dest
                               newCapacity * arr->sizeofValue,  // size_t      destSize
                               arr->arr,                       // const void *src
                               arr->len * arr->sizeofValue);    // size_t      count
    if (0 != e)
    {
        Win32ErrnoFPrintFWThenAbort(e,                                        // _In_    const errno_t  errnum
                                    stderr,                                   // _Inout_ FILE          *stream
                                    L"\
0 == memcpy_s(newArr,\
              newCapacity:%zu * sizeofValue:%zu,\
              arr->arr,\
              arr->len:%zu * sizeofValue)",                                    // _In_ const wchar_t *format
                                    newCapacity, arr->sizeofValue, arr->len);  // _In_ ...
    }

    Win32FreeOrAbort((void **) &(arr->arr));  // _Inout_ void **lppData

    arr->arr      = newArr;
    arr->capacity = newCapacity;
}

void
Win32DynArrAppend(
    // @EmptyContainerAllowed
    _Inout_ struct Win32DynArr *arr,
    _In_    const void         *value)
{
    Win32DynArrAssertValid(arr);  // _Inout_ struct Win32DynArr *arr
    WIN32_ASSERT(NULL != value);  // _In_ const bool assertResult

    if (arr->len == arr->capacity)
    {
        StaticEnsureCapacity(arr,                 // _Inout_ struct ${name(type)}Arr *arr
                             1 + arr->capacity);  // _In_    const size_t       minCapacity
    }

    (arr->assignValue)(arr->arr + arr->len,  // _Out_ void       *dest
                       value);               // _In_  const void *src
    arr->len += 1;
}

