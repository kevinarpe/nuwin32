/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_STACK_TRACE
#define H_WIN32_COMMON_STACK_TRACE

#include "win32_wstr.h"
#include <stdio.h>

/**
 * Allocates and populates a (null-terminated) string large enough to hold a fully-formatted
 * stack trace.  If stack trace is disabled, the result will be empty, e.g., {@link L""}.
 *
 * @param wstr
 *        free before use; result is always heap-allocated.
 *        Ex: {@code ""} (empty string if no stack trace is available)
 *        Ex: {@code "\n\twin32/common/win32_wstr.c:42: void Win32WStrFree(struct Win32WStr*)\n\t..."}
 */
//void
//Win32StackTraceToWStr(_Inout_ struct Win32WStr *wstr);

/** 
 * Writes a fully-formatted stack trace to a stream.  If stack trace is disabled, zero bytes
 * will be written to the stream.
 */
bool
Win32StackTraceTryFPutS(_In_  FILE             *stream,
                        _Out_ struct Win32WStr *errorWStr);

void
Win32StackTraceFPutSOrAbort(_In_ FILE *stream);

#endif  // #ifndef H_WIN32_COMMON_STACK_TRACE

