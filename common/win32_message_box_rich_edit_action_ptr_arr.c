/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_message_box_rich_edit_action_ptr_arr.h"
#include "win32_assert.h"
#include "win32_malloc.h"
#include "win32_errno.h"

// Ex: struct Win32MessageBoxRichEditAction *         = struct Win32WStr
// Ex: Win32MessageBoxRichEditActionPtr         = Win32WStr
// Ex: WIN32_MESSAGE_BOX_RICH_EDIT_ACTION_PTR        = WIN32_WSTR
// Ex: win32_message_box.h      = win32_wstr.h
// Ex: win32_message_box_rich_edit_action_ptr_arr.h = win32_wstr_arr.h
// Ex: Win32MessageBoxRichEditActionPtrFreeOrAbort    = Win32WStrFreeData

// Ex: struct Win32MessageBoxRichEditAction *         = struct Win32WStr *
// Ex: Win32MessageBoxRichEditActionPtr         = Win32WStrPtr
// Ex: WIN32_MESSAGE_BOX_RICH_EDIT_ACTION_PTR        = WIN32_WSTR_PTR
// Ex: win32_message_box.h      = win32_wstr.h
// Ex: win32_message_box_rich_edit_action_ptr_arr.h = win32_wstr_ptr_arr.h
// Ex: Win32MessageBoxRichEditActionPtrFreeOrAbort    = Win32WStrPtrFreeData

// extern
const struct Win32MessageBoxRichEditActionPtrArr WIN32_MESSAGE_BOX_RICH_EDIT_ACTION_PTR_ARR_EMPTY =
    {
        .arr      = NULL,
        .len      = 0,
        .capacity = 0,
    };

void
Win32MessageBoxRichEditActionPtrArrAssertValid(
    // @EmptyContainerAllowed
    _In_ const struct Win32MessageBoxRichEditActionPtrArr *arr)
{
    WIN32_ASSERT(NULL != arr);  // _In_ const bool assertResult

    WIN32_ASSERTF((NULL == arr->arr && 0 == arr->len) || (NULL != arr->arr && 0 != arr->len),            // _In_ const bool     assertResult
                  L"(NULL == arr->arr:%p && 0 == arr->len:%zu) || (NULL != arr->arr && 0 != arr->len)",  // _In_ const wchar_t *format
                  arr->arr, arr->len);                                                                   // _In_ ...

    WIN32_ASSERTF(arr->len <= arr->capacity,     // _In_ const bool     assertResult
                  L"arr->len <= arr->capacity",  // _In_ const wchar_t *format
                  arr->len, arr->capacity);      // _In_ ...
}

void
Win32MessageBoxRichEditActionPtrArrFreeDataOrAbort(
    // @EmptyContainerAllowed
    _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr)
{
    Win32MessageBoxRichEditActionPtrArrAssertValid(arr);  // _In_ const struct Win32MessageBoxRichEditActionPtrArr *arr

    if (NULL != arr->arr)
    {
        for (size_t i = 0; i < arr->len; ++i)
        {
            struct Win32MessageBoxRichEditAction * *item = arr->arr + i;
            Win32MessageBoxRichEditActionPtrFreeOrAbort(item);  // _Inout_ struct Win32MessageBoxRichEditAction * *item
        }

        Win32FreeOrAbort((void **) &(arr->arr));  // _Inout_ void **lppData
    }

    *arr = WIN32_MESSAGE_BOX_RICH_EDIT_ACTION_PTR_ARR_EMPTY;
}

static size_t
StaticCalcNewCapacity0(
    _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr,
    _In_    const size_t             minCapacity)
{
    // Paranoid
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
    _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr,
    _In_    const size_t             minCapacity)
{
    const size_t newCapacity = StaticCalcNewCapacity0(arr,           // _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr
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
 */
// Inspired by: https://github.com/openjdk/jdk/blob/master/src/java.base/share/classes/java/util/ArrayList.java#L216
static void
StaticEnsureCapacity(
    _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr,
    _In_    const size_t             minCapacity)
{
    WIN32_ASSERT(minCapacity > 0);  // _In_ const bool assertResult

    if (minCapacity <= arr->capacity)
    {
        return;
    }

    const size_t newCapacity = StaticCalcNewCapacity(arr,           // _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr
                                                     minCapacity);  // _In_    const size_t       minCapacity

    struct Win32MessageBoxRichEditAction * *newArr =
        Win32CAllocOrAbort(
            newCapacity,  // _In_ const size_t numItem
            sizeof(struct Win32MessageBoxRichEditAction *));  // _In_ const size_t sizeOfEachItem

    if (NULL != arr->arr)
    {
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/memcpy-s-wmemcpy-s?view=msvc-170
        const errno_t e = memcpy_s(newArr,                               // void       *dest
                                   newCapacity * sizeof(struct Win32MessageBoxRichEditAction *),  // size_t      destSize
                                   arr->arr,                             // const void *src
                                   arr->len * sizeof(struct Win32MessageBoxRichEditAction *));    // size_t      count
        if (0 != e)
        {
            Win32ErrnoFPrintFWThenAbort(e,                                              // _In_    const errno_t  errnum
                                        stderr,                                         // _Inout_ FILE          *stream
                                        L"\
0 == memcpy_s(newArr,\
              newCapacity:%zu * sizeof(struct Win32MessageBoxRichEditAction *):%zu,\
              arr->arr,\
              arr->len:%zu * sizeof(struct Win32MessageBoxRichEditAction *))",                                   // _In_ const wchar_t *format
                                        newCapacity, sizeof(struct Win32MessageBoxRichEditAction *), arr->len);  // _In_ ...
        }

        Win32FreeOrAbort((void **) &(arr->arr));  // _Inout_ void **lppData
    }

    arr->arr      = newArr;
    arr->capacity = newCapacity;
}

void
Win32MessageBoxRichEditActionPtrArrAppend(
    // @EmptyContainerAllowed
    _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr,
    _In_    /*const*/ struct Win32MessageBoxRichEditAction *     *item)
{
    Win32MessageBoxRichEditActionPtrArrAssertValid(arr);  // _In_ const struct Win32MessageBoxRichEditActionPtrArr *arr

    if (arr->len == arr->capacity)
    {
        StaticEnsureCapacity(arr,                 // _Inout_ struct Win32MessageBoxRichEditActionPtrArr *arr
                             1 + arr->capacity);  // _In_    const size_t       minCapacity
    }

    arr->arr[arr->len] = *item;
    arr->len += 1;
}

