/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_wstr.h"
#include "win32_assert.h"
#include "win32_wchar_arr.h"
#include "win32_malloc.h"
#include "win32_log.h"
#include "win32_last_error.h"
#include "win32_hash_map.h"

// extern
const struct Win32WStr WIN32_WSTR_EMPTY = WIN32_WSTR_FROM_CONST_LITERAL(L"");

static inline size_t
StaticGetDataFlag(_In_ const struct Win32WStr* wstr)
{
    WIN32_ASSERT(NULL != wstr);

    const size_t f = wstr->flags & WIN32_WSTR_DATA_MASK;
    return f;
}

static inline size_t
StaticGetStructFlag(_In_ const struct Win32WStr* wstr)
{
    WIN32_ASSERT(NULL != wstr);

    const size_t f = wstr->flags & WIN32_WSTR_STRUCT_MASK;
    return f;
}

void
Win32WStrAssertValid(// @EmptyStringAllowed
                     _In_ const struct Win32WStr *wstr)
{
    WIN32_ASSERT(NULL != wstr);  // _In_ const bool assertResult

    // Intentional: Do not assert about wstr->len because it is unsigned (size_t).
    WIN32_ASSERT(NULL != wstr->arr);  // _In_ const bool assertResult

    WIN32_ASSERTF(L'\0' == wstr->arr[wstr->len],                                      // _In_ const bool     assertResult
                  L"L'\\0' == wstr->arr[len:%zu]:[%lc:%zu]",                          // _In_ const wchar_t *format
                  wstr->len, wstr->arr[wstr->len], (size_t) (wstr->arr[wstr->len]));  // _In_ ...

    const enum EWin32WStrFlag dataFlag   = StaticGetDataFlag(wstr);  // _In_ const struct Win32WStr* wstr
    const enum EWin32WStrFlag structFlag = StaticGetStructFlag(wstr);  // _In_ const struct Win32WStr* wstr

    WIN32_ASSERTF(WIN32_WSTR_DATA_CONST_LITERAL    == dataFlag
                    || WIN32_WSTR_DATA_STACK_ALLOC == dataFlag
                    || WIN32_WSTR_DATA_HEAP_ALLOC  == dataFlag,              // _In_ const bool     assertResult
                  L"WIN32_WSTR_DATA_CONST_LITERAL:%d == dataFlag:%d"
                  L" || WIN32_WSTR_DATA_STACK_ALLOC:%d == dataFlag"
                  L" || WIN32_WSTR_DATA_HEAP_ALLOC:%d == dataFlag",          // _In_ const wchar_t *format
                  WIN32_WSTR_DATA_CONST_LITERAL, dataFlag,                   // _In_ ...
                  WIN32_WSTR_DATA_STACK_ALLOC, WIN32_WSTR_DATA_HEAP_ALLOC);

    WIN32_ASSERTF(WIN32_WSTR_STRUCT_STACK_ALLOC     == structFlag
                    || WIN32_WSTR_STRUCT_HEAP_ALLOC == structFlag,       // _In_ const bool     assertResult
                  L"WIN32_WSTR_STRUCT_STACK_ALLOC:%d == structFlag:%d"
                  L" || WIN32_WSTR_STRUCT_HEAP_ALLOC:%d == structFlag",  // _In_ const wchar_t *format
                  WIN32_WSTR_STRUCT_STACK_ALLOC, structFlag,             // _In_ ...
                  WIN32_WSTR_STRUCT_HEAP_ALLOC);
}

void
Win32WStrFreeDataOrAbort(// @EmptyStringAllowed
                         _Inout_ struct Win32WStr *wstr)
{
    Win32WStrAssertValid(wstr);  // _In_ const struct Win32WStr *wstr

    if (wstr->flags & WIN32_WSTR_DATA_HEAP_ALLOC)
    {
        Win32FreeOrAbort((void **) &(wstr->arr));  // _Inout_ void **lppData
    }

    wstr->arr = L"";
    wstr->len = 0;
    const enum EWin32WStrFlag structFlag = StaticGetStructFlag(wstr);  // _In_ const struct Win32WStr* wstr
    wstr->flags = WIN32_WSTR_DATA_CONST_LITERAL | structFlag;
}

