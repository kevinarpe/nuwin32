/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON
#define H_WIN32_COMMON

// https://docs.microsoft.com/en-us/windows/win32/winprog/using-the-windows-headers
// https://docs.microsoft.com/en-us/cpp/porting/modifying-winver-and-win32-winnt

#ifndef UNICODE
#define UNICODE
#endif

// Ref: https://learn.microsoft.com/en-us/cpp/porting/modifying-winver-and-win32-winnt?view=msvc-170
// These two pairs of undef+define: Enable WideCharToMultiByte(WC_ERR_INVALID_CHARS) 
//#undef  WINVER
//#define WINVER _WIN32_WINNT_WIN7
#define WINVER _WIN32_WINNT_WIN10

#undef  _WIN32_WINNT
#define _WIN32_WINNT WINVER

// Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setsystemcursor
// <<For an application to use any of the OCR_ constants, the constant OEMRESOURCE must be defined before the Windows.h header file is included.>>
#define OEMRESOURCE

// Ref: https://stackoverflow.com/questions/11040133/what-does-defining-win32-lean-and-mean-exclude-exactly
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Enable keywords: bool, true, false
// Ref: https://en.cppreference.com/w/c/types/boolean
#include <stdbool.h>

// Length of '\0' (null char) that terminates a C-string, e.g., "abc"
// Intentional: Deeper thinking: I don't like this const.  Our C-strings are always wide, which means L'\0' will be sizeof(wchar_t)
//#define WIN32_LEN_NULL_CHAR 1UL

// Ref: https://learn.microsoft.com/uk-ua/windows-hardware/drivers/ddi/ntstrsafe/nf-ntstrsafe-rtlunicodestringvalidate
// Ref: https://github.com/tpn/winsdk-10/blob/master/Include/10.0.10240.0/km/ntstrsafe.h#L132
#ifndef NTSTRSAFE_UNICODE_STRING_MAX_CCH
// 0xffff / sizeof(wchar_t) -> 65535 / 2 -> 32767.5 -> 32767
#define NTSTRSAFE_UNICODE_STRING_MAX_CCH ((USHRT_MAX) / sizeof(wchar_t))
#endif

// Ref: https://github.com/tpn/winsdk-10/blob/master/Include/10.0.10240.0/um/Richedit.h
#ifndef SES_NOFOCUSLINKNOTIFY
#define SES_NOFOCUSLINKNOTIFY 32
#endif  // SES_NOFOCUSLINKNOTIFY

/**
 * Ref: https://wiki.winehq.org/List_Of_Windows_Messages
 *
 * @param win32Msg
 *        Win32 message ID, e.g., WM_CREATE or 1
 *
 * @return text of Win32 message ID constant, e.g., L"WM_CREATE"
 *         or L"???" if unknown
 */
const wchar_t *
Win32MsgToTextW(const UINT win32Msg);

#endif  // H_WIN32_COMMON

