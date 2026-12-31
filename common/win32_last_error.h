/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_COMMON_WIN32_LAST_ERROR
#define H_COMMON_WIN32_LAST_ERROR

#include "win32.h"
#include "win32_wstr.h"
#include <wchar.h>

/**
 * This is a convenience method to call {@link Win32LastErrorTryGetWStr()}.
 * On failure, abort() is called.
 */
void
Win32LastErrorGetWStrOrAbort(_Inout_ struct Win32WStr *destWStr);

/**
 * Calls {@link GetLastError()}, then converts to human-readable Win32 system error message.
 *
 * @param destWStr
 *        on success: stores the system error message
 *
 * @param errorWStr
 *        on failure: stores the failure message
 *
 * @return true on success, false on failure
 */
bool
Win32LastErrorTryGetWStr(_Inout_ struct Win32WStr *destWStr,
                         _Inout_ struct Win32WStr *errorWStr);

/**
 * This is a convenience method to call {@code Win32LastErrorGetWStr2(dwLastError, lpWStr, stderr)}.
 * On error, abort() is called.
 */
/*
void
Win32LastErrorGetWStr(_In_    const DWORD  dwLastError,
                      _Inout_ struct WStr *lpWStr);
*/

/**
 * Get error message text for a Win32 error code returned by {@see GetLastError()}.
 *
 * @param dwLastError
 *        usually result of {@code GetLastError()}
 *        Ex: 3 -> L"Path not found"
 *
 * @param lpWStr
 *        output: pointer to error message
 *        ownership is transferred to caller for lpWStr->lpWCharArr
 *
 * @param errorStream
 *        stream to print errors
 *        usually 'stderr' (from <stdio.h>), but may be any valid stream
 *
 * @return true on success
 *         false on failure and error printed to {@code errorStream}
 *         Ex: L"Path not found"
 */
/*
bool
Win32LastErrorGetWStr2(_In_    const DWORD  dwLastError,
                       _Inout_ struct WStr *lpWStr,
                       _Inout_   FILE        *errorStream);
*/

/**
 * This is a convenience method to call {@code Win32LastErrorFPutW2(stream, stderr)}.
 * On error, abort() is called.
 */
/*
void
Win32LastErrorFPutW(_In_ FILE *stream);
*/

/**
 * This is a convenience method to call {@code Win32LastErrorFPutW(stream, stderr)},
 * then call {@code abort()}.
 */
/*
void
Win32LastErrorFPutWAbort(_In_ FILE *stream);
*/

/**
 * Call {@see GetLastError()}, get error message text, then log to {@code stream}.
 * <br>Example printed text: L"2022-03-10 22:17:47.123 +09:00 ERROR: Win32 Last Error: 3/0x3: Path not found\r\n"
 *
 * @param stream
 *        stream to print errors
 *        usually 'stderr' (from <stdio.h>), but may be any valid stream
 *
 * @param errorStream
 *        stream to print errors
 *        usually 'stderr' (from <stdio.h>), but may be any valid stream
 *
 * @return true on success
 *         false on failure and error printed to {@code errorStream}
 */
/*
bool
Win32LastErrorFPutW2(_In_  FILE *stream,
                     _Inout_ FILE *errorStream);
*/

/**
 * This is a convenience method to call {@code Win32LastErrorTryFPutWS(stream, msg, stderr)}.
 * On error, abort() is called.
 */
void
Win32LastErrorFPutWSOrAbort(_Inout_ FILE          *stream,
                            // @EmptyStringAllowed
                            _In_    const wchar_t *msg);

/**
 * This is a convenience method to call {@code Win32LastErrorFPutWSOrAbort(stream, msg)},
 * then call {@code abort()}.
 */
void
Win32LastErrorFPutWSThenAbort(_Inout_ FILE          *stream,
                              // @EmptyStringAllowed
                              _In_    const wchar_t *msg);

/**
 * Call {@see GetLastError()}, lookup error message text, then log to {@code stream} with stack trace.
 * <br>Example printed text: L"2022-03-10 22:17:47.123 +09:00 ERROR: Failed to open file: Win32 Last Error: 3/0x3: Path not found\r\n"
 *
 * @param stream
 *        stream to print errors
 *        usually 'stderr' (from <stdio.h>), but may be any valid stream
 *
 * @param msg
 *        message to log before error message text
 *        Ex: {@code L"Failed to open file"}
 *
 * @param errorStream
 *        stream to print errors.
 *        Usually {@code stderr} (from <stdio.h>), but may be any valid stream.
 *
 * @return true on success
 *         false on failure and error printed to {@code errorStream}
 */
