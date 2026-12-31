/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_wchar_arr.h"
#include "win32_assert.h"
#include "win32_last_error.h"

void
Win32WCharArrCopy(// @EmptyStringAllowed
                  _Out_ wchar_t       *destWCharArr,
                  _In_  const size_t   destWCharArrLenPlusNullChar,
                  // @EmptyStringAllowed
                  _In_  const wchar_t *srcWCharArr,
                  _In_  const size_t   srcWCharCount)
{
    WIN32_ASSERT(NULL != destWCharArr);  // _In_ const bool assertResult

    WIN32_ASSERTF(destWCharArrLenPlusNullChar >= 1,         // _In_ const bool     assertResult
                  L"destWCharArrLenPlusNullChar >= 1:%zu",  // _In_ const wchar_t *format
                  destWCharArrLenPlusNullChar);             // _In_ ...

    WIN32_ASSERT(NULL != srcWCharArr);

    WIN32_ASSERTF(srcWCharCount <= SIZE_MAX - 1,             // _In_ const bool     assertResult
                  L"srcWCharCount:%zu <= SIZE_MAX - 1:%zu",  // _In_ const wchar_t *format
                  srcWCharCount, SIZE_MAX - 1);              // _In_ ...

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strncpy-s-strncpy-s-l-wcsncpy-s-wcsncpy-s-l-mbsncpy-s-mbsncpy-s-l?view=msvc-170
    const errno_t e = wcsncpy_s(destWCharArr,                 // wchar_t *strDest
                                destWCharArrLenPlusNullChar,  // size_t numberOfElements
                                srcWCharArr,                  // const wchar_t *strSource
                                srcWCharCount);               // size_t count
    if (0 != e)
    {
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strerror-strerror-wcserror-wcserror?view=msvc-170
        const wchar_t *errWCharArr = _wcserror(e);  // int errnum
        Win32LastErrorFPrintFWOrAbort(stderr,  // _In_ FILE          *lpStream,
                                               // _In_ const wchar_t *format,
                                      L"Fatal error: wcsncpy_s(destWCharArr, destWCharArrLenPlusNullChar:%zu, srcWCharArr[%ls], srcWCharCount:%zu) -> error_t:%d: [%ls]",
                                               // _In_ ...
                                      destWCharArrLenPlusNullChar, srcWCharArr, srcWCharCount, e, errWCharArr);
    }
}

