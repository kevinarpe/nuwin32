/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_last_error.h"
#include "win32_malloc.h"
#include "win32_wstr.h"
#include "win32_log.h"
#include "win32_impl.h"
#include "win32_stack_trace.h"
#include <assert.h>  // required for assert
#include <stdlib.h>  // required for assert on MinGW

// According to this Core DotNet code, the max system message is 512+2 chars.
// Honestly, I find this hard to believe for German language error messages!
// Ref: https://github.com/dotnet/runtime/blob/3b63eb1346f1ddbc921374a5108d025662fb5ffd/src/coreclr/utilcode/posterror.cpp#L113
#define WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN 4096

/**
 * Calls {@link GetLastError()}, then converts to human-readable Win32 system error message.
 * If last error code is {@link ERROR_FILE_NOT_FOUND}, then the result will be:
 * {@code L"2 (0x0002): The system cannot find the file specified"}
 *
 * @param bufWCharArr
 *        stack-allocated buffer to store system error message.
 *        Minimum size should be {@link WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN}.
 *
 * @param bufLen
 *        number of (stack-allocated) wide chars in {@code bufWCharArr}
 *
 * @param destWStr
 *        on success: stores the system error message
 *        Field {@code arr} will point to {@code bufWCharArr}.
 *
 * @param errorWStr
 *        on failure: stores the failure message
 *
 * @return true on success, false on failure
 */
static bool
StaticTryGetErrMsgW0(_Out_   wchar_t          *bufWCharArr,
                     _In_    const size_t      bufLen,
                     _Out_   struct Win32WStr *destWStr,
                     _Inout_ struct Win32WStr *errorWStr)
{
    assert(NULL != bufWCharArr);
    Win32WStrAssertValid(destWStr);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(errorWStr);  // _In_ const struct Win32WStr *wstr

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror
    const DWORD lastError = GetLastError();

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winnt/nf-winnt-makelangid
    // "User default language"
    const DWORD languageId = MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT);

    wchar_t bufWCharArr2[WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN] = {0};

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-formatmessagew
    const DWORD strlen =
        FormatMessageW(// "The function should search the system message-table resource(s) for the requested message."
                       FORMAT_MESSAGE_FROM_SYSTEM,               // [in] DWORD dwFlags
                       NULL,                                     // [in, optional] LPCVOID lpSource
                       lastError,                                // [in] DWORD dwMessageId
                       languageId,                               // [in] DWORD languageId
                       bufWCharArr2,                             // [out] LPWSTR lpBuffer
                       WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN,  // [in] DWORD nSize
                       NULL);                                    // [in, optional] va_list *Arguments

    // "If the function fails, the return value is zero. To get extended error information, call GetLastError."
    if (0 == strlen)
    {
        const DWORD lastError2 = GetLastError();
        Win32WStrSprintf(errorWStr,               // _Inout_ struct Win32WStr *destWStr
                                                  // _In_    const wchar_t    *format
                         L"0 == FormatMessageW(dwFlags:FORMAT_MESSAGE_FROM_SYSTEM, dwMessageId:%u): GetLastError(): %u",
                         lastError, lastError2);  // _In_ ...
        return false;
    }

    DWORD strlen2 = strlen;

    // Ref: https://stackoverflow.com/a/30726494/257299
    // Remove remaining trailing L".\r\n"
    // Ref(iswspace): https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/isspace-iswspace-isspace-l-iswspace-l?view=msvc-170
    while (strlen2 > 0
           && (iswspace(bufWCharArr2[strlen2 - 1])
               || L'.' == bufWCharArr2[strlen2 - 1]))
    {
        --strlen2;
        bufWCharArr2[strlen2] = 0;
    }

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/sprintf-sprintf-l-swprintf-swprintf-l-swprintf-l?view=msvc-170
    const int strlen3 = swprintf(bufWCharArr,                          // wchar_t *buffer
                                 bufLen,                               // size_t count
                                 L"%u (0x%04x): %ls",                  // const wchar_t *format
                                 lastError, lastError, bufWCharArr2);  // ...

    destWStr->arr = bufWCharArr;
    destWStr->len = strlen3;
    return true;
}

