/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_wstr_file_write.h"
#include "win32_last_error.h"
#include "win32_handle.h"
#include "win32_malloc.h"
#include "win32_assert.h"

bool
Win32WStrFileWriteTry(_In_    const struct Win32WStr *filePathWStr,
//                      _In_    const DWORD             creationDisposition,
                      _In_    const UINT              win32CodePage,
                      // @EmptyStringAllowed
                      _In_    const struct Win32WStr *srcWStr,
                      _Inout_ struct Win32WStr       *errorWStr)
{
    Win32WStrAssertValid(filePathWStr);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(srcWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != errorWStr);

    // Intentional: There are many ways to fail, but only one way to succeed!
    bool result = false;
    char *outputCharArr = NULL;

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew
    const HANDLE hWriteFile = CreateFileW(filePathWStr->arr,      // [in] LPCWSTR lpFileName
                                          GENERIC_WRITE,          // [in] DWORD dwDesiredAccess
                                          0,                      // [in] DWORD dwShareMode
                                          NULL,                   // [in, optional] LPSECURITY_ATTRIBUTES lpSecurityAttributes
                                          CREATE_ALWAYS,          // [in] DWORD dwCreationDisposition
                                          FILE_ATTRIBUTE_NORMAL,  // [in] DWORD dwFlagsAndAttributes
                                          NULL);                  // [in, optional] hTemplateFile
    if (INVALID_HANDLE_VALUE == hWriteFile)
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,           // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,           // _Inout_ struct Win32WStr *errorWStr
                                                      // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: INVALID_HANDLE_VALUE == CreateFileW(lpFileName[%ls], GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL)",
                                 filePathWStr->arr);  // _In_ ...
        goto label_cleanup;
    }

    if (0 == srcWStr->len)
    {
        result = true;
        goto label_cleanup;
    }

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/stringapiset/nf-stringapiset-widechartomultibyte
    // Note: If 'cchWideChar' == -1, then resulting count includes trailing null char.
    const int outputCharArrStrLenPlusNullChar = WideCharToMultiByte(win32CodePage,         // [in] UINT CodePage
                                                                    WC_ERR_INVALID_CHARS,  // [in] DWORD dwFlags
                                                                    srcWStr->arr,          // [in] LPCWCH lpWideCharStr
                                                                    -1,                    // [in] int cchWideChar
                                                                    NULL,                  // [out/opt] LPSTR lpMultiByteStr
                                                                    0,                     // [in] int cbMultiByte
                                                                    NULL,                  // [in/opt] LPCCH lpDefaultChar
                                                                    NULL);                 // [out/opt] LPBOOL lpUsedDefaultChar

    WIN32_ASSERTF(outputCharArrStrLenPlusNullChar >= 0,        // _In_ const bool     assertResult
                  L"outputCharArrStrLenPlusNullChar:%d >= 0",  // _In_ const wchar_t *format
                  outputCharArrStrLenPlusNullChar);            // _In_ ...

    if (0 == outputCharArrStrLenPlusNullChar)
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,       // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,       // _Inout_ struct Win32WStr *errorWStr
                                                  // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: 0 == WideCharToMultiByte(codePage:%u, WC_ERR_INVALID_CHARS, srcWStr->arr, -1, NULL, 0, NULL, NULL)",
                                 win32CodePage);  // _In_    ...
        goto label_cleanup;
    }

    outputCharArr = Win32CAllocOrAbort(outputCharArrStrLenPlusNullChar,  // _In_ const size_t numItem
                                       sizeof(char));                    // _In_ const size_t sizeOfEachItem

    // Note: If 'cchWideChar' == -1, then resulting count includes trailing null char.
    const int outputCharArrStrLenPlusNullChar2 = WideCharToMultiByte(win32CodePage,                    // [in] UINT CodePage
                                                                     WC_ERR_INVALID_CHARS,             // [in] DWORD dwFlags
                                                                     srcWStr->arr,                     // [in] LPCWCH lpWideCharStr
                                                                     -1,                               // [in] int cchWideChar
                                                                     outputCharArr,                    // [out/opt] LPSTR lpMultiByteStr
                                                                     outputCharArrStrLenPlusNullChar,  // [in] int cbMultiByte
                                                                     NULL,                             // [in/opt] LPCCH lpDefaultChar
                                                                     NULL);                            // [out/opt] LPBOOL lpUsedDefaultChar

    WIN32_ASSERTF(outputCharArrStrLenPlusNullChar2 >= 0,        // _In_ const bool     assertResult
                  L"outputCharArrStrLenPlusNullChar2:%d >= 0",  // _In_ const wchar_t *format
                  outputCharArrStrLenPlusNullChar2);            // _In_ ...

    if (0 == outputCharArrStrLenPlusNullChar2)
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,       // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,       // _Inout_ struct Win32WStr *errorWStr
                                                  // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: 0 == WideCharToMultiByte(codePage:%u, WC_ERR_INVALID_CHARS, srcWStr->arr, -1, outputCharArr, outputCharArrStrLenPlusNullChar:%d, NULL, NULL)",
                                 win32CodePage, outputCharArrStrLenPlusNullChar);  // _In_    ...
        goto label_cleanup;
    }

    WIN32_ASSERTF(outputCharArrStrLenPlusNullChar == outputCharArrStrLenPlusNullChar2,           // _In_ const bool     assertResult
                  L"outputCharArrStrLenPlusNullChar:%d == outputCharArrStrLenPlusNullChar2:%d",  // _In_ const wchar_t *format
                  outputCharArrStrLenPlusNullChar, outputCharArrStrLenPlusNullChar2);            // _In_ ...

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-writefile
    DWORD outputStrLen = 0;
    if (!WriteFile(hWriteFile,                           // [in] HANDLE hFile
                   outputCharArr,                        // [in] LPCVOID lpBuffer
                   // -1: Do not write trailing null char
                   outputCharArrStrLenPlusNullChar - 1,  // [in] DWORD nNumberOfBytesToWrite
                   &outputStrLen,                        // [out/opt] LPDWORD lpNumberOfBytesWritten
                   NULL))                                // [in/out/opt] LPOVERLAPPED lpOverlapped
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,  // _Inout_ struct Win32WStr *errorWStr
                                             // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: true != WriteFile(hWriteFile, outputCharArr, nNumberOfBytesToWrite:%d, &outputStrLen, NULL)",
                                 outputCharArrStrLenPlusNullChar - 1);  // _In_ ...
        goto label_cleanup;
    }

    if (((size_t) outputCharArrStrLenPlusNullChar) - 1 != outputStrLen)
    {
        // Intentional: Ignore return value
        Win32WStrTrySprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                            errorWStr,  // _Inout_ struct Win32WStr *errorWStr
                                        // _In_    const wchar_t    *format
                            L"Unexpected failure from Win32 API: WriteFile() tried to write %d bytes, but only wrote %lu bytes",
                            outputCharArrStrLenPlusNullChar - 1, outputStrLen);  // _In_    ...
        goto label_cleanup;
    }

    result = true;

label_cleanup:
    if (INVALID_HANDLE_VALUE != hWriteFile)
    {
        if (false == Win32HandleTryClose(hWriteFile,         // _Inout_ HANDLE            hObject
                                         filePathWStr->arr,  // _In_    const wchar_t    *handleDescription
                                         errorWStr))         // _Inout_ struct Win32WStr *errorStr
        {
            result = false;
        }
    }

    if (NULL != outputCharArr)
    {
        Win32FreeOrAbort((void **) &outputCharArr);  // _Inout_ void **data
    }
    return result;
}