void
Win32WStrFreeOrAbort(// @EmptyStringAllowed
                     _Inout_ struct Win32WStr **wstr)
{
    WIN32_ASSERT(NULL != wstr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != *wstr);  // _In_ const bool assertResult

    Win32WStrFreeDataOrAbort(*wstr);  // _Inout_ struct Win32WStr *wstr

    if ((*wstr)->flags & WIN32_WSTR_STRUCT_HEAP_ALLOC)
    {
        Win32FreeOrAbort((void **) wstr);  // _Inout_ void **lppData
    }
}

static void
StaticAssertDataFlag(_In_ const enum EWin32WStrFlag  dataFlag,
                     _In_ const char                *desc)
{
    WIN32_ASSERTF(dataFlag == WIN32_WSTR_DATA_CONST_LITERAL
                      || dataFlag == WIN32_WSTR_DATA_STACK_ALLOC
                      || dataFlag == WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_ const bool     assertResult
                  L"%s:%d == WIN32_WSTR_DATA_CONST_LITERAL:%d"
                  L" || %s == WIN32_WSTR_DATA_STACK_ALLOC:%d"
                  L" || %s == WIN32_WSTR_DATA_HEAP_ALLOC:%d",     // _In_ const wchar_t *format
                  desc, dataFlag, WIN32_WSTR_DATA_CONST_LITERAL,  // _In_ ...
                  desc, WIN32_WSTR_DATA_STACK_ALLOC,
                  desc, WIN32_WSTR_DATA_HEAP_ALLOC);
}

static void
StaticAssertCopyDataFlags(_In_ const enum EWin32WStrFlag destDataFlag,
                          _In_ const enum EWin32WStrFlag srcDataFlag)
{
    StaticAssertDataFlag(destDataFlag,     // _In_ const enum EWin32WStrFlag  dataFlag
                         "destDataFlag");  // _In_ const char                *desc

    StaticAssertDataFlag(srcDataFlag,     // _In_ const enum EWin32WStrFlag  dataFlag
                         "srcDataFlag");  // _In_ const char                *desc

    WIN32_ASSERTF((srcDataFlag == destDataFlag)
                      || (destDataFlag == WIN32_WSTR_DATA_HEAP_ALLOC),     // _In_ const bool     assertResult
                  L"(srcDataFlag:%d == destDataFlag:%d)"
                  L" || (destDataFlag == WIN32_WSTR_DATA_HEAP_ALLOC:%d)",  // _In_ const wchar_t *format
                  srcDataFlag, destDataFlag, WIN32_WSTR_DATA_HEAP_ALLOC);  // _In_ ...
}

static void
StaticCopyWStrData(_Inout_ struct Win32WStr          *destWStr,
                   _In_    const enum EWin32WStrFlag  destDataFlag,
                   _In_    const enum EWin32WStrFlag  destStructFlag,
                   // @EmptyStringAllowed
                   _In_    const struct Win32WStr    *srcWStr,
                   _In_    const size_t               srcWStrOffset,
                   _In_    const size_t               srcWStrCharCount)
{
    WIN32_ASSERTF(srcWStrOffset + srcWStrCharCount <= srcWStr->len,                 // _In_ const bool     assertResult
                  L"srcWStrOffset:%zu + srcWStrCharCount:%zu <= srcWStr->len:%zu",  // _In_ const wchar_t *format
                  srcWStrOffset, srcWStrCharCount, srcWStr->len);                   // _In_ ...

    if (WIN32_WSTR_DATA_HEAP_ALLOC == destDataFlag)
    {
        destWStr->arr = Win32CAllocOrAbort(1 + srcWStr->len,  // _In_ const size_t numItem
                                           sizeof(wchar_t));  // _In_ const size_t sizeOfEachItem

        Win32WCharArrCopy(destWStr->arr,                 // _Out_ wchar_t       *destWCharArr
                          1 + srcWStr->len,              // _In_  size_t         destWCharArrLenPlusNullChar
                          srcWStr->arr + srcWStrOffset,  // _In_  const wchar_t *srcWCharArr
                          srcWStrCharCount);             // _In_  const size_t   srcWCharCount
    }
    else {
        destWStr->arr = srcWStr->arr;
    }

    destWStr->len   = srcWStr->len;
    destWStr->flags = destDataFlag | destStructFlag;
}

