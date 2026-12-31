/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_wstr_split.h"
#include <stdio.h>
#include "win32_assert.h"

// extern
const size_t WIN32_WSTR_SPLIT_MIN_TOKEN_COUNT           = 1ULL;
// extern
const size_t WIN32_WSTR_SPLIT_UNLIMITED_MAX_TOKEN_COUNT = ULLONG_MAX;

// extern
const struct Win32WStrSplitOptions WIN32_WSTR_SPLIT_OPTIONS_DEFAULT =
    {
        .minTokenCount           = WIN32_WSTR_SPLIT_MIN_TOKEN_COUNT,
        .maxTokenCount           = WIN32_WSTR_SPLIT_UNLIMITED_MAX_TOKEN_COUNT,
        .nullableWStrConsumeFunc = NULL,
        .discardEmptyTokens      = false,
    };

static bool
StaticWStrSplitTry(_In_    const struct Win32WStr             *wstrText,
                   _In_    const struct Win32WStr             *wstrDelim,
                   _In_    const struct Win32WStrSplitOptions *options,
                   _In_    const bool                          discardFinalEmptyToken,
                   _Inout_ struct Win32WStrArr                *tokenWStrArr,
                   _Inout_ struct Win32WStr                   *errorWStr)
{
    Win32WStrAssertValid(wstrText);
    Win32WStrAssertValid(wstrDelim);
    // Do not allow empty delim
    WIN32_ASSERT(0 != wstrDelim->len);
    WIN32_ASSERT(NULL != options);

    WIN32_ASSERTF(options->minTokenCount >= 1,         // _In_ const bool     assertResult
                  L"options->minTokenCount:%zu >= 1",  // _In_ const wchar_t *format
                  options->minTokenCount);             // _In_ ...

    WIN32_ASSERTF(options->maxTokenCount >= 1,         // _In_ const bool     assertResult
                  L"options->maxTokenCount:%zu >= 1",  // _In_ const wchar_t *format
                  options->maxTokenCount);             // _In_ ...

    WIN32_ASSERTF(options->minTokenCount <= options->maxTokenCount,           // _In_ const bool     assertResult
                  L"options->minTokenCount:%d <= options->maxTokenCount:%d",  // _In_ const wchar_t *format
                  options->minTokenCount, options->maxTokenCount);            // _In_ ...

    Win32WStrArrFreeDataOrAbort(tokenWStrArr);  // _Inout_ struct WStrArr *wstrArr

    const wchar_t *wcharArrIter = wstrText->arr;
    // Note: Unsigned overflow is defined behaviour in C.  The first iteration will be: -1 -> 0.
    size_t tokenIndex = -1;

    while (true)
    {
        ++tokenIndex;  // First iteration: -1 -> 0

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strstr-wcsstr-mbsstr-mbsstr-l?view=msvc-170
        // @Nullable
        const wchar_t *nullableNextDelim = wcsstr(wcharArrIter,     // const wchar_t *str
                                                  wstrDelim->arr);  // const wchar_t *strSearch

        const wchar_t *nextDelim = (NULL == nullableNextDelim || 1 + tokenIndex == options->maxTokenCount)
            ? (wstrText->arr + wstrText->len) : nullableNextDelim;

        const ptrdiff_t tokenLen = nextDelim - wcharArrIter;
        // Note: Empty token is allowed, e.g., L"".
        WIN32_ASSERTF(tokenLen >= 0,         // _In_ const bool     assertResult
                      L"tokenLen:%td >= 0",  // _In_ const wchar_t *format
                      tokenLen);             // _In_ ...

        struct Win32WStr tokenWStr = WIN32_WSTR_EMPTY;
        Win32WStrCopyWCharArr(&tokenWStr,    // _Inout_ struct WStr   *destWStr
                              wcharArrIter,  // _In_    const wchar_t *srcWCharArr
                              tokenLen);     // _In_    const size_t   srcWCharCount

        if (NULL != options->nullableWStrConsumeFunc)
        {
            (options->nullableWStrConsumeFunc)(&tokenWStr);
        }

        if (false == (options->discardEmptyTokens && 0 == tokenWStr.len))
        {
            Win32WStrArrAppend(tokenWStrArr,  // _Inout_ struct Win32WStrArr    *wstrArr
                               &tokenWStr);   // _In_    const struct Win32WStr *wstr
        }

        if (NULL == nullableNextDelim || 1 + tokenIndex == options->maxTokenCount)
        {
            break;
        }

        wcharArrIter = nextDelim + wstrDelim->len;

        // This condition only applies if at least one delimiter is found.
        // Why?  Both "abc" and "abc\n" will split as: ["abc"]
        // And: "\n" will split as [""]
        // And: "" will also split as [""]
        if (L'\0' == *wcharArrIter && true == discardFinalEmptyToken)
        {
            break;
        }
    }

    if (1 + tokenIndex < options->minTokenCount)
    {
        Win32WStrArrFreeDataOrAbort(tokenWStrArr);  // _Inout_ struct WStrArr *wstrArr

        Win32WStrSprintf(errorWStr,                                                           // _Inout_ struct WStr   *destWStr
                                                                                              // _In_    const wchar_t *format
                         L"ERROR: Failed to split [%ls] with delim [%ls]: 1 + tokenIndex:%zu < options->minTokenCount:%zu",
                         wstrText->arr, wstrDelim->arr, tokenIndex, options->minTokenCount);  // _In_    ...
        return false;
    }

    return true;
}

bool
Win32WStrSplitTry(// @EmptyStringAllowed
                  _In_    const struct Win32WStr             *wstrText,
                  _In_    const struct Win32WStr             *wstrDelim,
                  _In_    const struct Win32WStrSplitOptions *options,
                  _Inout_ struct Win32WStrArr                *tokenWStrArr,
                  _Out_   struct Win32WStr                   *errorWStr)
{
    const bool discardFinalEmptyToken = false;

    const bool result =
        StaticWStrSplitTry(wstrText,                // _In_    const struct Win32WStr             *wstrText
                           wstrDelim,               // _In_    const struct Win32WStr             *wstrDelim
                           options,                 // _In_    const struct Win32WStrSplitOptions *options
                           discardFinalEmptyToken,  // _In_    const bool                          discardFinalEmptyToken
                           tokenWStrArr,            // _Inout_ struct Win32WStrArr                *tokenWStrArr
                           errorWStr);              // _Out_   struct WStr                        *errorWStr
    return result;
}

