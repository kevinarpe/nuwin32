/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_handle.h"
#include "win32_last_error.h"

bool
Win32HandleTryClose(_Inout_ HANDLE            hObject,
                    _In_    const wchar_t    *handleDescription,
                    _Inout_ struct Win32WStr *errorWStr)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-closehandle
    const BOOL b = CloseHandle(hObject);  // [in] HANDLE hObject
    if (FALSE == b)
    {
        if (false == Win32LastErrorTrySprintf(errorWStr,           // _Inout_ struct Win32WStr *destWStr
                                              errorWStr,           // _Inout_ struct Win32WStr *errorWStr
                                                                   // _In_    const wchar_t    *format
                                              L"Unexpected failure from Win32 API: FALSE == CloseHandle(hReadFile[%ls])",
                                              handleDescription))  // _In_ ...
        {
            // This is a useless if..then block, but it is explicit.
            return false;
        }
        return false;
    }

    return true;
}

