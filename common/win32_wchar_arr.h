/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WCHAR_ARR
#define H_WIN32_COMMON_WCHAR_ARR

#include "win32.h"

/**
 * This is a convenience function to call {@code wcsncpy_s()} and abort on error.
 *
 * @param destWCharArr
 *        destination string (copy to)
 *
 * @param destWCharArrLenPlusNullChar
 *        count of chars in {@code destWCharArr} plus one for trailing null char
 *        Must be positive.
 *
 * @param srcWCharArr
 *        source string (copy from)
 *
 * @param srcWCharCount
 *        count of chars to copy from {@code srcWCharArr}, not including trailing null char
 */
void
Win32WCharArrCopy(// @EmptyStringAllowed
                  _Out_ wchar_t       *destWCharArr,
                  _In_  const size_t   destWCharArrLenPlusNullChar,
                  // @EmptyStringAllowed
                  _In_  const wchar_t *srcWCharArr,
                  _In_  const size_t   srcWCharCount);

#endif  // H_WIN32_COMMON_WCHAR_ARR

