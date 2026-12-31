/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_icon.h"
#include "win32_assert.h"
#include "win32_last_error.h"

bool
Win32IconTryLoad(_In_opt_ HINSTANCE      hNullableInstance,
                 _In_     const wchar_t *iconName,
                 _Out_    HICON         *hIcon,
                 _In_     FILE          *errorStream)
{
    WIN32_ASSERT(NULL != iconName);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != hIcon);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != errorStream);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-loadiconw
    HICON hIcon2 = LoadIconW(hNullableInstance,  // [in, optional] HINSTANCE hInstance
                             iconName);          // [in]           LPCWSTR   lpIconName
    if (NULL == hIcon2)
    {
        Win32LastErrorTryFPrintFW(errorStream,                   // _In_    FILE          *stream
                                  errorStream,                   // _Inout_ FILE          *errorStream
                                                                 // _In_    const wchar_t *format
                                  L"Unexpected failure from Win32 API: NULL == LoadIconW(hNullableInstance:%p, iconName[%ls])",
                                  hNullableInstance, iconName);  // _In_ ...
        return false;
    }

    *hIcon = hIcon2;
    return true;
}

HICON
Win32IconLoadOrAbort(_In_opt_ HINSTANCE      hNullableInstance,
                     _In_     const wchar_t *iconName)
{
    HICON hIcon = NULL;
    if (false == Win32IconTryLoad(hNullableInstance,  // _In_opt_ HINSTANCE         hNullableInstance
                                  iconName,           // _In_     const wchar_t    *iconName
                                  &hIcon,             // _Out_    HICON            *hIcon
                                  stderr))            // _Out_    struct Win32WStr *errorWStr
    {
        abort();
    }

    return hIcon;
}

bool
Win32IconTryGetDimensions(_In_  HICON  hIcon,
                          _Out_ SIZE  *size,
                          _Out_ FILE  *errorStream)
{
    WIN32_ASSERT(NULL != hIcon);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != size);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != errorStream);  // _In_ const bool assertResult

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-geticoninfo
    ICONINFO ii = {0};
    if (0 == GetIconInfo(hIcon,  // [in]  HICON     hIcon
                         &ii))   // [out] PICONINFO piconinfo
    {
        Win32LastErrorTryFPutWS(errorStream,                                                  // _In_    FILE          *stream
                                L"Unexpected failure from Win32 API: 0 == GetIconInfo(...)",  // _In_    const wchar_t *msg
                                errorStream);                                                 // _Inout_ FILE          *errorStream
        return false;
    }

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmap
    BITMAP bm = {0};
    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-getobject
    const int bmSize = GetObject(ii.hbmMask,  // [in]  HANDLE h
                                 sizeof(bm),  // [in]  int    c
                                 &bm);        // [out] LPVOID pv
    if (0 == bmSize)
    {
        Win32LastErrorTryFPutWS(errorStream,                    // _In_  FILE          *stream
                                L"GetObject(ii.hbmMask, ...)",  // _In_  const wchar_t *msg
                                errorStream);                   // _Out_ FILE          *errorStream
        return false;
    }

    const LONG width = bm.bmWidth;
    const LONG height = (NULL == ii.hbmColor) ? (bm.bmHeight / 2) : bm.bmHeight;

    WIN32_ASSERTF(width > 0 && height > 0,           // _In_ const bool     assertResult
                  L"width:%d > 0 && height:%d > 0",  // _In_ const wchar_t *format
                  width, height);                    // _In_ ... 

    if (NULL != ii.hbmMask)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-deleteobject
        if (0 == DeleteObject(ii.hbmMask))  // [in] HGDIOBJ ho
        {
            Win32LastErrorTryFPutWS(errorStream,                  // _In_  FILE          *stream
                                    L"DeleteObject(ii.hbmMask)",  // _In_  const wchar_t *msg
                                    errorStream);                 // _Out_ FILE          *errorStream
            return false;
        }
    }

    if (NULL != ii.hbmColor)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-deleteobject
        if (0 == DeleteObject(ii.hbmColor))  // [in] HGDIOBJ ho
        {
            Win32LastErrorTryFPutWS(errorStream,                  // _In_  FILE          *stream
                                    L"DeleteObject(ii.hbmColor)",  // _In_  const wchar_t *msg
                                    errorStream);                 // _Out_ FILE          *errorStream
            return false;
        }
    }

    size->cx = width;
    size->cy = height;

    return true;
}

SIZE
Win32IconGetDimensionsOrAbort(_In_ HICON hIcon)
{
    SIZE size = {0};
    if (false == Win32IconTryGetDimensions(hIcon,    // _In_  HICON  hIcon
                                           &size,    // _Out_ SIZE  *size
                                           stderr))  // _Out_ FILE  *errorStream
    {
        abort();
    }

    return size;
}

