/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_log.h"
#include "win32.h"
// Intentional: "win32_assert.h" is not used here because it uses this library.
#include <assert.h>  // required for assert
#include <stdlib.h>  // required for assert on MinGW and abs()

static void
StaticLogPrefix(_Inout_ FILE *fp)
{
    assert(NULL != fp);

    static bool staticIsInitDone = false;

    static TIME_ZONE_INFORMATION staticTz = {};
    if (false == staticIsInitDone)
    {
        // Ref: https://docs.microsoft.com/en-us/windows/win32/api/timezoneapi/nf-timezoneapi-gettimezoneinformation
        __attribute__((unused))
        const DWORD dw = GetTimeZoneInformation(&staticTz);
        staticIsInitDone = true;
    }

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/sysinfoapi/nf-sysinfoapi-getlocaltime
    SYSTEMTIME dt = {};
    GetLocalTime(&dt);

    // Japan Standard Time is UTC+09:00
    // ... that is 9 * 60 = 720 minutes
    // UTC = local time + bias
    // ... thus, JST bias will be *negative*.

    const char plusMinus = (staticTz.Bias <= 0) ? '+' : '-';
    const int  hours     = abs(staticTz.Bias) / 60;
    const int  minutes   = abs(staticTz.Bias) % 60;

    // Ex: "2022-03-10 22:17:47.123 +09:00 "
    fprintf(fp,
            "%04hu-%02hu-%02hu %02hu:%02hu:%02hu.%03hu %c%02d:%02d ",
            dt.wYear, dt.wMonth, dt.wDay, dt.wHour, dt.wMinute, dt.wSecond, dt.wMilliseconds,
            plusMinus, hours, minutes);
}

void
Win32LogW(_In_ FILE          *fp,
          // @EmptyStringAllowed
          _In_ const wchar_t *msg)
{
    assert(NULL != fp);
    assert(NULL != msg);

    StaticLogPrefix(fp);  // _Inout_ FILE *fp

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fputs-fputws?view=msvc-170
    fputws(msg, fp);
}

void
Win32LogW2(_In_ FILE          *fp,
           _In_ const char    *filePath,
           _In_ const size_t   lineNum,
           // @EmptyStringAllowed
           _In_ const wchar_t *msg)
{
    assert(NULL != fp);
    assert(NULL != filePath);
    assert(NULL != msg);

    StaticLogPrefix(fp);  // _Inout_ FILE *fp

    fwprintf(fp, L"%s:%zu: ", filePath, lineNum);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fputs-fputws?view=msvc-170
    fputws(msg, fp);
}

void
Win32LogWF(_In_ FILE          *fp,
           // @EmptyStringAllowed
           _In_ const wchar_t *format,
           _In_ ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);

    Win32LogWFV(fp,      // _In_ FILE          *fp
                format,  // _In_ const wchar_t *format
                ap);     // _In_ va_list        ap

    va_end(ap);
}

void
Win32LogWF2(_In_ FILE          *fp,
            _In_ const char    *filePath,
            _In_ const size_t   lineNum,
            // @EmptyStringAllowed
            _In_ const wchar_t *format,
            _In_ ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);

    Win32LogWFV2(fp,        // _In_ FILE          *fp
                 filePath,  // _In_ const char    *filePath,
                 lineNum,   // _In_ const size_t   lineNum,
                 format,    // _In_ const wchar_t *format
                 ap);       // _In_ va_list        ap

    va_end(ap);
}

void
Win32LogWFV(_In_ FILE          *fp,
            // @EmptyStringAllowed
            _In_ const wchar_t *format,
            _In_ va_list        ap)
{
    assert(NULL != fp);
    assert(NULL != format);

    StaticLogPrefix(fp);  // _Inout_ FILE *fp

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap_copy;
    va_copy(ap_copy, ap);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vfprintf-vfprintf-l-vfwprintf-vfwprintf-l?view=msvc-170
    vfwprintf(fp, format, ap_copy);

    va_end(ap_copy);
}

void
Win32LogWFV2(_In_ FILE          *fp,
             _In_ const char    *filePath,
             _In_ const size_t   lineNum,
             // @EmptyStringAllowed
             _In_ const wchar_t *format,
             _In_ va_list        ap)
{
    assert(NULL != fp);
    assert(NULL != filePath);
    assert(NULL != format);

    StaticLogPrefix(fp);  // _Inout_ FILE *fp

    fwprintf(fp, L"%s:%zu: ", filePath, lineNum);

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap_copy;
    va_copy(ap_copy, ap);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vfprintf-vfprintf-l-vfwprintf-vfwprintf-l?view=msvc-170
    vfwprintf(fp, format, ap_copy);

    va_end(ap_copy);
}

