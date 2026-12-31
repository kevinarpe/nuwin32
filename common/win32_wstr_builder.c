/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_wstr_builder.h"
#include "win32_assert.h"
#include "win32_malloc.h"
#include "win32_log.h"
#include "win32_errno.h"

// extern
const struct Win32WStrBuilder WIN32_WSTR_BUILDER_EMPTY =
    {
        .arr      = L"",
        .len      = 0,
        .capacity = 0,
    };

static void
StaticWStrBuilderAssertValid(// @EmptyContainerAllowed
                             _In_ const struct Win32WStrBuilder *b)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult
    // Intentional: Do not assert about b->len because it is unsigned (size_t).
    WIN32_ASSERT(NULL != b->arr);  // _In_ const bool assertResult

    WIN32_ASSERTF(b->len <= b->capacity,     // _In_ const bool     assertResult
                  L"b->len <= b->capacity",  // _In_ const wchar_t *format
                  b->len, b->capacity);      // _In_ ...
}

void
Win32WStrBuilderFreeDataOrAbort(// @EmptyContainerAllowed
                                _Inout_ struct Win32WStrBuilder *b)
{
    StaticWStrBuilderAssertValid(b);  // _In_ const struct Win32WStrBuilder *b

    if (L'\0' != b->arr[0])
    {
        Win32FreeOrAbort((void **) &(b->arr));  // _Inout_ void **lppData
    }

    *b = WIN32_WSTR_BUILDER_EMPTY;
}

static size_t
StaticCalcNewCapacity0(_Inout_ struct Win32WStrBuilder *b,
                       _In_    const size_t             minCapacity)
{
    // Paranoid
    WIN32_ASSERT(minCapacity > 0);  // _In_ const bool assertResult

    // Important: Can be zero.
    const size_t targetCapacity = 2 * b->capacity;

    const bool hasOverflow = (targetCapacity < b->capacity);

    if (hasOverflow || targetCapacity < minCapacity)
    {
        return minCapacity;
    }
    else {
        return targetCapacity;
    }
}

static size_t
StaticCalcNewCapacity(_Inout_ struct Win32WStrBuilder *b,
                      _In_    const size_t             minCapacity)
{
    const size_t newCapacity = StaticCalcNewCapacity0(b,             // _Inout_ struct Win32WStrBuilder *b
                                                      minCapacity);  // _In_    const size_t             minCapacity

    WIN32_ASSERTF(newCapacity > b->capacity,             // _In_ const bool     assertResult
                  L"newCapacity:%zu > b->capacity:%zu",  // _In_ const wchar_t *format
                  newCapacity, b->capacity);             // _In_ ...

    return newCapacity;
}

/**
 * Expands builder capacity to the greater of: one, {@code minCapacity}, or {@code 2 * b->capacity}.
 *
 * @param minCapacity
 *        must be positive
 */
static void
StaticEnsureCapacity(_Inout_ struct Win32WStrBuilder *b,
                     _In_    const size_t             minCapacity)
{
    WIN32_ASSERT(minCapacity > 0);  // _In_ const bool assertResult

    if (minCapacity <= b->capacity)
    {
        return;
    }

    const size_t newCapacity = StaticCalcNewCapacity(b,             // _Inout_ struct Win32WStrBuilder *b
                                                     minCapacity);  // _In_    const size_t             minCapacity

    // Important: +1 for trailing null char
    wchar_t *newArr = Win32CAllocOrAbort(1 + newCapacity,   // _In_ const size_t numItem
                                         sizeof(wchar_t));  // _In_ const size_t sizeOfEachItem

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/memcpy-s-wmemcpy-s?view=msvc-170
    const errno_t e = memcpy_s(newArr,                               // void *dest
                               // Important: +1 for trailing null char
                               (1 + newCapacity) * sizeof(wchar_t),  // size_t destSize
                               b->arr,                               // const void *src
                               b->len * sizeof(wchar_t));            // size_t count
    if (0 != e)
    {
        Win32ErrnoFPrintFWThenAbort(e,                                      // _In_    const errno_t  errnum
                                    stderr,                                 // _Inout_ FILE          *stream
                                    L"\
0 == memcpy_s(newArr,\
              1 + newCapacity:%zu * sizeof(wchar_t):%zu,\
              b->arr,\
              b->len:%zu * sizeof(wchar_t))",                               // _In_    const wchar_t *format
                                    newCapacity, sizeof(wchar_t), b->len);  // _In_    ...
    }

    // This is a trick.  Macro WIN32_WSTR_BUILDER_EMPTY() will set b->arr = L"", which implies a constant literal
    // (read-only data that cannot be free'd).  If capacity is non-zero, then b->arr has been heap-allocated.
    if (b->capacity > 0)
    {
        Win32FreeOrAbort((void **) &(b->arr));  // _Inout_ void **lppData
    }

    b->arr      = newArr;
    b->capacity = newCapacity;
}

