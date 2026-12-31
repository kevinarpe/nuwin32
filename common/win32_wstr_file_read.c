/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_wstr_file_read.h"
#include "win32_last_error.h"
#include "win32_handle.h"
#include "win32_malloc.h"
#include "win32_assert.h"

static const char CHAR_x00 = (char) 0x00;
static const char CHAR_xEF = (char) 0xEF;
static const char CHAR_xBB = (char) 0xBB;
static const char CHAR_xBF = (char) 0xBF;
static const char CHAR_xFE = (char) 0xFE;
static const char CHAR_xFF = (char) 0xFF;

bool
Win32WStrFileReadTry(_In_  const struct Win32WStr *filePathWStr,
                     _In_  const UINT              win32CodePage,
                     _Out_ struct Win32WStr       *destWStr,
                     _Out_ struct Win32WStr       *errorWStr)
{
    Win32WStrAssertValid(filePathWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(0 != win32CodePage);  // _In_ const bool assertResult
    Win32WStrFreeDataOrAbort(destWStr);  // _Inout_ struct Win32WStr *wstr
    Win32WStrAssertValid(errorWStr);  // _In_ const struct Win32WStr *wstr

    // Intentional: There are many ways to fail, but only one way to succeed!
    bool result = false;
    char *inputCharArr = NULL;

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew
    const HANDLE hReadFile = CreateFileW(filePathWStr->arr,      // [in] LPCWSTR lpFileName
                                         GENERIC_READ,           // [in] DWORD dwDesiredAccess
                                         FILE_SHARE_READ,        // [in] DWORD dwShareMode
                                         NULL,                   // [in, optional] LPSECURITY_ATTRIBUTES lpSecurityAttributes
                                         OPEN_EXISTING,          // [in] DWORD dwCreationDisposition
                                         FILE_ATTRIBUTE_NORMAL,  // [in] DWORD dwFlagsAndAttributes
                                         NULL);                  // [in, optional] hTemplateFile
    if (INVALID_HANDLE_VALUE == hReadFile)
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,           // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,           // _Inout_ struct Win32WStr *errorWStr
                                                      // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: INVALID_HANDLE_VALUE == CreateFileW(lpFileName[%ls], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL)",
                                 filePathWStr->arr);  // _In_ ...
        goto label_cleanup;
    }

    // Intentional: Do not support files greater than 4GB.
    DWORD *highFileSize = NULL;
    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfilesize
    const DWORD fileSize = GetFileSize(hReadFile, highFileSize);
    if (INVALID_FILE_SIZE == fileSize)
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,           // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,           // _Inout_ struct Win32WStr *errorWStr
                                                      // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: INVALID_FILE_SIZE == GetFileSize(hReadFile[%ls], highFileSize:NULL)",
                                 filePathWStr->arr);  // _In_ ...
        goto label_cleanup;
    }

    if (0 == fileSize)
    {
        // Above, Win32WStrFreeDataOrAbort(destWStr) was called.  Thus, destWStr has zero length.
        result = true;
        goto label_cleanup;
    }

    // +1 for trailing NULL char
    inputCharArr = Win32CAllocOrAbort(1 + fileSize,   // _In_ const size_t numItem
                                      sizeof(char));  // _In_ const size_t sizeOfEachItem

    DWORD inputStrLen = 0;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-readfile
    if (!ReadFile(hReadFile,     // [in]                HANDLE       hFile
                  inputCharArr,  // [out]               LPVOID       lpBuffer
                  fileSize,      // [in]                DWORD        nNumberOfBytesToRead
                  &inputStrLen,  // [out, optional]     LPDWORD      lpNumberOfBytesRead
                  NULL))         // [in, out, optional] LPOVERLAPPED lpOverlapped
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,           // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,           // _Inout_ struct Win32WStr *errorWStr
                                                      // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: true != ReadFile(hReadFile, inputCharArr, fileSize:%lu, &inputStrLen, NULL)",
                                 filePathWStr->arr);  // _In_ ...
        goto label_cleanup;
    }

    if (fileSize != inputStrLen)
    {
        // Intentional: Ignore return value
        Win32WStrTrySprintf(errorWStr,               // _Inout_ struct Win32WStr *destWStr
                            errorWStr,               // _Inout_ struct Win32WStr *errorWStr
                                                     // _In_    const wchar_t    *format
                            L"Unexpected failure from Win32 API: ReadFile() tried to read %lu bytes, but only read %lu bytes",
                            fileSize, inputStrLen);  // _In_    ...
        goto label_cleanup;
    }

    // Note: "BOM" == byte order mark
    // Ref: https://docs.microsoft.com/en-us/windows/win32/intl/using-byte-order-marks
    char *inputCharArrAfterBOM = inputCharArr;

    if (fileSize >= 3
        && CHAR_xEF == inputCharArr[0]
        && CHAR_xBB == inputCharArr[1]
        && CHAR_xBF == inputCharArr[2])
    {
        inputCharArrAfterBOM += 3;  // Skip UTF-8 BOM
    }
    else if (fileSize >= 2
             && CHAR_xFF == inputCharArr[0]
             && CHAR_xFE == inputCharArr[1])
    {
        const struct Win32WStr srcWStr =
            WIN32_WSTR_FROM_CONST_LITERAL(L"UTF-16LE (little endian) byte order mark (BOM) is not supported");

        Win32WStrCopyWStrData(errorWStr,                      // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              &srcWStr);                      // _In_    const struct Win32WStr    *srcWStr
        goto label_cleanup;
    }
    else if (fileSize >= 2
             && CHAR_xFE == inputCharArr[0]
             && CHAR_xFF == inputCharArr[1])
    {
        const struct Win32WStr srcWStr =
            WIN32_WSTR_FROM_CONST_LITERAL(L"UTF-16BE (big endian) byte order mark (BOM) is not supported");

        Win32WStrCopyWStrData(errorWStr,                      // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              &srcWStr);                      // _In_    const struct Win32WStr    *srcWStr
        goto label_cleanup;
    }
    else if (fileSize >= 4
             && CHAR_xFF == inputCharArr[0]
             && CHAR_xFE == inputCharArr[1]
             && CHAR_x00 == inputCharArr[2]
             && CHAR_x00 == inputCharArr[3])
    {
        const struct Win32WStr srcWStr =
            WIN32_WSTR_FROM_CONST_LITERAL(L"UTF-32LE (little endian) byte order mark (BOM) is not supported");

        Win32WStrCopyWStrData(errorWStr,                      // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              &srcWStr);                      // _In_    const struct Win32WStr    *srcWStr
        goto label_cleanup;
    }
    else if (fileSize >= 4
             && CHAR_x00 == inputCharArr[0]
             && CHAR_x00 == inputCharArr[1]
             && CHAR_xFF == inputCharArr[2]
             && CHAR_xFE == inputCharArr[3])
    {
        const struct Win32WStr srcWStr =
            WIN32_WSTR_FROM_CONST_LITERAL(L"UTF-32BE (big endian) byte order mark (BOM) is not supported");

        Win32WStrCopyWStrData(errorWStr,                      // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              &srcWStr);                      // _In_    const struct Win32WStr    *srcWStr
        goto label_cleanup;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/stringapiset/nf-stringapiset-multibytetowidechar
    // Ref: https://stackoverflow.com/a/6693107/257299
    // Note: If 'cbMultiByte' == -1, then resulting count includes trailing null char.
    const int outputWCharArrStrLenPlusNullChar = MultiByteToWideChar(win32CodePage,         // [in] UINT codePage
                                                                     MB_ERR_INVALID_CHARS,  // [in] DWORD dwFlags
                                                                     inputCharArrAfterBOM,  // [in] char *lpMultiByteStr
                                                                     -1,                    // [in] int cbMultiByte
                                                                     NULL,                  // [out/opt] wchar_t *lpWideCharStr
                                                                     0);                    // [in] int cchWideChar

    WIN32_ASSERTF(outputWCharArrStrLenPlusNullChar >= 0,        // _In_ const bool     assertResult
                  L"outputWCharArrStrLenPlusNullChar:%d >= 0",  // _In_ const wchar_t *format
                  outputWCharArrStrLenPlusNullChar);            // _In_ ...

    if (0 == outputWCharArrStrLenPlusNullChar)
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,       // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,       // _Inout_ struct Win32WStr *errorWStr
                                                  // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: 0 == MultiByteToWideChar(codePage:%u, MB_ERR_INVALID_CHARS, inputCharArrAfterBOM, -1, NULL, 0)",
                                 win32CodePage);  // _In_    ...
        goto label_cleanup;
    }

    wchar_t *outputWCharArr = Win32CAllocOrAbort(outputWCharArrStrLenPlusNullChar,  // _In_ const size_t numItem
                                                 sizeof(wchar_t));            // _In_ const size_t sizeOfEachItem

    // Note: If 'cbMultiByte' == -1, then resulting lpWCharArr includes trailing null char.
    const int outputWCharArrStrLenPlusNullChar2 = MultiByteToWideChar(win32CodePage,                      // [in] UINT codePage
                                                                      MB_ERR_INVALID_CHARS,               // [in] DWORD dwFlags
                                                                      inputCharArrAfterBOM,               // [in] char *lpMultiByteStr
                                                                      -1,                                 // [in] int cbMultiByte
                                                                      outputWCharArr,                     // [out/opt] wchar_t *lpWideCharStr
                                                                      outputWCharArrStrLenPlusNullChar);  // [in] int cchWideChar

    WIN32_ASSERTF(outputWCharArrStrLenPlusNullChar2 >= 0,        // _In_ const bool     assertResult
                  L"outputWCharArrStrLenPlusNullChar2:%d >= 0",  // _In_ const wchar_t *format
                  outputWCharArrStrLenPlusNullChar2);            // _In_ ...

    if (0 == outputWCharArrStrLenPlusNullChar2)
    {
        // Intentional: Ignore return value
        Win32LastErrorTrySprintf(errorWStr,       // _Inout_ struct Win32WStr *destWStr
                                 errorWStr,       // _Inout_ struct Win32WStr *errorWStr
                                                  // _In_    const wchar_t    *format
                                 L"Unexpected failure from Win32 API: 0 == MultiByteToWideChar(codePage:%u, MB_ERR_INVALID_CHARS, inputCharArrAfterBOM, -1, outputWCharArr, outputWCharArrStrLenPlusNullChar:%d)",
                                 win32CodePage, outputWCharArrStrLenPlusNullChar);  // _In_    ...
        goto label_cleanup;
    }

    WIN32_ASSERTF(outputWCharArrStrLenPlusNullChar == outputWCharArrStrLenPlusNullChar2,           // _In_ const bool     assertResult
                  L"outputWCharArrStrLenPlusNullChar:%d == outputWCharArrStrLenPlusNullChar2:%d",  // _In_ const wchar_t *format
                  outputWCharArrStrLenPlusNullChar, outputWCharArrStrLenPlusNullChar2);            // _In_ ...

    destWStr->arr = outputWCharArr;
    // -1 to remove trailing null char
    destWStr->len = outputWCharArrStrLenPlusNullChar2 - 1;

    result = true;

label_cleanup:
    if (INVALID_HANDLE_VALUE != hReadFile)
    {
        if (false == Win32HandleTryClose(hReadFile,          // _Inout_ HANDLE            hObject
                                         filePathWStr->arr,  // _In_    const wchar_t    *handleDescription
                                         errorWStr))         // _Inout_ struct Win32WStr *errorStr
        {
            result = false;
        }
    }

    if (NULL != inputCharArr)
    {
        Win32FreeOrAbort((void **) &inputCharArr);  // _Inout_ void **data
    }
    return result;
}

