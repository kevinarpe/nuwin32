/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_layout.h"
#include "win32_assert.h"
#include "win32_last_error.h"
#include "win32_text.h"
#include "win32_impl.h"
#include <stdio.h>

// extern
const struct Win32WStr WIN32_LAYOUT_FONT_SAMPLE_WSTR =
    WIN32_WSTR_FROM_CONST_LITERAL(L"1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");

// Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-messageboxw
// extern
static const struct Win32WStr BUTTON_TEXT_WSTR_ARR[] = {
    WIN32_WSTR_FROM_CONST_LITERAL(L"OK"),         // 1/IDOK
    WIN32_WSTR_FROM_CONST_LITERAL(L"Cancel"),     // 2/IDCANCEL
    WIN32_WSTR_FROM_CONST_LITERAL(L"&Abort"),     // 3/IDABORT
    WIN32_WSTR_FROM_CONST_LITERAL(L"&Retry"),     // 4/IDRETRY
    WIN32_WSTR_FROM_CONST_LITERAL(L"&Ignore"),    // 5/IDIGNORE
    WIN32_WSTR_FROM_CONST_LITERAL(L"&Yes"),       // 6/IDYES
    WIN32_WSTR_FROM_CONST_LITERAL(L"&No"),        // 7/IDNO
    WIN32_WSTR_FROM_CONST_LITERAL(L"&Close"),     // 8/IDCLOSE
    WIN32_WSTR_FROM_CONST_LITERAL(L"Help"),       // 9/IDHELP
    WIN32_WSTR_FROM_CONST_LITERAL(L"Try Again"),  // 10/IDTRYAGAIN
    WIN32_WSTR_FROM_CONST_LITERAL(L"Continue"),   // 11/IDCONTINUE
};

