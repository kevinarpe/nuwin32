/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_LAYOUT
#define H_WIN32_COMMON_LAYOUT

#include "win32_wstr.h"

extern const struct Win32WStr WIN32_LAYOUT_FONT_SAMPLE_WSTR;
    // = WIN32_WSTR_FROM_CONST_LITERAL(L"1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");

struct Win32LayoutDefaultButtonSize
{
    /** Standard push button size according to Win32 design guidelines. */
    SIZE buttonSize;
    /**
     * Minimum left or right margin for a button.  This is calculated as one half of default button width minus the
     * largest text width for all standard message box buttons, e.g., "Yes", "No", "Cancel", etc.
     * To be clear, this margin should be applied twice (left and right) for full button width.
     */
    LONG minLeftOrRightMargin;
};

/**
 * Computes the default button size according to Win32 design guidelines.
 *
 * @param hDC
 *        result of {@link GetDC()}
 *
 * @param hFont
 *        the system default can be loaded via {@code SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, ...)}
 *        and: {@code NONCLIENTMETRICSW.lfMessageFont}
 */
struct Win32LayoutDefaultButtonSize
Win32LayoutCalcDefaultButtonSize(_In_  HDC   hDC,
                                 _In_  HFONT hFont);

/**
 * Computes the recommended size of a button, given its text and default button size.
 *
 * @param hDC
 *        result of {@link GetDC()}
 *
 * @param lpButtonText
 *        text for push button, e.g., {@code L"Help"}
 *        This should not include ampersand (&) for mnemonic character indicator, e.g., {@code L"&Help"}.
 *
 * @param lpDefaultButtonSize
 *        result from {@code Win32LayoutCalcDefaultButtonSize()}
 */
SIZE
Win32LayoutCalcButtonSize(_In_  HDC                                  hDC,
                          _In_  struct Win32WStr                    *buttonLabelWStr,
                          _In_  struct Win32LayoutDefaultButtonSize *defaultButtonSize);

#endif  // H_WIN32_COMMON_LAYOUT

