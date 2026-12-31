/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_errno.h"
#include "win32_log.h"
#include "win32_stack_trace.h"
#include <assert.h>

static const wchar_t *
StaticGetErrnoName(_In_ const errno_t errnum)
{
    switch (errnum)
    {
        case EPERM:  // 1
            return L"EPERM";
        case ENOENT:  // 2
            return L"ENOENT";
        case ESRCH:  // 3
            return L"ESRCH";
        case EINTR:  // 4
            return L"EINTR";
        case EIO:  // 5
            return L"EIO";
        case ENXIO:  // 6
            return L"ENXIO";
        case E2BIG:  // 7
            return L"E2BIG";
        case ENOEXEC:  // 8
            return L"ENOEXEC";
        case EBADF:  // 9
            return L"EBADF";
        case ECHILD:  // 10
            return L"ECHILD";
        case EAGAIN:  // 11
            return L"EAGAIN";
        case ENOMEM:  // 12
            return L"ENOMEM";
        case EACCES:  // 13
            return L"EACCES";
        case EFAULT:  // 14
            return L"EFAULT";
        case EBUSY:  // 16
            return L"EBUSY";
        case EEXIST:  // 17
            return L"EEXIST";
        case EXDEV:  // 18
            return L"EXDEV";
        case ENODEV:  // 19
            return L"ENODEV";
        case ENOTDIR:  // 20
            return L"ENOTDIR";
        case EISDIR:  // 21
            return L"EISDIR";
        case ENFILE:  // 23
            return L"ENFILE";
        case EMFILE:  // 24
            return L"EMFILE";
        case ENOTTY:  // 25
            return L"ENOTTY";
        case EFBIG:  // 27
            return L"EFBIG";
        case ENOSPC:  // 28
            return L"ENOSPC";
        case ESPIPE:  // 29
            return L"ESPIPE";
        case EROFS:  // 30
            return L"EROFS";
        case EMLINK:  // 31
            return L"EMLINK";
        case EPIPE:  // 32
            return L"EPIPE";
        case EDOM:  // 33
            return L"EDOM";
        case EDEADLK:  // 36
            return L"EDEADLK";
        case ENAMETOOLONG:  // 38
            return L"ENAMETOOLONG";
        case ENOLCK:  // 39
            return L"ENOLCK";
        case ENOSYS:  // 40
            return L"ENOSYS";
        case ENOTEMPTY:  // 41
            return L"ENOTEMPTY";
        case EINVAL:  // 22
            return L"EINVAL";
        case ERANGE:  // 34
            return L"ERANGE";
        case EILSEQ:  // 42
            return L"EILSEQ";
        case ENOTSUP:  // 129
            return L"ENOTSUP";
        case EAFNOSUPPORT:  // 102
            return L"EAFNOSUPPORT";
        case EADDRINUSE:  // 100
            return L"EADDRINUSE";
        case EADDRNOTAVAIL:  // 101
            return L"EADDRNOTAVAIL";
        case EISCONN:  // 113
            return L"EISCONN";
        case ENOBUFS:  // 119
            return L"ENOBUFS";
        case ECONNABORTED:  // 106
            return L"ECONNABORTED";
        case EALREADY:  // 103
            return L"EALREADY";
        case ECONNREFUSED:  // 107
            return L"ECONNREFUSED";
        case ECONNRESET:  // 108
            return L"ECONNRESET";
        case EDESTADDRREQ:  // 109
            return L"EDESTADDRREQ";
        case EHOSTUNREACH:  // 110
            return L"EHOSTUNREACH";
        case EMSGSIZE:  // 115
            return L"EMSGSIZE";
        case ENETDOWN:  // 116
            return L"ENETDOWN";
        case ENETRESET:  // 117
            return L"ENETRESET";
        case ENETUNREACH:  // 118
            return L"ENETUNREACH";
        case ENOPROTOOPT:  // 123
            return L"ENOPROTOOPT";
        case ENOTSOCK:  // 128
            return L"ENOTSOCK";
        case ENOTCONN:  // 126
            return L"ENOTCONN";
        case ECANCELED:  // 105
            return L"ECANCELED";
        case EINPROGRESS:  // 112
            return L"EINPROGRESS";
        case EOPNOTSUPP:  // 130
            return L"EOPNOTSUPP";
        case EWOULDBLOCK:  // 140
            return L"EWOULDBLOCK";
        case EOWNERDEAD:  // 133
            return L"EOWNERDEAD";
        case EPROTO:  // 134
            return L"EPROTO";
        case EPROTONOSUPPORT:  // 135
            return L"EPROTONOSUPPORT";
        case EBADMSG:  // 104
            return L"EBADMSG";
        case EIDRM:  // 111
            return L"EIDRM";
        case ENODATA:  // 120
            return L"ENODATA";
        case ENOLINK:  // 121
            return L"ENOLINK";
        case ENOMSG:  // 122
            return L"ENOMSG";
        case ENOSR:  // 124
            return L"ENOSR";
        case ENOSTR:  // 125
            return L"ENOSTR";
        case ENOTRECOVERABLE:  // 127
            return L"ENOTRECOVERABLE";
        case ETIME:  // 137
            return L"ETIME";
        case ETXTBSY:  // 139
            return L"ETXTBSY";
        case ETIMEDOUT:  // 138
            return L"ETIMEDOUT";
        case ELOOP:  // 114
            return L"ELOOP";
        case EPROTOTYPE:  // 136
            return L"EPROTOTYPE";
        case EOVERFLOW:  // 132
            return L"EOVERFLOW";
        default:
            return L"<unknown>";
    }
}