void
Win32WStrBuilderAppendWChar(_Inout_ struct Win32WStrBuilder *b,
                            _In_    const wchar_t            ch)
{
    StaticWStrBuilderAssertValid(b);  // _In_ const struct Win32WStrBuilder *b

    if (b->len == b->capacity)
    {
        StaticEnsureCapacity(b,                 // _Inout_ struct Win32WStrBuilder *b
                             1 + b->capacity);  // _In_    const size_t             minCapacity
    }

    b->arr[b->len + 0] = ch;
    b->arr[b->len + 1] = L'\0';
    b->len++;
}

void
Win32WStrBuilderAppendWStr(_Inout_ struct Win32WStrBuilder *b,
                           // @EmptyStringAllowed
                           _In_    const struct Win32WStr  *wstr)
{
    StaticWStrBuilderAssertValid(b);  // _In_ const struct Win32WStrBuilder *b
    Win32WStrAssertValid(wstr);  // _In_ const struct Win32WStr *wstr

    if (0 == wstr->len)
    {
        return;
    }

    if (b->len + wstr->len > b->capacity)
    {
        StaticEnsureCapacity(b,                    // _Inout_ struct Win32WStrBuilder *b
                             b->len + wstr->len);  // _In_    const size_t             minCapacity
    }

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strcpy-wcscpy-mbscpy?view=msvc-170
    wcscpy(b->arr + b->len,  // wchar_t *strDestination
           wstr->arr);       // const wchar_t *strSource

    b->len += wstr->len;
}

void
Win32WStrBuilderAppendSprintfOrAbort(_Inout_ struct Win32WStrBuilder *b,
                                     // @EmptyStringAllowed
                                     _In_    const wchar_t *format,
                                     _In_    ...)
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);

    if (false == Win32WStrBuilderAppendTrySprintfV(b,           // _Inout_ struct Win32WStrBuilder *b
                                                   &errorWStr,  // _Inout_ struct Win32WStr        *errorWStr
                                                   format,      // _In_    const wchar_t           *format
                                                   ap))         // _In_    va_list                  ap
    {
        WIN32_LOGWF(stderr,           // _In_ FILE          *fp
                    L"ERROR: %ls\n",  // _In_ const wchar_t *format
                    errorWStr);       // _In_ ...
        abort();
    }

    va_end(ap);
}

bool
Win32WStrBuilderAppendTrySprintf(_Inout_ struct Win32WStrBuilder *b,
                                 _Inout_ struct Win32WStr        *errorWStr,
                                 // @EmptyStringAllowed
                                 _In_    const wchar_t           *format,
                                 _In_    ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);

    const bool result = Win32WStrBuilderAppendTrySprintfV(b,          // _Inout_ struct Win32WStrBuilder *b
                                                          errorWStr,  // _Inout_ struct Win32WStr        *errorWStr
                                                          format,     // _In_    const wchar_t           *format
                                                          ap);        // _In_    va_list                  ap
    va_end(ap);

    return result;
}

