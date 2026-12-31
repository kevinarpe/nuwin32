/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_monitor.h"
#include "win32_assert.h"
#include "win32_last_error.h"

void
Win32MonitorGetInfoForPrimary(_Out_ struct Win32MonitorInfo *info)
{
    WIN32_ASSERT(NULL != info);  // _In_ const bool assertResult

    const POINT zeroZeroPoint = { .x = 0, .y = 0 };

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-monitorfrompoint
    const HMONITOR hPrimaryMonitor = MonitorFromPoint(zeroZeroPoint,              // [in] POINT pt
                                                      MONITOR_DEFAULTTOPRIMARY);  // [in] DWORD dwFlags
    if (NULL == hPrimaryMonitor)
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                               // _In_ const wchar_t *msg
                                      L"Win32MonitorGetInfoForPrimary: NULL == MonitorFromPoint(ptZeroZero, MONITOR_DEFAULTTOPRIMARY)");
    }

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-monitorinfo
    MONITORINFO mi = { .cbSize = sizeof(MONITORINFO) };

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getmonitorinfow
    if (!GetMonitorInfo(hPrimaryMonitor, &mi))
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                               // _In_ const wchar_t *msg
                                      L"Win32MonitorGetInfoForPrimary: GetMonitorInfo(hPrimaryMonitor, &mi)");
    }

    info->zeroZeroPoint = zeroZeroPoint;
    info->hMonitor      = hPrimaryMonitor;
    info->monitorInfo   = mi;
}