void
Win32ErrnoGetWStr(_In_    const errno_t     errnum,
                  _Inout_ struct Win32WStr *destWStr)
{
    Win32WStrFreeDataOrAbort(destWStr);  // _Inout_ struct Win32WStr *wstr

    const wchar_t *errnoNameWCharArr = StaticGetErrnoName(errnum);  // _In_ const errno_t errnum)

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strerror-strerror-wcserror-wcserror?view=msvc-170
    const wchar_t *errnoWCharArr = _wcserror(errnum);

    Win32WStrSprintf(destWStr,                                   // _Inout_ struct Win32WStr *destWStr
                     L"errno %ls/%d: %ls",                       // _In_    const wchar_t    *format
                     errnoNameWCharArr, errnum, errnoWCharArr);  // _In_    ...
}

void
Win32ErrnoFPutWS(_In_    const errno_t  errnum,
                 _Inout_ FILE          *stream,
                 // @EmptyStringAllowed
                 _In_    const wchar_t *msg)
{
    assert(NULL != stream);
    assert(NULL != msg);

    const wchar_t *errnoNameWCharArr = StaticGetErrnoName(errnum);  // _In_ const errno_t errnum)

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strerror-strerror-wcserror-wcserror?view=msvc-170
    const wchar_t *errnoWCharArr = _wcserror(errnum);

    WIN32_LOGWF(stream,                                     // _In_ FILE          *fp
                L"ERROR: errno %ls/%d: %ls\n",              // _In_ const wchar_t *format
                errnoNameWCharArr, errnum, errnoWCharArr);  // _In_ ...
}

void
Win32ErrnoFPutWSThenAbort(_In_    const errno_t  errnum,
                          _Inout_ FILE          *stream,
                          // @EmptyStringAllowed
                          _In_    const wchar_t *msg)
{
    Win32ErrnoFPutWS(errnum,  // _In_    const errno_t  errnum
                     stream,  // _Inout_ FILE          *stream
                     msg);    // _In_    const wchar_t *msg

    Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

    abort();
}