void
Win32WStrCopyWStrData2(_Inout_ struct Win32WStr          *destWStr,
                       _In_    const enum EWin32WStrFlag  destDataFlag,
                       // @EmptyStringAllowed
                       _In_    const struct Win32WStr    *srcWStr,
                       _In_    const size_t               srcWStrOffset,
                       _In_    const size_t               srcWStrCharCount)
{
    Win32WStrAssertValid(destWStr);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(srcWStr);  // _In_ const struct Win32WStr *wstr

    const enum EWin32WStrFlag srcDataFlag = StaticGetDataFlag(srcWStr);  // _In_ const struct Win32WStr* wstr

    StaticAssertCopyDataFlags(destDataFlag,  // _In_ const enum EWin32WStrFlag destDataFlag
                              srcDataFlag);  // _In_ const enum EWin32WStrFlag srcDataFlag

    Win32WStrFreeDataOrAbort(destWStr);  // _Inout_ struct Win32WStr *wstr

    const enum EWin32WStrFlag destStructFlag = StaticGetStructFlag(destWStr);  // _In_ const struct Win32WStr* wstr

    StaticCopyWStrData(destWStr,           // _Inout_ struct Win32WStr          *destWStr
                       destDataFlag,       // _In_    const enum EWin32WStrFlag  destDataFlag
                       destStructFlag,     // _In_    const enum EWin32WStrFlag  destStructFlag
                       srcWStr,            // _In_    const struct Win32WStr    *srcWStr
                       srcWStrOffset,      // _In_    const size_t               srcWStrOffset
                       srcWStrCharCount);  // _In_    const size_t               srcWStrWCharCount
}

void
Win32WStrCopyWStrData(_Inout_ struct Win32WStr          *destWStr,
                      _In_    const enum EWin32WStrFlag  destDataFlag,
                      // @EmptyStringAllowed
                      _In_    const struct Win32WStr    *srcWStr)
{
    Win32WStrCopyWStrData2(destWStr,       // _Inout_ struct Win32WStr          *destWStr
                           destDataFlag,   // _In_    const enum EWin32WStrFlag  destDataFlag
                           srcWStr,        // _In_    const struct Win32WStr    *srcWStr
                           0,              // _In_    const size_t               srcWStrOffset
                           srcWStr->len);  // _In_    const size_t               srcWStrCharCount
}

struct Win32WStr *
Win32WStrCopyWStr(_In_ const enum EWin32WStrFlag  destDataFlag,
                  _In_ const struct Win32WStr    *srcWStr)
{
    struct Win32WStr *destWStr =
        Win32WStrCopyWStr2(destDataFlag,   // _In_ const enum EWin32WStrFlag  destDataFlag,
                           srcWStr,        // _In_ const struct Win32WStr    *srcWStr,
                           0,              // _In_ const size_t               srcWStrOffset,
                           srcWStr->len);  // _In_ const size_t               srcWStrCharCount)
    return destWStr;
}

