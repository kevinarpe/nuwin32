#ifndef H_WIN32_COMMON_HANDLE
#define H_WIN32_COMMON_HANDLE

#include "win32.h"
#include "win32_wstr.h"

bool
Win32HandleTryClose(_Inout_ HANDLE            hObject,
                    _In_    const wchar_t    *handleDescription,
                    _Inout_ struct Win32WStr *errorWStr);

#endif  // H_WIN32_COMMON_HANDLE

