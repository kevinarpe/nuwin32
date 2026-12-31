/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WSTR_BUILDER
#define H_WIN32_COMMON_WSTR_BUILDER

#include "win32.h"
#include "win32_wstr.h"

struct Win32WStrBuilder
{
    /**
     * This is a wide C-string that is always null-terminated and never {@code NULL}.
     */
    wchar_t *arr;
    /**
     * Count of used chars in {@link #arr}, excluding trailing null char.  Can be zero.  Always equal to: {@code wcslen(arr)}.
     * Ex: {@code L"abc"} has len 3.
     * Ex: {@code L""   } has len 0.
     */
    size_t   len;
    /**
     * Count of all chars (used and unused) in {@link #arr}, excluding trailing null char.  Can be zero.
     */
    size_t   capacity;
};

extern const struct Win32WStrBuilder WIN32_WSTR_BUILDER_EMPTY;  /* =
    {
        .arr      = L"",
        .len      = 0,
        .capacity = 0,
    }; */

/*
void
Win32WStrBuilderAssertValid(// @EmptyContainerAllowed
                            _In_ const struct Win32WStrBuilder *b);
*/
void
Win32WStrBuilderFreeDataOrAbort(// @EmptyContainerAllowed
                                _Inout_ struct Win32WStrBuilder *b);
/*
void
Win32WStrBuilderNewWithCapacity(_Inout_ struct Win32WStrBuilder *b,
                                _In_    const size_t             capacity);
*/
/*
void
Win32WStrBuilderNew(_Inout_ struct Win32WStrBuilder *b);

void
Win32WStrBuilderNewFromWStr(_Inout_ struct Win32WStrBuilder *b,
                            _In_    const struct Win32WStr  *wstr);
*/
void
Win32WStrBuilderAppendWChar(_Inout_ struct Win32WStrBuilder *b,
                            _In_    const wchar_t            ch);

void
Win32WStrBuilderAppendWStr(_Inout_ struct Win32WStrBuilder *b,
                           // @EmptyStringAllowed
                           _In_    const struct Win32WStr  *wstr);

void
Win32WStrBuilderAppendSprintfOrAbort(_Inout_ struct Win32WStrBuilder *b,
                                     // @EmptyStringAllowed
                                     _In_    const wchar_t *format,
                                     _In_    ...);

bool
Win32WStrBuilderAppendTrySprintf(_Inout_ struct Win32WStrBuilder *b,
                                 _Inout_ struct Win32WStr        *errorWStr,
                                 // @EmptyStringAllowed
                                 _In_    const wchar_t           *format,
                                 _In_    ...);

bool
Win32WStrBuilderAppendTrySprintfV(_Inout_ struct Win32WStrBuilder *b,
                                  _Inout_ struct Win32WStr        *errorWStr,
                                  // @EmptyStringAllowed
                                  _In_    const wchar_t           *format,
                                  _In_    va_list                  ap);

void
Win32WStrBuilderSetLength(_Inout_ struct Win32WStrBuilder *b,
                          _In_    const size_t             len);

void
Win32WStrBuilderCopyWStrData(_Inout_ struct Win32WStr              *destWStr,
                             _In_    const struct Win32WStrBuilder *srcWStrBuilder);

struct Win32WStr *
Win32WStrBuilderCopyWStr(_In_ const struct Win32WStrBuilder *srcWStrBuilder);

#endif  // #ifndef H_WIN32_COMMON_WSTR_BUILDER