struct Win32WStr *
Win32WStrCopyWStr2(_In_ const enum EWin32WStrFlag  destDataFlag,
                   _In_ const struct Win32WStr    *srcWStr,
                   _In_ const size_t               srcWStrOffset,
                   _In_ const size_t               srcWStrCharCount)
{
    Win32WStrAssertValid(srcWStr);  // _In_ const struct Win32WStr *wstr

    const enum EWin32WStrFlag srcDataFlag = StaticGetDataFlag(srcWStr);  // _In_ const struct Win32WStr* wstr

    StaticAssertCopyDataFlags(destDataFlag,  // _In_ const enum EWin32WStrFlag destDataFlag
                              srcDataFlag);  // _In_ const enum EWin32WStrFlag srcDataFlag

    struct Win32WStr *destWStr = Win32CAllocOrAbort(1,                          // _In_ const size_t numItem
                                                    sizeof(struct Win32WStr));  // _In_ const size_t sizeOfEachItem

    StaticCopyWStrData(destWStr,                      // _Inout_ struct Win32WStr          *destWStr
                       destDataFlag,                  // _In_    const enum EWin32WStrFlag  destDataFlag
                       WIN32_WSTR_STRUCT_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destStructFlag
                       srcWStr,                       // _In_    const struct Win32WStr    *srcWStr
                       srcWStrOffset,                 // _In_    const size_t               srcWStrOffset
                       srcWStrCharCount);             // _In_    const size_t               srcWStrWCharCount
    return destWStr;
}

static int
StaticCmp(// @EmptyStringAllowed
          _In_ const struct Win32WStr *wstr1,
          // @EmptyStringAllowed
          _In_ const struct Win32WStr *wstr2,
          _In_ int (*const cmpFunc)(const wchar_t *, const wchar_t *))
{
    Win32WStrAssertValid(wstr1);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(wstr2);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(wcscmp == cmpFunc || _wcsicmp == cmpFunc);  // _In_ const bool assertResult

    // local var scope
    {
        // Captain Obvious says:
        // If wstr1->len < wstr2->len, cmp will be negative.
        // If wstr1->len > wstr2->len, cmp will be positive.
        // Else, cmp will be zero.
        const size_t cmp = wstr1->len - wstr2->len;
        if (0 != cmp)
        {
            return cmp;
        }
    }

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strcmp-wcscmp-mbscmp?view=msvc-170
    const int cmp = cmpFunc(wstr1->arr,   // const wchar_t *string1
                            wstr2->arr);  // const wchar_t *string2
    return cmp;
}

int
Win32WStrCmp(// @EmptyStringAllowed
             _In_ const struct Win32WStr *wstr1,
             // @EmptyStringAllowed
             _In_ const struct Win32WStr *wstr2)
{
    const int cmp = StaticCmp(wstr1,    // _In_ const struct Win32WStr *wstr1
                              wstr2,    // _In_ const struct Win32WStr *wstr2
                              wcscmp);  // _In_ const int (*cmpFunc)(const wchar_t *, const wchar_t *))
    return cmp;
}

int
Win32WStrCmpCaseInsensitive(// @EmptyStringAllowed
                            _In_ const struct Win32WStr *wstr1,
                            // @EmptyStringAllowed
                            _In_ const struct Win32WStr *wstr2)
{
    const int cmp = StaticCmp(wstr1,      // _In_ const struct Win32WStr *wstr1
                              wstr2,      // _In_ const struct Win32WStr *wstr2
                              _wcsicmp);  // _In_ const int (*cmpFunc)(const wchar_t *, const wchar_t *))
    return cmp;
}

enum EWin32WStrTrimFlag
{
    /** Trim from index zero */
    WIN32_WSTR_TRIM_LEFT  = 1,
    /** Trim from the last index */
    WIN32_WSTR_TRIM_RIGHT = 2,
};

/**
 * The return type {@code int} instead of {@code bool} to allow basic POSIX functions to be passed,
 * e.g., {@link iswspace()}.
 *
 * @return {@code true} (or non-zero) if {@code ch} matches the predicate
 */
typedef int
(*StaticWCharPredicateFunc)(_In_ const wchar_t ch);

/**
 * Trim chars from begin (left) or end (right) of a wide C-string.
 *
 * @param wstr
 *        wide C-string from which to trim chars
 *
 * @param eWStrTrimFlags
 *        one or both sides of {@code wstr} to trim -- {@code WIN32_WSTR_TRIM_BEGIN} and/or {@code WIN32_WSTR_TRIM_END}
 *
 * @param wstrWCharPredicateFunc
 *        tests if each {@code wchar_t} of {@code wstr} shall be trimmed.
 *        Ex: {@link iswspace()}
 *
 * @see Win32WStrTrimSpace()
 */
