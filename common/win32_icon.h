#ifndef H_WIN32_COMMON_ICON
#define H_WIN32_COMMON_ICON

#include "win32_wstr.h"
#include <stdio.h>

bool
Win32IconTryLoad(_In_opt_ HINSTANCE      hNullableInstance,
                 _In_     const wchar_t *iconName,
                 _Out_    HICON         *hIcon,
                 _In_     FILE          *errorStream);

HICON
Win32IconLoadOrAbort(_In_opt_ HINSTANCE      hNullableInstance,
                     _In_     const wchar_t *iconName);

bool
Win32IconTryGetDimensions(_In_  HICON  hIcon,
                          _Out_ SIZE  *size,
                          _In_  FILE  *errorStream);

SIZE
Win32IconGetDimensionsOrAbort(_In_ HICON hIcon);

#endif  // H_WIN32_COMMON_ICON

