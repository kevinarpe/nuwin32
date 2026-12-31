/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_flag.h"
#include "win32_assert.h"

bool
Win32FlagHas(_In_ const size_t value,
             _In_ const size_t flag)
{
    if (0 == flag)
    {
        return true;
    }
    const bool b = (flag == (value & flag));
    return b;
}

static void
StaticAssertNoneOrExactlyOne(_In_ const bool     allowNone,
                             _In_ const bool     noneOnly,
                             _In_ const size_t   value,
                             _In_ const wchar_t *errMsg,
                             _In_ const size_t   flagCount,
                             _In_ const size_t   flag,
                             _In_ va_list        ap)
{
    bool hasMatch = false;
    size_t matchFlag = -1;

    if (Win32FlagHas(value,  // _In_ const size_t value
                     flag))  // _In_ const size_t flag
    {
        hasMatch = true;
        matchFlag = flag;
    }

    va_list ap_copy;
    va_copy(ap_copy, ap);

    for (size_t i = 1; i < flagCount; ++i)
    {
        const size_t flag2 = va_arg(ap, const size_t);
        if (Win32FlagHas(value,   // _In_ const size_t value
                         flag2))  // _In_ const size_t flag
        {
            if (hasMatch && matchFlag != flag2)
            {
                WIN32_ASSERTF(false,                                                   // _In_ const bool     assertResult
                              L"Multiple flags match: %zu/0x%zx and %zu/0x%zx: %ls",   // _In_ const wchar_t *format
                              matchFlag, matchFlag, flag2, flag2, errMsg);             // _In_ ...
            }

            hasMatch = true;
            matchFlag = flag2;
        }
    }

    va_end(ap);

    if (false == allowNone && false == hasMatch)
    {
        WIN32_ASSERTF(false,    // _In_ const bool     assertResult
                      L"%ls",   // _In_ const wchar_t *format
                      errMsg);  // _In_ ...
    }

    if (noneOnly && hasMatch)
    {
        WIN32_ASSERTF(false,    // _In_ const bool     assertResult
                      L"%ls",   // _In_ const wchar_t *format
                      errMsg);  // _In_ ...
    }
}

void
Win32FlagAssertExactlyOne(_In_ const size_t   value,
                          _In_ const wchar_t *errMsg,
                          _In_ const size_t   flagCount,
                          _In_ const size_t   flag,
                          _In_ ...)
{
    va_list ap;
    va_start(ap, flag);

    StaticAssertNoneOrExactlyOne(false,      // _In_ const bool     allowNone
                                 false,      // _In_ const bool     noneOnly
                                 value,      // _In_ const size_t   value
                                 errMsg,     // _In_ const wchar_t *errMsg
                                 flagCount,  // _In_ const size_t   flagCount
                                 flag,       // _In_ const size_t   flag
                                 ap);        // _In_ va_list        ap
    va_end(ap);
}

void
Win32FlagAssertNoneOrExactlyOne(_In_ const size_t   value,
                                _In_ const wchar_t *errMsg,
                                _In_ const size_t   flagCount,
                                _In_ const size_t   flag,
                                _In_ ...)
{
    va_list ap;
    va_start(ap, flag);

    StaticAssertNoneOrExactlyOne(true,       // _In_ const bool     allowNone
                                 false,      // _In_ const bool     noneOnly
                                 value,      // _In_ const size_t   value
                                 errMsg,     // _In_ const wchar_t *errMsg
                                 flagCount,  // _In_ const size_t   flagCount
                                 flag,       // _In_ const size_t   flag
                                 ap);        // _In_ va_list        ap
    va_end(ap);
}

void
Win32FlagAssertNone(_In_ const size_t   value,
                    _In_ const wchar_t *errMsg,
                    _In_ const size_t   flagCount,
                    _In_ const size_t   flag,
                    _In_ ...)
{
    va_list ap;
    va_start(ap, flag);

    StaticAssertNoneOrExactlyOne(true,       // _In_ const bool     allowNone
                                 true,       // _In_ const bool     noneOnly
                                 value,      // _In_ const size_t   value
                                 errMsg,     // _In_ const wchar_t *errMsg
                                 flagCount,  // _In_ const size_t   flagCount
                                 flag,       // _In_ const size_t   flag
                                 ap);        // _In_ va_list        ap
    va_end(ap);
}

