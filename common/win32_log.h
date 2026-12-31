/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_LOG
#define H_WIN32_COMMON_LOG

#include "win32.h"
#include <stdio.h>  // required for FILE

#ifdef NDEBUG
    #define WIN32_DEBUG_LOGW(/* FILE * */ fp, \
                             /* @EmptyStringAllowed const wchar_t * */ msg) \
        ((void) 0)

    #define WIN32_DEBUG_LOGWF(/* FILE * */ fp, \
                              /* @EmptyStringAllowed const wchar_t * */ format, ...) \
        ((void) 0)

    #define WIN32_DEBUG_LOGWFV(/* FILE * */ fp, \
                               /* @EmptyStringAllowed const wchar_t * */ format, \
                               /* va_list */ ap) \
        ((void) 0)
#else
    #define WIN32_DEBUG_LOGW(/* FILE * */ fp, \
                             /* @EmptyStringAllowed const wchar_t * */ msg) \
        Win32LogW(fp, msg)

    #define WIN32_DEBUG_LOGWF(/* FILE * */ fp, \
                              /* @EmptyStringAllowed const wchar_t * */ format, ...) \
        Win32LogWF(fp, format, __VA_ARGS__)

    #define WIN32_DEBUG_LOGWFV(/* FILE * */ fp, \
                               /* @EmptyStringAllowed const wchar_t * */ format, \
                               /* va_list */ ap) \
        Win32LogWFV(fp, format, ap)
#endif  // NDEBUG

#define WIN32_LOGW(/* FILE * */ fp, \
                   /* @EmptyStringAllowed const wchar_t * */ msg) \
    Win32LogW2(fp, __FILE__, __LINE__, msg)

#define WIN32_LOGWF(/* FILE * */ fp, \
                    /* @EmptyStringAllowed const wchar_t * */ format, ...) \
    Win32LogWF2(fp, __FILE__, __LINE__, format, __VA_ARGS__)

#define WIN32_LOGWFV(/* FILE * */ fp, \
                     /* @EmptyStringAllowed const wchar_t * */ format, \
                     /* va_list */ ap) \
    Win32LogWFV2(fp, __FILE__, __LINE__, format, ap)

/**
 * fprintf() timestamp, then fputws() message.  Newline must be explicitly included.
 * Example timestamp: "2022-03-10 22:17:47.123 +09:00 "
 *
 * @param fp
 *        usually stdout or stderr
 *
 * @param msg
 *        may be empty; usually ends with newline: L"\r\n"
 *        ex: L"my log message\r\n"
 *        ex: L"my log message prefix: "
 */
void
Win32LogW(_In_ FILE          *fp,
          // @EmptyStringAllowed
          _In_ const wchar_t *msg);

void
Win32LogW2(_In_ FILE          *fp,
           _In_ const char    *filePath,
           _In_ const size_t   lineNum,
           // @EmptyStringAllowed
           _In_ const wchar_t *msg);

/**
 * fprintf() timestamp, then vfwprintf() message.  Newline must be explicitly included.
 * Example timestamp: "2022-03-10 22:17:47.123 +09:00 "
 *
 * @param fp
 *        usually stdout or stderr
 *
 * @param format
 *        may be empty; usually ends with newline: L"\r\n"
 *        ex: L"my log message: %d %d %c\r\n"
 *        ex: L"my log message prefix: %d %d %c"
 *
 * @param ...
 *        zero or more args for 'format'
 *        ex: 5, 7, 'z'
 */
void
Win32LogWF(_In_ FILE          *fp,
           // @EmptyStringAllowed
           _In_ const wchar_t *format,
           _In_ ...);

void
Win32LogWF2(_In_ FILE          *fp,
            _In_ const char    *filePath,
            _In_ const size_t   lineNum,
            // @EmptyStringAllowed
            _In_ const wchar_t *format,
            _In_ ...);

/**
 * fprintf() timestamp, then vfwprintf() message.  Newline must be explicitly included.
 * Example timestamp: "2022-03-10 22:17:47.123 +09:00 "
 *
 * @param fp
 *        usually stdout or stderr
 *
 * @param format
 *        may be empty; usually ends with newline: L"\r\n"
 *        ex: L"my log message: %d %d %c\r\n"
 *
 * @param ap
 *        zero or more args for 'format'
 *        ex: 5, 7, 'z'
 */
void
Win32LogWFV(_In_ FILE          *fp,
            // @EmptyStringAllowed
            _In_ const wchar_t *format,
            _In_ va_list        ap);

void
Win32LogWFV2(_In_ FILE          *fp,
             _In_ const char    *filePath,
             _In_ const size_t   lineNum,
             // @EmptyStringAllowed
             _In_ const wchar_t *format,
             _In_ va_list        ap);

#endif  // H_WIN32_COMMON_LOG

