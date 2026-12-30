#ifndef H_WIN32_COMMON_TEXT
#define H_WIN32_COMMON_TEXT

#include "win32.h"
#include "win32_wstr.h"

/**
 * Calculates the size of text from {@code wstr}.
 *
 * @param drawTextFormat
 *        Zero or more bitwise flags from DrawTextW() parameter {@code format}.
 *        See: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-drawtextw
 *        Useful values:
 *        DT_EXPANDTABS: "Expands tab characters."
 *        DT_SINGLELINE: "Displays text on a single line only. Carriage returns and line feeds do not break the line."
 */
SIZE
Win32TextCalcSize(_In_ HDC                     hDC,
                  _In_ const struct Win32WStr *wstr,
                  _In_ UINT                    drawTextFormat);

#endif  // H_WIN32_COMMON_TEXT