static void
StaticWStrTrim(// @EmptyStringAllowed
               _Inout_ struct Win32WStr               *wstr,
               _In_    const enum EWin32WStrTrimFlag   eWStrTrimFlags,
               _In_    const StaticWCharPredicateFunc  wstrWCharPredicateFunc)
{
    Win32WStrAssertValid(wstr);  // _In_ const struct Win32WStr *wstr

    WIN32_ASSERTF(WIN32_WSTR_TRIM_LEFT == eWStrTrimFlags
                      || WIN32_WSTR_TRIM_RIGHT == eWStrTrimFlags
                      || (WIN32_WSTR_TRIM_LEFT | WIN32_WSTR_TRIM_RIGHT) == eWStrTrimFlags,  // _In_ const bool     assertResult
                                                                                            // _In_ const wchar_t *format
                  L"WIN32_WSTR_TRIM_LEFT:%d == eWStrTrimFlags:%d || WIN32_WSTR_TRIM_RIGHT:%d == eWStrTrimFlags || (WIN32_WSTR_TRIM_LEFT | WIN32_WSTR_TRIM_RIGHT) == eWStrTrimFlags",
                                                                                            // _In_ ...
                  WIN32_WSTR_TRIM_LEFT, eWStrTrimFlags, WIN32_WSTR_TRIM_RIGHT, WIN32_WSTR_TRIM_LEFT | WIN32_WSTR_TRIM_RIGHT);

    WIN32_ASSERT(NULL != wstrWCharPredicateFunc);  // _In_ const bool assertResult

    if (0 == wstr->len)
    {
        return;
    }

    // Iterate forward to count leading whitespace chars
    size_t leadingCount = 0;
    if (0 != (eWStrTrimFlags & WIN32_WSTR_TRIM_LEFT))
    {
        for (size_t i = 0; i < wstr->len; ++i)
        {
            const wchar_t ch = wstr->arr[i];
            if (false == wstrWCharPredicateFunc(ch))
            {
                break;
            }
            ++leadingCount;
        }
    }

    // If trim all wchars, then free 'wstr'.
    if (wstr->len == leadingCount)
    {
        Win32WStrFreeDataOrAbort(wstr);  // _Inout_ struct Win32WStr *wstr
        return;
    }

    // Iterate backward to count trailing whitespace chars
    size_t trailingCount = 0;
    if (0 != (eWStrTrimFlags & WIN32_WSTR_TRIM_RIGHT))
    {
        // Note: Reverse iteration is tricky with unsigned values in C!  Example: 0U - 1U == SIZE_MAX
        for (size_t i = wstr->len - 1; i < wstr->len; --i)
        {
            const wchar_t ch = wstr->arr[i];
            if (false == wstrWCharPredicateFunc(ch))
            {
                break;
            }
            ++trailingCount;
        }
    }

    // This if..then block probably isn't necessary, but leave for clarity.
    // If trim all wchars, then free 'wstr'.
    if (wstr->len == trailingCount)
    {
        Win32WStrFreeDataOrAbort(wstr);  // _Inout_ struct Win32WStr *wstr
        return;
    }

    if (0 == leadingCount && 0 == trailingCount)
    {
        return;
    }

    const size_t trimmedLen = wstr->len - leadingCount - trailingCount;

    wchar_t *wcharArr = Win32CAllocOrAbort(1 + trimmedLen,    // _In_ const size_t numItem
                                           sizeof(wchar_t));  // _In_ const size_t sizeOfEachItem

    Win32WCharArrCopy(wcharArr,                  // _Out_ wchar_t       *destWCharArr
                      1 + trimmedLen,            // _In_  size_t         destWCharArrLenPlusNullChar
                      wstr->arr + leadingCount,  // _In_  const wchar_t *srcWCharArr
                      trimmedLen);               // _In_  const size_t   srcWCharCount

    Win32WStrFreeDataOrAbort(wstr);  // _Inout_ struct Win32WStr *wstr

    wstr->arr   = wcharArr;
    wstr->len   = trimmedLen;
    wstr->flags = WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_HEAP_ALLOC;
}

