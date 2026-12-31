/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_assert.h"
#include "win32_log.h"
#include "win32_stack_trace.h"
#include <assert.h>  // required for assert
#include <stdlib.h>  // required for assert on MinGW

void
Win32Assert(_In_ const bool     assertResult,
            _In_ const char    *filePath,
            _In_ const size_t   lineNum,
            // @EmptyStringAllowed
            _In_ const wchar_t *msg)
{
    assert(NULL != msg);

    if (false == assertResult)
    {
        Win32LogWF2(stderr,                                // _In_ FILE          *fp
                    filePath,                              // _In_ const char    *filePath
                    lineNum,                               // _In_ const size_t   lineNum
                    L"%s:%zu: Assertion failed: %ls\r\n",  // _In_ const wchar_t *format
                    filePath, lineNum, msg);               // _In_ ...

        Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

        abort();
    }
}

static void
StaticWin32AssertFV(_In_ const bool     assertResult,
                    _In_ const char    *filePath,
                    _In_ const size_t   lineNum,
                    // @EmptyStringAllowed
                    _In_ const wchar_t *format,
                    _In_ va_list        ap)
{
    assert(NULL != format);

    if (false == assertResult)
    {
        Win32LogWF2(stderr,                         // _In_ FILE          *fp
                    filePath,                       // _In_ const char    *filePath
                    lineNum,                        // _In_ const size_t   lineNum
                    L"%s:%zu: Assertion failed: ",  // _In_ const wchar_t *format
                    filePath, lineNum);             // _In_ ...

        // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
        va_list ap_copy;
        va_copy(ap_copy, ap);

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vfprintf-vfprintf-l-vfwprintf-vfwprintf-l?view=msvc-170
        vfwprintf(stderr, format, ap_copy);

        va_end(ap_copy);

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fputs-fputws?view=msvc-170
        fputws(L"\r\n", stderr);

        Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/abort?view=msvc-170
        abort();
    }
}

void
Win32AssertF(_In_ const bool     assertResult,
             _In_ const char    *filePath,
             _In_ const size_t   lineNum,
             // @EmptyStringAllowed
             _In_ const wchar_t *format,
             ...)
{
    assert(NULL != format);

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);

    StaticWin32AssertFV(assertResult,  // _In_ const bool     assertResult
                        filePath,      // _In_ const char    *filePath
                        lineNum,       // _In_ const size_t   lineNum
                        format,        // _In_ const wchar_t *format
                        ap);           // _In_ va_list        ap
    va_end(ap);
}