bool
Win32WStrBuilderAppendTrySprintfV(_Inout_ struct Win32WStrBuilder *b,
                                  _Inout_ struct Win32WStr        *errorWStr,
                                  // @EmptyStringAllowed
                                  _In_    const wchar_t           *format,
                                  _In_    va_list                  ap)
{
    StaticWStrBuilderAssertValid(b);  // _In_ const struct Win32WStrBuilder *b
    Win32WStrAssertValid(errorWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != format);  // _In_ const bool assertResult

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap_copy;
    va_copy(ap_copy, ap);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    // Ref: https://en.cppreference.com/w/c/io/vfwprintf -> vswprintf
    // Definition (3): "Writes the results to a wide string buffer. At most bufsz-1 wide characters are written followed by null wide character.
    //                  The resulting wide character string will be terminated with a null wide character, unless bufsz is zero."
    // Return Value (3): "The number of wide characters written if successful or negative value if an error occurred.
    //                    If the resulting string gets truncated due to bufsz limit,
    //                    function returns the total number of characters (not including the terminating null wide character)
    //                    which would have been written, if the limit were not imposed."
    //                    Unstated assumption: The return value does *not* include trailing NULL char.
    const int wcharCount = vswprintf(NULL,      // wchar_t *buffer
                                     0,         // size_t bufsz
                                     format,    // const wchar_t *format
                                     ap_copy);  // va_list vlist
    va_end(ap_copy);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    // Return value: vsprintf and vswprintf return the number of characters written, not including the terminating NULL character,
    // or a negative value if an output error occurs.
    if (wcharCount < 0)
    {
        Win32WStrSprintf(errorWStr,            // _Inout_ struct WStr   *destWStr
                                               // _In_    const wchar_t *format
                         L"Internal error: Unexpected Win32 API failure: %d == vswprintf(NULL, 0, format[%ls], ap_copy)",
                         wcharCount, format);  // _In_    ...
        return false;
    }

    const size_t lenBeforeResize = b->len;

    if (b->len + wcharCount > b->capacity)
    {
        StaticEnsureCapacity(b,                     // _Inout_ struct Win32WStrBuilder *b
                             b->len + wcharCount);  // _In_    const size_t             minCapacity
    }

    va_copy(ap_copy, ap);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    const int wcharCount2 = vswprintf(b->arr + lenBeforeResize,   // wchar_t *buffer
                                      1 + wcharCount,             // size_t bufsz (includes terminating null wchar_t)
                                      format,                     // const wchar_t *format
                                      ap);                        // va_list vlist
    va_end(ap);

    if (wcharCount2 < 0)
    {
        Win32WStrSprintf(errorWStr,                         // _Inout_ struct WStr   *destWStr
                                                            // _In_    const wchar_t *format
                         L"Internal error: %d == vswprintf(destWStr->wcharArr, 1 + wcharCount:%d, format[%ls], ap)",
                         wcharCount2, wcharCount, format);  // _In_    ...
        return false;
    }

    if (wcharCount != wcharCount2)
    {
        Win32WStrSprintf(errorWStr,                                     // _Inout_ struct WStr   *destWStr
                                                                        // _In_    const wchar_t *format
                         L"Internal error: vswprintf(NULL, 0, format[%ls], ap):%d != %d:vswprintf(b->arr + lenBeforeResize, 1 + wcharCount:%d, format, ap)",
                         format, wcharCount, wcharCount2, wcharCount);  // _In_    ...
        return false;
    }

    b->len += wcharCount;

    return true;
}

void
Win32WStrBuilderSetLength(_Inout_ struct Win32WStrBuilder *b,
                          _In_    const size_t             len)
{
    StaticWStrBuilderAssertValid(b);  // _In_ const struct Win32WStrBuilder *b

    if (len > b->capacity)
    {
        StaticEnsureCapacity(b,     // _Inout_ struct Win32WStrBuilder *b
                             len);  // _In_    const size_t             minCapacity

        b->arr[len] = L'\0';  // explicit
    }
    // Intentional: AVOID writing to const literal when: .arr = L""
    else if (0 != b->capacity)
    {
        b->arr[len] = L'\0';  // explicit
    }

    b->len = len;
}

void
Win32WStrBuilderCopyWStrData(_Inout_ struct Win32WStr              *destWStr,
                             _In_    const struct Win32WStrBuilder *srcWStrBuilder)
{
    struct Win32WStr srcWStr = {
        .arr = srcWStrBuilder->arr,
        .len = srcWStrBuilder->len,
        .flags = WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC,
    };

    Win32WStrCopyWStrData(destWStr,                    // _Inout_ struct Win32WStr          *destWStr,
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          &srcWStr);                   // _In_    const struct Win32WStr    *srcWStr
}

struct Win32WStr *
Win32WStrBuilderCopyWStr(_In_ const struct Win32WStrBuilder *srcWStrBuilder)
{
    struct Win32WStr srcWStr = {
        .arr = srcWStrBuilder->arr,
        .len = srcWStrBuilder->len,
        .flags = WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC,
    };

    struct Win32WStr *destWStr = Win32WStrCopyWStr(WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_ const enum EWin32WStrFlag  destDataFlag
                                                   &srcWStr);                   // _In_ const struct Win32WStr    *srcWStr
    return destWStr;
}