void
Win32WStrTrimSpace(// @EmptyStringAllowed
                   _Inout_ struct Win32WStr *wstr)
{
    StaticWStrTrim(wstr,                                          // _Inout_ struct Win32WStr               *wstr
                   WIN32_WSTR_TRIM_LEFT | WIN32_WSTR_TRIM_RIGHT,  // _In_    const enum EWin32WStrTrimFlag   eWStrTrimFlags
                   &iswspace);                                    // _In_    const StaticWCharPredicateFunc  wstrWCharPredicateFunc
}
/*
static void
StaticReplaceLessEqual(_Inout_ struct Win32WStr       *haystackWStr,
                       _In_    const struct Win32WStr *needleWStr,
                       _In_    const struct Win32WStr *replaceWStr)
{
    const size_t diff = needleWStr->len - replaceWStr->len;
    for (size_t i = 0; i < haystackWStr->len; ++i)
    {
        const wchar_t *nullable = wcsstr(haystackWStr->arr + i,  // const wchar_t *str,
                                         needleWStr->arr);       // const wchar_t *strSearch
        if (NULL != nullable)
        {
            if (diff > 0)
            {
                
            }
            if (replaceWStr->len < needleWStr->len)
            {
                memmove(haystackWStr.arr,
                        
            }
        }
    }
}

static void
StaticReplaceGreater(_Inout_ struct Win32WStr       *haystackWStr,
                     _In_    const struct Win32WStr *needleWStr,
                     _In_    const struct Win32WStr *replaceWStr)
{
}

// Replace: \r\n -> \n, \r -> \n
void
Win32WStrReplace(// @EmptyStringAllowed
                 _Inout_ struct Win32WStr       *haystackWStr,
                 _In_    const struct Win32WStr *needleWStr,
                 _In_    const struct Win32WStr *replaceWStr)
{
    Win32WStrAssertValid(haystackWStr);  // _In_ const struct Win32WStr *wstr

    if (0 == haystackWStr->len)
    {
        return;
    }

    Win32WStrAssertValid(needleWStr);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(replaceWStr);  // _In_ const struct Win32WStr *wstr

    if (replaceWStr->len <= needleWStr->len)
    {
        StaticReplaceLessEqual(haystackWStr,  // _Inout_ struct Win32WStr       *haystackWStr
                               needleWStr,    // _In_    const struct Win32WStr *needleWStr
                               replaceWStr);  // _In_    const struct Win32WStr *replaceWStr
    }
    else {
        StaticReplaceGreater(haystackWStr,  // _Inout_ struct Win32WStr       *haystackWStr
                             needleWStr,    // _In_    const struct Win32WStr *needleWStr
                             replaceWStr);  // _In_    const struct Win32WStr *replaceWStr
    }
        

}
*/
static void
StaticWStrCopyWCharArr0(_Inout_ struct Win32WStr *destWStr,
                        _In_    const wchar_t    *srcWCharArr,
                        _In_    const size_t      srcWCharCount)
{
    Win32WStrFreeDataOrAbort(destWStr);  // _Inout_ struct Win32WStr *wstr
    WIN32_ASSERT(NULL != srcWCharArr);  // _In_ const bool assertResult

    if (0 == srcWCharCount)
    {
        return;
    }

    destWStr->len   = srcWCharCount;

    destWStr->arr   = Win32CAllocOrAbort(1 + srcWCharCount,  // _In_ const size_t numItem
                                         sizeof(wchar_t));   // _In_ const size_t sizeOfEachItem

    destWStr->flags = WIN32_WSTR_DATA_HEAP_ALLOC | StaticGetStructFlag(destWStr);  // _In_ const struct Win32WStr* wstr

    Win32WCharArrCopy(destWStr->arr,       // _Out_ wchar_t       *destWCharArr
                      1 + srcWCharCount,   // _In_  size_t         destWCharArrLenPlusNullChar
                      srcWCharArr,         // _In_  const wchar_t *srcWCharArr
                      srcWCharCount);      // _In_  const size_t   srcWCharCount
}