/**
 * Calls {@link GetLastError()}, then converts to human-readable Win32 system error message.
 *
 * @param bufWCharArr
 *        stack-allocated buffer to store system error message.
 *        Minimum size should be {@link WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN}.
 *
 * @param bufLen
 *        number of (stack-allocated) wide chars in {@code bufWCharArr}
 *
 * @param destWStr
 *        on success: stores the system error message
 *        Field {@code arr} will point to {@code bufWCharArr}.
 *
 * @param errorStream
 *        on failure: the failure message is written to this error stream
 *
 * @return true on success, false on failure
 */
static bool
StaticTryGetErrMsgW(_Out_   wchar_t          *bufWCharArr,
                    _In_    const size_t      bufLen,
                    _Out_   struct Win32WStr *destWStr,
                    _Inout_ FILE             *errorStream)
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;
    if (false == StaticTryGetErrMsgW0(bufWCharArr,  // _Out_   wchar_t          *bufWCharArr
                                      bufLen,       // _In_    const size_t      bufLen
                                      destWStr,     // _Out_   struct Win32WStr *destWStr
                                      &errorWStr))  // _Inout_ struct Win32WStr *errorWStr
    {
        WIN32_LOGWF(errorStream,        // _Inout_ FILE          *fp
                    L"ERROR: %ls\r\n",  // _In_    const wchar_t *format
                    errorWStr.arr);     // _In_    ...

        Win32WStrFreeDataOrAbort(&errorWStr);  // _Inout_ struct Win32WStr *wstr
        return false;
    }
    return true;
}                

void
Win32LastErrorGetWStrOrAbort(_Inout_ struct Win32WStr *destWStr)
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    if (false == Win32LastErrorTryGetWStr(destWStr,     // _Inout_ struct Win32WStr *destWStr
                                          &errorWStr))  // _Inout_ struct Win32WStr *errorWStr
    {
        WIN32_LOGW(stderr,          // _Inout_ FILE          *fp
                   errorWStr.arr);  // _In_    const wchar_t *msg

        Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

        abort();
    }
}

bool
Win32LastErrorTryGetWStr(_Inout_ struct Win32WStr *destWStr,
                         _Inout_ struct Win32WStr *errorWStr)
{
    Win32WStrAssertValid(destWStr);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(errorWStr);  // _In_ const struct Win32WStr *wstr

    wchar_t lastErrorWCharArr[WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN] = {0};
    struct Win32WStr lastErrorWStr = WIN32_WSTR_FROM_STACK_ALLOC(lastErrorWCharArr);

    if (false == StaticTryGetErrMsgW0(lastErrorWCharArr,                    // _Out_   wchar_t          *bufWCharArr
                                      WIN32_ARRAY_SIZE(lastErrorWCharArr),  // _In_    const size_t      bufLen
                                      &lastErrorWStr,                       // _Out_   struct Win32WStr *destWStr
                                      errorWStr))                           // _Inout_ struct Win32WStr *errorWStr
    {
        return false;
    }

    Win32WStrCopyWStrData(destWStr,                    // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          &lastErrorWStr);             // _In_    const struct Win32WStr    *srcWStr
    return true;
}

void
Win32LastErrorFPutWSOrAbort(_Inout_ FILE          *stream,
                            // @EmptyStringAllowed
                            _In_    const wchar_t *msg)
{
    if (false == Win32LastErrorTryFPutWS(stream,   // _Inout_ FILE          *stream
                                         msg,      // _In_    const wchar_t *msg
                                         stderr))  // _Inout_ FILE          *errorStream
    {
        Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

        abort();
    }
}

void
Win32LastErrorFPutWSThenAbort(_Inout_ FILE          *stream,
                              // @EmptyStringAllowed
                              _In_    const wchar_t *msg)
{
    Win32LastErrorFPutWSOrAbort(stream,  // _Inout_ FILE          *stream
                                msg);    // _In_    const wchar_t *msg

    Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

    abort();
}

bool
Win32LastErrorTryFPutWS(_Inout_ FILE          *stream,
                        // @EmptyStringAllowed
                        _In_    const wchar_t *msg,
                        _Inout_ FILE          *errorStream)
{
    assert(NULL != stream);
    assert(NULL != msg);
    assert(NULL != errorStream);

    wchar_t lastErrorWCharArr[WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN] = {0};
    struct Win32WStr lastErrorWStr = WIN32_WSTR_FROM_STACK_ALLOC(lastErrorWCharArr);

    if (false == StaticTryGetErrMsgW(lastErrorWCharArr,                    // _Out_   wchar_t          *bufWCharArr
                                     WIN32_ARRAY_SIZE(lastErrorWCharArr),  // _In_    const size_t      bufLen
                                     &lastErrorWStr,                       // _Out_   struct Win32WStr *destWStr
                                     errorStream))                         // _Inout_ FILE             *errorStream
    {
        return false;
    }

    WIN32_LOGWF(stream,                                                    // _Inout_ FILE          *fp
                L"ERROR: %ls%lsWin32 Last Error: %ls\n",                   // _In_    const wchar_t *format
                msg, (L'\0' == msg[0] ? L"" : L": "), lastErrorWStr.arr);  // _In_    ...

    return true;
}

void
Win32LastErrorFPrintFWOrAbort(_Inout_ FILE          *stream,
                              // @EmptyStringAllowed
                              _In_    const wchar_t *format,
                              _In_    ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);
    const bool b = Win32LastErrorTryFPrintFWV(stream,   // _Inout_ FILE        *stream
                                              format,   // _In_  const wchar_t *format
                                              ap,       // _In_  va_list        ap
                                              stderr);  // _Inout_ FILE        *errorStream
    va_end(ap);

    if (false == b)
    {
        Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

        abort();
    }
}

