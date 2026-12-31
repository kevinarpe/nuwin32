/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_DPI
#define H_WIN32_COMMON_DPI

#include "win32.h"

// Ref: https://learn.microsoft.com/en-us/windows/win32/learnwin32/dpi-and-device-independent-pixels
// "In typography, the size of type is measured in units called points. One point equals 1/72 of an inch."
extern const int WIN32_POINTS_PER_INCH;  // = 72;

extern const UINT WIN32_DEFAULT_DPI;  // = USER_DEFAULT_SCREEN_DPI;

struct Win32DPI
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windef/ne-windef-dpi_awareness
    DPI_AWARENESS dpiAwareness;
    // Note: Default is 96 (100% scaling): #define USER_DEFAULT_SCREEN_DPI ...
    UINT          dpi;
};

extern const struct Win32DPI WIN32_DPI_INIT;  /* =
    {
        .dpiAwareness = DPI_AWARENESS_INVALID,
        .dpi          = 0,
    }; */

/**
 * Retrieves {@link DPI_AWARENESS} and DPI (system or monitor for {@code hWnd}).
 *
 * @param lpDpi
 *        struct must be initailised with {@link WIN32_DPI_INIT},
 *        e.g., {@code struct Win32DPI win32Dpi = WIN32_DPI_INIT;}
 *
 * @param hWnd
 *        when {@link DPI_AWARENESS_PER_MONITOR_AWARE}, then call {@link GetDpiForWindow(HWND)}
 */
void
Win32DPIGet(_Inout_ struct Win32DPI *dpi,
            _In_    const HWND       hWnd);

#endif  // H_WIN32_COMMON_DPI

