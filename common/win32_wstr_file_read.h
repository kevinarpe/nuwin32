/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WSTR_FILE_READ
#define H_WIN32_COMMON_WSTR_FILE_READ

#include "win32.h"
#include "win32_wstr.h"

/**
 * Reads the full contents of a text file, and converts from a specific code page to wide chars.
 * UTF-8 byte order mark (BOM) is supported (skipped), but other BOMs are not supported.
 *
 * @param filePathWStr
 *        file path to read
 *
 * @param win32CodePage
 *        Win32 code page of input text, e.g., {@link CP_UTF8}
 *
 * @param destWStr
 *        upon success, holds the full contents of input text file.
 *        If the input text file is empty, this wide string will be empty.
 *
 * @param errorWStr
 *        upon failure, holds the human-readable error message
 *
 * @return {@code true} upon success, else {@code false}
 */
bool
Win32WStrFileReadTry(_In_  const struct Win32WStr *filePathWStr,
                     _In_  const UINT              win32CodePage,
                     _Out_ struct Win32WStr       *destWStr,
                     _Out_ struct Win32WStr       *errorWStr);

#endif  // H_WIN32_COMMON_WSTR_FILE_READ