void
Win32LastErrorFPrintFWThenAbort(_Inout_ FILE          *stream,
                                // @EmptyStringAllowed
                                _In_    const wchar_t *format,
                                _In_    ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);
    Win32LastErrorTryFPrintFWV(stream,   // _Inout_ FILE        *stream
                               format,   // _In_  const wchar_t *format
                               ap,       // _In_  va_list        ap
                               stderr);  // _Inout_ FILE        *errorStream
    va_end(ap);

    Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

    abort();
}

bool
Win32LastErrorTryFPrintFW(_Inout_ FILE          *stream,
                          _Inout_ FILE          *errorStream,
                          // @EmptyStringAllowed
                          _In_    const wchar_t *format,
                          _In_    ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);
    const bool b = Win32LastErrorTryFPrintFWV(stream,        // _Inout_ FILE        *stream
                                              format,        // _In_  const wchar_t *format
                                              ap,            // _In_  va_list        ap
                                              errorStream);  // _Inout_ FILE        *errorStream
    va_end(ap);
    return b;
}

void
Win32LastErrorFPrintFWVOrAbort(_Inout_ FILE          *stream,
                               // @EmptyStringAllowed
                               _In_    const wchar_t *format,
                               _In_    va_list        ap)
{
    if (false == Win32LastErrorTryFPrintFWV(stream,   // _Inout_ FILE        *stream
                                            format,   // _In_  const wchar_t *format
                                            ap,       // _In_  va_list        ap
                                            stderr))  // _Inout_ FILE        *errorStream
    {
        Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

        abort();
    }
}

