/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_COMMON_WIN32_ERRNO
#define H_COMMON_WIN32_ERRNO

#include "win32_wstr.h"
#include <stdio.h>

void
Win32ErrnoGetWStr(_In_    const errno_t     errnum,
                  _Inout_ struct Win32WStr *destWStr);

void
Win32ErrnoFPutWS(_In_    const errno_t  errnum,
                 _Inout_ FILE          *stream,
                 // @EmptyStringAllowed
                 _In_    const wchar_t *msg);

void
Win32ErrnoFPutWSThenAbort(_In_    const errno_t  errnum,
                          _Inout_ FILE          *stream,
                          // @EmptyStringAllowed
                          _In_    const wchar_t *msg);

void
Win32ErrnoFPrintFW(_In_    const errno_t  errnum,
                   _Inout_ FILE          *stream,
                   // @EmptyStringAllowed
                   _In_    const wchar_t *format,
                   _In_    ...);

void
Win32ErrnoFPrintFWThenAbort(_In_    const errno_t  errnum,
                            _Inout_ FILE          *stream,
                            // @EmptyStringAllowed
                            _In_    const wchar_t *format,
                            _In_    ...);

void
Win32ErrnoFPrintFWV(_In_    const errno_t  errnum,
                    _Inout_ FILE          *stream,
                    // @EmptyStringAllowed
                    _In_    const wchar_t *format,
                    _In_    va_list        ap);

void
Win32ErrnoFPrintFWVThenAbort(_In_    const errno_t  errnum,
                             _Inout_ FILE          *stream,
                             // @EmptyStringAllowed
                             _In_    const wchar_t *format,
                             _In_    va_list        ap);

// TODO: Add sprintf() only if needed.

#endif  // H_COMMON_WIN32_ERRNO