bool
Win32LastErrorTryFPutWS(_Inout_ FILE          *stream,
                        // @EmptyStringAllowed
                        _In_    const wchar_t *msg,
                        _Inout_ FILE          *errorStream);

/**
 * This is a convenience method to call {@code Win32LastErrorTryFPrintFWV(stream, format, ap, stderr)}.
 * On error, abort() is called.
 */
void
Win32LastErrorFPrintFWOrAbort(_Inout_ FILE          *stream,
                              // @EmptyStringAllowed
                              _In_    const wchar_t *format,
                              _In_    ...);

/**
 * This is a convenience method to call {@code Win32LastErrorTryFPrintFWV(stream, format, ap, stderr)},
 * then call {@code abort()}.
     */
void
Win32LastErrorFPrintFWThenAbort(_Inout_ FILE          *stream,
                                // @EmptyStringAllowed
                                _In_    const wchar_t *format,
                                _In_    ...);

/**
 * This is a convenience method to call {@code Win32LastErrorTryFPrintFWV(stream, format, ap, errorStream)}.
 */
bool
Win32LastErrorTryFPrintFW(_Inout_ FILE          *stream,
                          _Inout_ FILE          *errorStream,
                          // @EmptyStringAllowed
                          _In_    const wchar_t *format,
                          _In_    ...);

/**
 * This is a convenience method to call {@code Win32LastErrorTryFPrintFWV(stream, format, ap, stderr)}.
 */
void
Win32LastErrorFPrintFWVOrAbort(_Inout_ FILE          *stream,
                               // @EmptyStringAllowed
                               _In_    const wchar_t *format,
                               _In_    va_list        ap);

/**
 * This is a convenience method to call {@code Win32LastErrorTryFPrintFWV(stream, format, ap, stderr)},
 * then call {@code abort()}.
 */
void
Win32LastErrorFPrintFWVThenAbort(_Inout_ FILE          *stream,
                                 // @EmptyStringAllowed
                                 _In_    const wchar_t *format,
                                 _In_    va_list        ap);

/**
 * Call {@see GetLastError()}, create error message text, then log to {@code stream}.
 * Example printed text: L"2022-03-10 22:17:47.123 +09:00 ERROR: Failed to open file [C:\\path\\to\\data.txt]: Win32 Last Error: 3/0x3: Path not found\r\n"
 *
 * @param stream
 *        stream to print errors
 *        usually 'stderr' (from <stdio.h>), but may be any valid stream
 *
 * @param format
 *        format string for {@code fprintf(format, ...)} to log before error message text
 *        Ex: {@code L"Failed to open file: [%ls]"}
 *
 * @param ap
 *        zero or more arguments to be used with {@code fprintf(format, ...)}
 *
 * @param errorStream
 *        stream to print errors.
 *        Usually {@code stderr} (from <stdio.h>), but may be any valid stream.
 *
 * @return true on success
 *         false on failure and error printed to {@code errorStream}
 */
bool
Win32LastErrorTryFPrintFWV(_In_    FILE          *stream,
                           // @EmptyStringAllowed
                           _In_    const wchar_t *format,
                           _In_    va_list        ap,
                           _Inout_ FILE          *errorStream);

/**
 * Call {@see GetLastError()}, then write error message text to {@code destWStr}.
 *
 * @param destWStr
 *        string to write result
 *
 * @param errorWStr
 *        if result is {@code false}, error message is written here
 *
 * @param format
 *        format string for {@code vswprintf(..., format, ...)} to log before error message text
 *        Ex: {@code L"Failed to open file: [%ls]"}
 *
 * @param ...
 *        zero or more arguments to be used with {@code vswprintf(..., format, ...)}
 *
 * @return {@code true} on success and {@code destWStr} will hold formatted result.
 *         Else: {@code false} on failure and {@code errorWStr} will hold error message.
 */
bool
Win32LastErrorTrySprintf(_Inout_ struct Win32WStr *destWStr,
                         _Inout_ struct Win32WStr *errorWStr,
                         // @EmptyStringAllowed
                         _In_    const wchar_t    *format,
                         _In_    ...);

#endif  // H_COMMON_WIN32_LAST_ERROR