void
Win32WStrCopyWCharArr(_Inout_ struct Win32WStr *destWStr,
                      // @EmptyStringAllowed
                      _In_    const wchar_t    *srcWCharArr,
                      _In_    const size_t      srcWCharCount)
{
    StaticWStrCopyWCharArr0(destWStr,        // _Inout_ struct WStr   *destWStr
                            srcWCharArr,     // _In_    const wchar_t *srcWCharArr
                            srcWCharCount);  // _In_    const size_t   srcWCharCount
}

bool
Win32WStrTrySprintf(_Inout_ struct Win32WStr *destWStr,
                    _Inout_ struct Win32WStr *errorWStr,
                    // @EmptyStringAllowed
                    _In_    const wchar_t    *format,
                    _In_    ...)
{
    va_list ap;
    va_start(ap, format);

    const bool result = Win32WStrTrySprintfV(destWStr,   // _Inout_ struct Win32WStr *destWStr
                                             errorWStr,  // _Inout_ struct Win32WStr *errorWStr
                                             format,     // _In_    const wchar_t    *format
                                             ap);        // _In_    va_list           ap
    va_end(ap);

    return result;
}

void
Win32WStrSprintf(_Inout_ struct Win32WStr *destWStr,
                 // @EmptyStringAllowed
                 _In_    const wchar_t    *format,
                 _In_    ...)
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    va_list ap;
    va_start(ap, format);

    const bool result = Win32WStrTrySprintfV(destWStr,    // _Inout_ struct Win32WStr *destWStr
                                             &errorWStr,  // _Inout_ struct Win32WStr *errorWStr
                                             format,      // _In_    const wchar_t    *format
                                             ap);         // _In_    va_list           ap
    va_end(ap);

    if (false == result)
    {
        WIN32_ASSERTF(true == result,  // _In_ const bool     assertResult
                      L"%ls",          // _In_ const wchar_t *format
                      errorWStr.arr);  // _In_ ...
    }
}

bool
Win32WStrTrySprintfV(_Inout_ struct Win32WStr *destWStr,
                     _Inout_ struct Win32WStr *errorWStr,
                     // @EmptyStringAllowed
                     _In_    const wchar_t    *format,
                     _In_    va_list           ap)
{
    Win32WStrFreeDataOrAbort(destWStr);  // _Inout_ struct Win32WStr *wstr
    WIN32_ASSERT(NULL != errorWStr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != format);  // _In_ const bool assertResult

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-172
    va_list ap_copy;
    va_copy(ap_copy, ap);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    // Ref: https://en.cppreference.com/w/c/io/vfwprintf
    // "Writes the results to a wide string buffer. At most bufsz-1 wide characters are written followed by null wide character.
    //  The resulting wide character string will be terminated with a null wide character, unless bufsz is zero."
    // "The number of wide characters written if successful or negative value if an error occurred.
    //  If the resulting string gets truncated due to bufsz limit, function returns the total number of characters
    //  (not including the terminating null wide character) which would have been written, if the limit were not imposed."
    const int wcharCount = vswprintf(NULL,      // wchar_t       *buffer
                                     0,         // size_t         bufsz
                                     format,    // const wchar_t *format
                                     ap_copy);  // va_list        vlist
    va_end(ap_copy);

    if (wcharCount < 0)
    {
        Win32WStrSprintf(errorWStr,                                                          // _Inout_ struct WStr   *destWStr
                         L"Internal error: %d == vswprintf(NULL, 0, format[%ls], ap_copy)",  // _In_    const wchar_t *format
                         wcharCount, format);                                                // _In_    ...
        return false;
    }

    destWStr->len  = wcharCount;

    destWStr->arr  = Win32CAllocOrAbort(1 + wcharCount,    // _In_ const size_t numItem
                                        sizeof(wchar_t));  // _In_ const size_t sizeOfEachItem

    destWStr->flags = WIN32_WSTR_DATA_HEAP_ALLOC | StaticGetStructFlag(destWStr);  // _In_ const struct Win32WStr* wstr

    va_copy(ap_copy, ap);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    const int wcharCount2 = vswprintf(destWStr->arr,   // wchar_t       *buffer
                                      1 + wcharCount,  // size_t         bufsz (includes terminating null wchar_t)
                                      format,          // const wchar_t *format
                                      ap_copy);        // va_list        vlist
    va_end(ap_copy);

    if (wcharCount2 < 0)
    {
        Win32WStrSprintf(errorWStr,                         // _Inout_ struct WStr   *destWStr
                                                            // _In_    const wchar_t *format
                         L"Internal error: %d == vswprintf(destWStr->wcharArr, 1 + wcharCount:%d, format[%ls], ap_copy)",
                         wcharCount2, wcharCount, format);  // _In_    ...
        return false;
    }

    if (wcharCount != wcharCount2)
    {
        Win32WStrSprintf(errorWStr,                                     // _Inout_ struct WStr   *destWStr
                                                                        // _In_    const wchar_t *format
                         L"Internal error: vswprintf(NULL, 0, format[%ls], ap):%d != %d:vswprintf(destWStr->wcharArr, 1 + wcharCount:%d, format, ap_copy)",
                         format, wcharCount, wcharCount2, wcharCount);  // _In_    ...
        return false;
    }

    return true;
}

