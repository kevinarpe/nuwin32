/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_dpi.h"
#include "win32_assert.h"
#include "win32_last_error.h"
#include "win32_log.h"

// Ref: https://learn.microsoft.com/en-us/windows/win32/learnwin32/dpi-and-device-independent-pixels
// "In typography, the size of type is measured in units called points. One point equals 1/72 of an inch."
// extern
const int WIN32_POINTS_PER_INCH = 72;

// extern
const UINT WIN32_DEFAULT_DPI = USER_DEFAULT_SCREEN_DPI;

// extern
const struct Win32DPI WIN32_DPI_INIT =
    {
        .dpiAwareness = DPI_AWARENESS_INVALID,
        .dpi          = 0,
    };

// Ref: https://learn.microsoft.com/en-us/windows/win32/api/windef/ne-windef-dpi_awareness
static const wchar_t *STATIC_DPI_AWARENESS_TO_WCHAR_ARR_MAP[] = {
    L"DPI_AWARENESS_INVALID",            // -1
    L"DPI_AWARENESS_UNAWARE",            // 0
    L"DPI_AWARENESS_SYSTEM_AWARE",       // 1
    L"DPI_AWARENESS_PER_MONITOR_AWARE",  // 2
};

static const wchar_t *
StaticToWCharArr(const DPI_AWARENESS dpiAwareness)
{
    const wchar_t *x = STATIC_DPI_AWARENESS_TO_WCHAR_ARR_MAP[1 + dpiAwareness];
    return x;
}

void
Win32DPIGet(_Inout_ struct Win32DPI *dpi,
            _In_    const HWND       hWnd)
{
    WIN32_ASSERT(NULL != dpi);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult

    // Ref: https://github.com/microsoft/Windows-classic-samples/blob/main/Samples/DPIAwarenessPerWindow/client/DpiAwarenessContext.cpp#L241
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getthreaddpiawarenesscontext
    const DPI_AWARENESS_CONTEXT dpiCx = GetThreadDpiAwarenessContext();

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getawarenessfromdpiawarenesscontext
    const DPI_AWARENESS dpiAwareness = GetAwarenessFromDpiAwarenessContext(dpiCx);

    if (DPI_AWARENESS_INVALID == dpiAwareness)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,                  // _In_ FILE          *stream
                                                                 // _In_ const wchar_t *format
                                        L"Win32DPIGet: DPI_AWARENESS_INVALID[%d] == GetAwarenessFromDpiAwarenessContext(...)",
                                        DPI_AWARENESS_INVALID);  // ...
    }

    // Default: 96, but frequently higher for 4K montiors, e.g., 144
    UINT dpiVal = -1;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windef/ne-windef-dpi_awareness
    switch (dpiAwareness)
    {
        case DPI_AWARENESS_UNAWARE:
        case DPI_AWARENESS_SYSTEM_AWARE:
        {
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdpiforsystem
            dpiVal = GetDpiForSystem();
            break;
        }
        case DPI_AWARENESS_PER_MONITOR_AWARE:
        {
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdpiforwindow
            dpiVal = GetDpiForWindow(hWnd);  // [in] HWND hwnd
            if (0 == dpiVal)
            {
                Win32LastErrorFPrintFWThenAbort(stderr,               // _In_ FILE          *stream
                                                                      // _In_ const wchar_t *format
                                                L"Win32DPIGet: DPI_AWARENESS:%d, 0 == GetDpiForWindow(hWnd:%p): Invalid HWND",
                                                dpiAwareness, hWnd);  // ...
            }
            break;
        }
        default:
        {
            Win32LastErrorFPrintFWThenAbort(stderr,         // _In_ FILE          *stream
                                                            // _In_ const wchar_t *format
                                            L"Win32DPIGet: Unknown DPI_AWARENESS:%d == GetAwarenessFromDpiAwarenessContext(...)",
                                            dpiAwareness);  // ...
        }
    }

    if (dpiAwareness != dpi->dpiAwareness || dpiVal != dpi->dpi)
    {
        WIN32_DEBUG_LOGWF(stdout, L"INFO: Win32DPIGet: DPI_AWARENESS dpiAwareness: %d/%ls->%d/%ls, UINT dpi: %u->%u\n",
                          dpi->dpiAwareness, StaticToWCharArr(dpi->dpiAwareness),
                          dpiAwareness, StaticToWCharArr(dpiAwareness),
                          dpi->dpi, dpiVal);
    }
    dpi->dpiAwareness = dpiAwareness;
    dpi->dpi          = dpiVal;
}

