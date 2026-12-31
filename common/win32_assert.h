/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_ASSERT
#define H_WIN32_COMMON_ASSERT

#include "win32.h"

// TODO: Should we add __FILE__, __LINE__, and __func__
// to create an output like: Assertion failed: 1 == tokenArr.len, file win32_json_test.c, line 53

// Ref: https://git.musl-libc.org/cgit/musl/tree/include/assert.h
#define WIN32_ASSERT(boolAssertResult) \
    Win32Assert((boolAssertResult), __FILE__, __LINE__, L## #boolAssertResult)

#define WIN32_ASSERTF(boolAssertResult, format, ...) \
    Win32AssertF((boolAssertResult), __FILE__, __LINE__, format, __VA_ARGS__)

/**
 * If {@code assertResult} is {@code false}, then log message via {@link Win32LogWF()}
 * to {@link stderr} and call {@link abort()}.
 * Sample log message: L"Assert failed: a > b\r\n"
 *
 * @param assertResult
 *        boolean condition to assert is true
 *        Ex: assume 'a' and 'b' are ints: {@code a > b}
 *
 * @param msg
 *        message to log when assert fails; may be empty; excludes trailing newline
 *        Ex: {@code L"a > b"}
 */
void
Win32Assert(_In_ const bool     assertResult,
            _In_ const char    *filePath,
            _In_ const size_t   lineNum,
            // @EmptyStringAllowed
            _In_ const wchar_t *msg);

/**
 * If {@code assertResult} is {@code false}, then log message via {@link Win32LogWF()}
 * to {@link stderr} and call {@link abort()}.
 * Sample log message: L"Assert failed: a:87 > b:42\r\n"
 *
 * @param assertResult
 *        boolean condition to assert is true
 *        Ex: assume 'a' and 'b' are ints: {@code a > b}
 *
 * @param format
 *        message format string (excluding trailing newline) to log when assert fails
 *        Ex: {@code L"a:%d > b:%d"}
 *
 * @param ...
 *        zero or more arguments for {@code format}
 *        Ex: {@code 87, 42}
 */
void
Win32AssertF(_In_ const bool     assertResult,
             _In_ const char    *filePath,
             _In_ const size_t   lineNum,
             // @EmptyStringAllowed
             _In_ const wchar_t *format,
             _In_ ...);
//        __attribute__((__format__(__wprintf__, 4, 5)));
    /*__attribute__ ((__format__ (__wprintf__, 4, 5)))*/;

#endif  // H_WIN32_COMMON_ASSERT