struct Win32LayoutDefaultButtonSize
Win32LayoutCalcDefaultButtonSize(_In_  HDC   hDC,
                                 _In_  HFONT hFont)
{
    WIN32_ASSERT(NULL != hDC);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != hFont);  // _In_ const bool assertResult

    struct Win32LayoutDefaultButtonSize defaultButtonSize = {0};

    const HGDIOBJ prevHFont = SelectObject(hDC,               // [in] HDC     hdc
                                           (HGDIOBJ) hFont);  // [in] HGDIOBJ h
    if (NULL == prevHFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                  // _In_ FILE          *stream
                                      L"SelectObject(hDC, (HGDIOBJ) hFont)");  // _In_ const wchar_t *msg
    }

    TEXTMETRICW fontMetrics = {0};
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-gettextmetricsw
    if (0 == GetTextMetricsW(hDC,            // [in]  HDC           hdc
                             &fontMetrics))  // [out] LPTEXTMETRICW lptm
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                  // _In_ FILE          *stream
                                      L"GetTextMetricsW(hDC, &fontMetrics)");  // _In_ const wchar_t *msg
    }

    const SIZE fontSampleSize =
        Win32TextCalcSize(hDC,                             // _In_ HDC                     hDC
                          &WIN32_LAYOUT_FONT_SAMPLE_WSTR,  // _In_ const struct Win32WStr *wstr
                          DT_SINGLELINE);                  // _In_ UINT                    drawTextFormat

    // Ref: https://learn.microsoft.com/en-us/previous-versions/ms997619(v=msdn.10)?redirectedfrom=MSDN
    // "One horizontal dialog unit is equal to one-fourth of the average character width for the current system font."
    const int hdialogUnit      =  4;
    // "One vertical dialog unit is equal to one-eighth of an average character height for the current system font."
    const int vdialogUnit      =  8;
    // "The default height for most single-line controls is 14 DLUs."
    const int vbuttonHeightDLU = 14;
    // "Size of Common Dialog Box Controls: Command buttons: Width (DLUs): 50"
    const int hbuttonWidthDLU  = 50;

    // Ex: (930 * 50) / (4 * 62) = 187.5 -> 188
    defaultButtonSize.buttonSize.cx =
        MulDiv(fontSampleSize.cx,                                 // [in] int nNumber
               hbuttonWidthDLU,                                   // [in] int nNumerator
               hdialogUnit * WIN32_LAYOUT_FONT_SAMPLE_WSTR.len);  // [in] int nDenominator

    // local var scope
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdialogbaseunits
        // "For a dialog box that does not use the system font, the base units are
        //  the average width and height, in pixels, of the characters in the dialog's font.
        //  You can use the GetTextMetrics and GetTextExtentPoint32 functions to calculate these values for a selected font."
        // Ex: (15 * 50) / 4 = 187.5 -> 188
        const LONG buttonSize_cx2 =
            MulDiv(fontMetrics.tmAveCharWidth,  // [in] int nNumber
                   hbuttonWidthDLU,             // [in] int nNumerator
                   hdialogUnit);                // [in] int nDenominator

        WIN32_ASSERTF(defaultButtonSize.buttonSize.cx == buttonSize_cx2,           // _In_ const bool     assertResult
                      L"defaultButtonSize.buttonSize.cx:%d == buttonSize_cx2:%d",  // _In_ const wchar_t *format
                      defaultButtonSize.buttonSize.cx, buttonSize_cx2);            // _In_ ...
    }

    // Ex: (33 * 14) / 8 = 58
    defaultButtonSize.buttonSize.cy =
        MulDiv(fontMetrics.tmHeight,  // [in] int nNumber
               vbuttonHeightDLU,      // [in] int nNumerator
               vdialogUnit);          // [in] int nDenominator

    LONG largestTextWidth = 0;
    const size_t arrLen = WIN32_ARRAY_SIZE(BUTTON_TEXT_WSTR_ARR);
    for (size_t i = 0; i < arrLen; ++i)
    {
        // Ex: L"Abort" or L"Retry" or L"OK"
        const struct Win32WStr *wstr = BUTTON_TEXT_WSTR_ARR + i;
        const SIZE size =
            Win32TextCalcSize(hDC,             // _In_ HDC                     hDC
                              wstr,            // _In_ const struct Win32WStr *wstr
                              DT_SINGLELINE);  // _In_ UINT                    drawTextFormat

        if (size.cx > largestTextWidth)
        {
            largestTextWidth = size.cx;
        }
    }

    WIN32_ASSERTF(largestTextWidth < defaultButtonSize.buttonSize.cx,           // _In_ const bool     assertResult
                  L"largestTextWidth:%d < defaultButtonSize.buttonSize.cx:%d",  // _In_ const wchar_t *format
                  largestTextWidth, defaultButtonSize.buttonSize.cx);             // _In_ ...

    defaultButtonSize.minLeftOrRightMargin = (defaultButtonSize.buttonSize.cx - largestTextWidth) / 2;

    const HGDIOBJ origHFont = SelectObject(hDC,                   // [in] HDC     hdc
                                           (HGDIOBJ) prevHFont);  // [in] HGDIOBJ h
    if (NULL == origHFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                      // _In_ FILE          *stream
                                      L"SelectObject(hDC, (HGDIOBJ) prevHFont)");  // _In_ const wchar_t *msg
    }

    return defaultButtonSize;
}

SIZE
Win32LayoutCalcButtonSize(_In_  HDC                                  hDC,
                          _In_  struct Win32WStr                    *buttonLabelWStr,
                          _In_  struct Win32LayoutDefaultButtonSize *defaultButtonSize)
{
    WIN32_ASSERT(NULL != hDC);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != buttonLabelWStr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != defaultButtonSize);  // _In_ const bool assertResult

    const SIZE buttonLabelSize =
        Win32TextCalcSize(hDC,              // _In_ HDC                     hDC
                          buttonLabelWStr,  // _In_ const struct Win32WStr *wstr
                          DT_SINGLELINE);   // _In_ UINT                    drawTextFormat

    const LONG buttonWidth = buttonLabelSize.cx + (2 * defaultButtonSize->minLeftOrRightMargin);

    if (buttonWidth <= defaultButtonSize->buttonSize.cx)
    {
        return defaultButtonSize->buttonSize;
    }
    else
    {
        const SIZE sz = {
            .cx = buttonWidth,
            .cy = defaultButtonSize->buttonSize.cy,
        };
        return sz;
    }
}