void
Win32LastErrorFPrintFWVThenAbort(_Inout_ FILE          *stream,
                                 // @EmptyStringAllowed
                                 _In_    const wchar_t *format,
                                 _In_    va_list        ap)
{
    Win32LastErrorTryFPrintFWV(stream,   // _Inout_ FILE        *stream
                               format,   // _In_  const wchar_t *format
                               ap,       // _In_  va_list        ap
                               stderr);  // _Inout_ FILE        *errorStream

    Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

    abort();
}
/*
bool
Win32VfwprintfSafe(_Inout_ FILE          *stream,
                   _Inout_ FILE          *errorStream,
                   // @EmptyStringAllowed
                   _In_    const wchar_t *format,
                   _In_    va_list        ap,
                   _Out_   int           *lpStrlen)
{
    assert(NULL != stream);
    assert(NULL != format);
    assert(NULL != lpStrlen);

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap_copy;
    va_copy(ap_copy, ap);
    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vfprintf-s-vfprintf-s-l-vfwprintf-s-vfwprintf-s-l?view=msvc-170
    // "If execution is allowed to continue, the functions return -1 and set errno to EINVAL."
    *lpStrlen = vfwprintf_s(stream,    // FILE          *stream
                            format,    // const wchar_t *format
                            ap_copy);  // va_list        argptr
    va_end(ap_copy);

    if (-1 == *lpStrlen)
    {
        // Ref: https://en.cppreference.com/w/c/error/errno
        // "errno is a preprocessor macro (but see note below) that expands to a thread-local (since C11) modifiable lvalue of type int."
        const int prevErrno = errno;
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strerror-strerror-wcserror-wcserror?view=msvc-170
        const wchar_t *errorWCharArr = _wcserror(prevErrno);

        WIN32_LOGWF(errorStream,                        // _Inout_ FILE          *fp
                   L"Failed to call vfwprintf_s(stream, format[%ls], ap_copy): Errno:%d: %ls\r\n",  // _In_ const wchar_t *format
                   format, prevErrno, errorWCharArr);  // _In_ ...
        return false;
    }
    return true;
}
*/
bool
Win32LastErrorTryFPrintFWV(_Inout_ FILE          *stream,
                           // @EmptyStringAllowed
                           _In_    const wchar_t *format,
                           _In_    va_list        ap,
                           _Inout_ FILE          *errorStream)
{
    assert(NULL != stream);
    assert(NULL != format);
    assert(NULL != errorStream);

    wchar_t lastErrorWCharArr[WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN] = {0};
    struct Win32WStr lastErrorWStr = WIN32_WSTR_FROM_STACK_ALLOC(lastErrorWCharArr);

    if (false == StaticTryGetErrMsgW(lastErrorWCharArr,                    // _Out_   wchar_t          *bufWCharArr
                                     WIN32_ARRAY_SIZE(lastErrorWCharArr),  // _In_    const size_t      bufLen
                                     &lastErrorWStr,                       // _Out_   struct Win32WStr *destWStr
                                     errorStream))                         // _Inout_ FILE             *errorStream
    {
        return false;
    }

    // Print prefix, e.g., "2023-01-31 00:51:45.064 +09:00 ERROR: "
    WIN32_LOGW(stream,       // _Inout_ FILE          *fp
               L"ERROR: ");  // _In_    const wchar_t *msg

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap_copy;
    va_copy(ap_copy, ap);
    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vfprintf-vfprintf-l-vfwprintf-vfwprintf-l?view=msvc-170
    // "If execution is allowed to continue, the functions return -1 and set errno to EINVAL."
    const int strlen = vfwprintf(stream,    // FILE          *stream
                                 format,    // const wchar_t *format
                                 ap_copy);  // va_list        argptr
    va_end(ap_copy);

    if (-1 == strlen)
    {
        // Ref: https://en.cppreference.com/w/c/error/errno
        // "errno is a preprocessor macro (but see note below) that expands to a thread-local (since C11) modifiable lvalue of type int."
        const int prevErrno = errno;
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strerror-strerror-wcserror-wcserror?view=msvc-170
        const wchar_t *errorWCharArr = _wcserror(prevErrno);
        WIN32_LOGWF(errorStream,                // _Inout_ FILE          *fp
                   L"Errno:%d: %ls\r\n",       // _In_    const wchar_t *format
                   prevErrno, errorWCharArr);  // _In_    ...
        return false;
    }

    if (strlen > 0)
    {
        fputws(L": ", stream);
    }

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fprintf-fprintf-l-fwprintf-fwprintf-l?view=msvc-170
    fwprintf(stream, L"%ls\n", lastErrorWStr.arr);

    return true;
}