void
Win32WStrSprintfV(_Inout_ struct Win32WStr *destWStr,
                  // @EmptyStringAllowed
                  _In_    const wchar_t    *format,
                  _In_    va_list           ap)
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    const bool result = Win32WStrTrySprintfV(destWStr,    // _Inout_ struct Win32WStr *destWStr
                                             &errorWStr,  // _Inout_ struct Win32WStr *errorWStr
                                             format,      // _In_    const wchar_t    *format
                                             ap);         // _In_    va_list           ap
    if (false == result)
    {
        WIN32_ASSERTF(true == result,  // _In_ const bool     assertResult
                      L"%ls",          // _In_ const wchar_t *format
                      errorWStr.arr);  // _In_ ...
    }
}

/**
 * Function signature matches {@link Win32HashMapKeyHashFunc}.
 */
size_t
Win32WStrHashMapKeyHash(_In_ const void *key)
{
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult

    const struct Win32WStr *wstr = key;
    const size_t x = Win32HashMapKeyBytesHash(wstr->arr,       // _In_ const void   *key
                                              // Plus one (+1) to include final trailing NULL char.
                                              1 + wstr->len);  // _In_ const size_t  sizeofKey
    return x;
}

/**
 * Function signature matches {@link Win32HashMapKeyIsEqualFunc}.
 */
bool
Win32WStrHashMapKeyIsEqual(_In_ const void *key1,
                           _In_ const void *key2)
{
    WIN32_ASSERT(NULL != key1);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != key2);  // _In_ const bool assertResult

    const struct Win32WStr *wstr1 = key1;
    const struct Win32WStr *wstr2 = key2;

    const int cmp = Win32WStrCmp(wstr1,   // _In_ const struct Win32WStr *wstr1
                                 wstr2);  // _In_ const struct Win32WStr *wstr2
    const bool b = (0 == cmp);
    return b;
}

/**
 * Function signature matches {@link Win32HashMapKeyOrValueCopyFunc}.
 */
void *
Win32WStrHashMapKeyOrValueCopy(_In_ const void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    const struct Win32WStr *srcWStr = keyOrValue;

    struct Win32WStr *destWStr = Win32WStrCopyWStr(WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_ const enum EWin32WStrFlag  destDataFlag
                                                   srcWStr);                    // _In_ const struct Win32WStr    *srcWStr
    return destWStr;
}

/**
 * Function signature matches {@link Win32HashMapKeyOrValueFunc}.
 */
void
Win32WStrHashMapKeyOrValueFreeOrAbort(_In_ void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    struct Win32WStr *wstr = keyOrValue;

    Win32WStrFreeOrAbort(&wstr);  // _Inout_ struct Win32WStr **wstr
}

