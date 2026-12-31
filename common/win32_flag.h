/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_FLAG
#define H_WIN32_COMMON_FLAG

#include "win32.h"

bool
Win32FlagHas(_In_ const size_t value,
             _In_ const size_t flag);

void
Win32FlagAssertExactlyOne(_In_ const size_t   value,
                          _In_ const wchar_t *errMsg,
                          _In_ const size_t   flagCount,
                          _In_ const size_t   flag,
                          _In_ ...);

void
Win32FlagAssertNoneOrExactlyOne(_In_ const size_t   value,
                                _In_ const wchar_t *errMsg,
                                _In_ const size_t   flagCount,
                                _In_ const size_t   flag,
                                _In_ ...);

void
Win32FlagAssertNone(_In_ const size_t   value,
                    _In_ const wchar_t *errMsg,
                    _In_ const size_t   flagCount,
                    _In_ const size_t   flag,
                    _In_ ...);

#endif  // H_WIN32_COMMON_FLAG

