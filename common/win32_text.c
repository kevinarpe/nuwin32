/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_text.h"
#include "win32_assert.h"
#include "win32_rect.h"
#include "win32_last_error.h"

SIZE
Win32TextCalcSize(_In_ HDC                     hDC,
                  _In_ const struct Win32WStr *wstr,
                  _In_ UINT                    drawTextFormat)
{
    WIN32_ASSERT(NULL != hDC);  // _In_ const bool assertResult
    Win32WStrAssertValid(wstr);  // const struct Win32WStr *wstr

    // About DrawText() vs GetTextExtentPoint32W():
    // Ref: https://stackoverflow.com/questions/1126730/how-to-find-the-width-of-a-string-in-pixels-in-win32
    // Ref: https://microsoft.public.win32.programmer.ui.narkive.com/3gYbozuW/any-differences-between-drawtext-and-gettextextentpoint32

    RECT rect = {0};

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-drawtextw
    if (0 == DrawTextW(hDC,        // [in]      HDC     hdc
                       wstr->arr,  // [in, out] LPCWSTR lpchText
                       wstr->len,  // [in]      int     cchText
                       &rect,      // [in, out] LPRECT  lprc
                       (UINT) (    // [in]      UINT    format
                           DT_CALCRECT  // "Determines the width and height of the rectangle.
                                        //  If there is only one line of text, DrawText modifies the right side of the rectangle
                                        //  so that it bounds the last character in the line.
                                        //  DrawText returns the height of the formatted text but does not draw the text."
                           | drawTextFormat)))
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                 // _In_ FILE *stream
                                                    // _In_ const wchar_t *format 
            L"DrawText(hDC, wstr->arr[%ls], wstr->len[%zd], &rect, DT_CALCRECT | drawTextFormat:%u)",
            wstr->arr, wstr->len, drawTextFormat);  // ...
    }

    const SIZE size = {
        .cx = Win32RectGetWidth(rect),  // _In_ const RECT r
        .cy = Win32RectGetHeight(rect),  // _In_ const RECT r
    };
    return size;
}