void
Win32ErrnoFPrintFW(_In_    const errno_t  errnum,
                   _Inout_ FILE          *stream,
                   // @EmptyStringAllowed
                   _In_    const wchar_t *format,
                   _In_    ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);

    Win32ErrnoFPrintFWV(errnum,  // _In_    const errno_t  errnum
                        stream,  // _Inout_ FILE          *stream
                        format,  // _In_    const wchar_t *format
                        ap);     // _In_    va_list        ap
    va_end(ap);
}

void
Win32ErrnoFPrintFWThenAbort(_In_    const errno_t  errnum,
                            _Inout_ FILE          *stream,
                            // @EmptyStringAllowed
                            _In_    const wchar_t *format,
                            _In_    ...)
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap;
    va_start(ap, format);

    Win32ErrnoFPrintFWVThenAbort(errnum,  // _In_    const errno_t  errnum
                                 stream,  // _Inout_ FILE          *stream
                                 format,  // _In_    const wchar_t *format
                                 ap);     // _In_    va_list        ap
    va_end(ap);
}

void
Win32ErrnoFPrintFWV(_In_    const errno_t  errnum,
                    _Inout_ FILE          *stream,
                    // @EmptyStringAllowed
                    _In_    const wchar_t *format,
                    _In_    va_list        ap)
{
    assert(NULL != stream);
    assert(NULL != format);

    const wchar_t *errnoNameWCharArr = StaticGetErrnoName(errnum);  // _In_ const errno_t errnum)

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strerror-strerror-wcserror-wcserror?view=msvc-170
    const wchar_t *errnoWCharArr = _wcserror(errnum);

    // Print prefix, e.g., "2023-01-31 00:51:45.064 +09:00 ERROR: "
    WIN32_LOGW(stream,       // _In_ FILE          *fp
               L"ERROR: ");  // _In_ const wchar_t *msg

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
    va_list ap_copy;
    va_copy(ap_copy, ap);
    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vfprintf-vfprintf-l-vfwprintf-vfwprintf-l?view=msvc-170
    // "If execution is allowed to continue, the functions return -1 and set errno to EINVAL."
    const int strlen = vfwprintf(stream,    // FILE *stream
                                 format,    // const wchar_t *format
                                 ap_copy);  // va_list argptr
    va_end(ap_copy);

    if (-1 == strlen)
    {
        // Ref: https://en.cppreference.com/w/c/error/errno
        // "errno is a preprocessor macro (but see note below) that expands to a thread-local (since C11) modifiable lvalue of type int."
        const int prevErrno = errno;
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strerror-strerror-wcserror-wcserror?view=msvc-170
        const wchar_t *errnoWCharArr2 = _wcserror(prevErrno);
        WIN32_LOGWF(stream,                      // _In_ FILE          *fp
                    L"Errno:%d: %ls\r\n",        // _In_ const wchar_t *format
                    prevErrno, errnoWCharArr2);  // _In_ ...
        return;
    }

    if (strlen > 0)
    {
        fputws(L": ", stream);
    }

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/fprintf-fprintf-l-fwprintf-fwprintf-l?view=msvc-170
    fwprintf(stream,                                     // _In_ FILE *stream
             L"errno %ls/%d: %ls",                       // _In_ const wchar_t    *format
             errnoNameWCharArr, errnum, errnoWCharArr);  // _In_ ...
}

void
Win32ErrnoFPrintFWVThenAbort(_In_    const errno_t  errnum,
                             _Inout_ FILE          *stream,
                             // @EmptyStringAllowed
                             _In_    const wchar_t *format,
                             _In_    va_list        ap)
{
    Win32ErrnoFPrintFWV(errnum,  // _In_    const errno_t  errnum
                        stream,  // _Inout_ FILE          *stream
                        format,  // _In_    const wchar_t *format
                        ap);     // _In_    va_list        ap

    Win32StackTraceFPutSOrAbort(stderr);  // _In_ FILE *stream

    abort();
}