bool
Win32LastErrorTrySprintf(_Inout_ struct Win32WStr *destWStr,
                         _Inout_ struct Win32WStr *errorWStr,
                         // @EmptyStringAllowed
                         _In_    const wchar_t    *format,
                         _In_    ...)
{
    Win32WStrFreeDataOrAbort(destWStr);  // _Inout_ struct Win32WStr *wstr
    Win32WStrAssertValid(errorWStr);  // _In_ const struct Win32WStr *wstr
    assert(NULL != format);

    wchar_t lastErrorWCharArr[WIN32_LAST_ERROR_SYSTEM_MESSAGE_BUF_LEN] = {0};
    struct Win32WStr lastErrorWStr = WIN32_WSTR_FROM_STACK_ALLOC(lastErrorWCharArr);

    if (false == StaticTryGetErrMsgW0(lastErrorWCharArr,                    // _Out_   wchar_t          *bufWCharArr
                                      WIN32_ARRAY_SIZE(lastErrorWCharArr),  // _In_    const size_t      bufLen
                                      &lastErrorWStr,                       // _Out_   struct Win32WStr *destWStr
                                      errorWStr))                           // _Inout_ struct Win32WStr *errorWStr
    {
        return false;
    }

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);
    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    // Ref: https://en.cppreference.com/w/c/io/vfwprintf -> vswprintf
    // Definition (3): "Writes the results to a wide string buffer. At most bufsz-1 wide characters are written followed by null wide character.
    //                  The resulting wide character string will be terminated with a null wide character, unless bufsz is zero."
    // Return Value (3): "The number of wide characters written if successful or negative value if an error occurred.
    //                    If the resulting string gets truncated due to bufsz limit,
    //                    function returns the total number of characters (not including the terminating null wide character)
    //                    which would have been written, if the limit were not imposed."
    //                    Unstated assumption: The return value does *not* include trailing NULL char.
    const int wcharCount = vswprintf(NULL,      // wchar_t *buffer
                                     0,         // size_t bufsz
                                     format,    // const wchar_t *format
                                     ap);       // va_list vlist
    va_end(ap);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    // Return value: vsprintf and vswprintf return the number of characters written, not including the terminating NULL character,
    // or a negative value if an output error occurs.
    if (wcharCount < 0)
    {
        Win32WStrSprintf(errorWStr,            // _Inout_ struct WStr   *destWStr
                                               // _In_    const wchar_t *format
                         L"Internal error: Unexpected Win32 API failure: %d == vswprintf(NULL, 0, format[%ls], ap)",
                         wcharCount, format);  // _In_    ...
        return false;
    }

    destWStr->len = wcharCount + sizeof(": ") + lastErrorWStr.len;

    destWStr->arr = Win32CAllocOrAbort(1 + destWStr->len,  // _In_ const size_t numItem
                                       sizeof(wchar_t));   // _In_ const size_t sizeOfEachItem

    const enum EWin32WStrFlag destStructFlag = WIN32_WSTR_STRUCT_MASK & (destWStr->flags);

    destWStr->flags = WIN32_WSTR_DATA_HEAP_ALLOC | destStructFlag;

    va_start(ap, format);

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vsprintf-vsprintf-l-vswprintf-vswprintf-l-vswprintf-l?view=msvc-170
    const int wcharCount2 = vswprintf(destWStr->arr,   // wchar_t *buffer
                                      1 + wcharCount,  // size_t bufsz (includes terminating null wchar_t)
                                      format,          // const wchar_t *format
                                      ap);             // va_list vlist
    va_end(ap);

    if (wcharCount2 < 0)
    {
        Win32WStrSprintf(errorWStr,                         // _Inout_ struct WStr   *destWStr
                                                            // _In_    const wchar_t *format
                         L"Internal error: %d == vswprintf(destWStr->wcharArr, 1 + wcharCount:%d, format[%ls], ap)",
                         wcharCount2, wcharCount, format);  // _In_    ...
        return false;
    }

    if (wcharCount != wcharCount2)
    {
        Win32WStrSprintf(errorWStr,                                     // _Inout_ struct WStr   *destWStr
                                                                        // _In_    const wchar_t *format
                         L"Internal error: vswprintf(NULL, 0, format[%ls], ap):%d != %d:vswprintf(destWStr->wcharArr, 1 + wcharCount:%d, format, ap)",
                         format, wcharCount, wcharCount2, wcharCount);  // _In_    ...
        return false;
    }

    destWStr->arr[1 + wcharCount] = L':';
    destWStr->arr[2 + wcharCount] = L' ';

    wmemcpy(destWStr->arr + wcharCount + 2,  // wchar_t *dest
            lastErrorWStr.arr,               // const wchar_t *src
            // +1 includes trailing wide null char
            lastErrorWStr.len + 1);          // size_t count

    return true;
}

