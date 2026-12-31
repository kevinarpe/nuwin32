/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_JSON
#define H_WIN32_COMMON_JSON

#include "win32.h"
#include "win32_json_value.h"
#include "win32_wstr.h"

struct Win32JsonError
{
    /** Human-readable error message */
    struct Win32WStr wstr;
    /**
     * Valid range: Zero to {@code wstr->len} (inclusive).
     * If end-of-input is unexpectedly encountered, this value will be {@code wstr->len}.
     */
    size_t           charIndex;
    size_t           lineNum;
    size_t           columnNum;
};

extern const struct Win32JsonError WIN32_JSON_ERROR_EMPTY;  /* =
    {
        .wstr      = WIN32_WSTR_EMPTY,
        .charIndex = 0,
        .lineNum   = 0,
        .columnNum = 0,
    }; */

void
Win32JsonErrorFreeOrAbort(_Inout_ struct Win32JsonError *error);

bool
Win32JsonTryParseText(_In_  const struct Win32WStr *inputWStr,
                      _Out_ struct Win32JsonValue  *rootValue,
                      _Out_ struct Win32JsonError  *error);

/**
 * Translate a single JSON value into a human-readable string.
 * This can be called directly from a debugger, e.g., GDB,
 * but will leak the returned memory.
 */
wchar_t *
Win32JsonDebugValueToWCharArr(_In_ const struct Win32JsonValue *value);

#endif  // H_WIN32_COMMON_JSON

