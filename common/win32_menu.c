/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_menu.h"
#include "win32_assert.h"
#include "win32_text.h"
#include "win32_last_error.h"

void
Win32MenuOwnerDrawInit(_In_  const HWND                 hWnd,
                       _In_  const struct Win32DPI     *dpi,
                       _In_  HFONT                      hFont,
                       _Out_ struct Win32MenuOwnerDraw *ownerDraw)
{
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != dpi);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != hFont);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != ownerDraw);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics
    // "The width of the default menu check-mark bitmap, in pixels."
    // Ex: 21
    const int menuCheckmarkWidth = GetSystemMetrics(SM_CXMENUCHECK);  // [in] int nIndex
    if (0 == menuCheckmarkWidth)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                     // _In_ FILE          *stream
                                      L"0 == GetSystemMetrics(SM_CXMENUCHECK)");  // _In_ const wchar_t *msg
    }

    const int menuCheckmarkScaledWidth = MulDiv(menuCheckmarkWidth,  // [in] int nNumber
                                                dpi->dpi,            // [in] int nNumerator
                                                WIN32_DEFAULT_DPI);  // [in] int nDenominator

    // "The height of a single-line menu bar, in pixels."
    // Ex: 28
    const int menuItemHeight = GetSystemMetrics(SM_CYMENU);  // [in] int nIndex
    // "The height of the default menu check-mark bitmap, in pixels."
    // Ex: 21
    const int menuCheckmarkHeight = GetSystemMetrics(SM_CYMENUCHECK);  // [in] int nIndex

    const int menuItemVerticalTotalMargin = menuItemHeight - menuCheckmarkHeight;

    const int menuItemScaledVerticalTotalMargin = MulDiv(menuItemVerticalTotalMargin,  // [in] int nNumber
                                                         dpi->dpi,                // [in] int nNumerator
                                                         WIN32_DEFAULT_DPI);      // [in] int nDenominator
    ownerDraw->hWnd = hWnd;
    ownerDraw->hFont = hFont;
    ownerDraw->menuCheckmarkScaledWidth = menuCheckmarkScaledWidth;
    ownerDraw->menuItemScaledVerticalTotalMargin = menuItemScaledVerticalTotalMargin;
}

bool
Win32MenuOwnerDrawTryMeasureItem(_In_    const struct Win32MenuOwnerDraw *ownerDraw,
                                 _In_    const struct Win32WStr          *menuItemTextWStr,
                                 _In_    const bool                       isTopLevelMenuItem,
                                 _Inout_ MEASUREITEMSTRUCT               *measureItem)
{
    WIN32_ASSERT(NULL != ownerDraw);  // _In_ const bool assertResult
    Win32WStrAssertValid(menuItemTextWStr);  // _In_  const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != measureItem);  // _In_ const bool assertResult

    if (ODT_MENU != measureItem->CtlType)
    {
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdc
    const HDC hDC = GetDC(ownerDraw->hWnd);  // [in] HWND hWnd
    if (NULL == hDC)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                      // _In_ FILE          *stream
                                      L"GetDC(ownerDraw->hWnd)");  // _In_ const wchar_t *msg
    } 
    
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-selectobject
    const HFONT hPrevFont = (HFONT) SelectObject(hDC,                          // [in] HDC      hdc
                                                 (HGDIOBJ) ownerDraw->hFont);  // [in] HGDIOBJ h

    if (NULL == hPrevFont || HGDI_ERROR == hPrevFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                      // _In_ FILE          *stream
                                      L"NULL|HGDI_ERROR == SelectObject(hDC, ownerDraw->hFont)");  // _In_ const wchar_t *msg
    } 

    const SIZE size =
        Win32TextCalcSize(hDC,                    // _In_ HDC                     hDC
                          menuItemTextWStr,       // _In_ const struct Win32WStr *wstr
                          (UINT) (                // _In_ UINT                    drawTextFormat
                              DT_SINGLELINE
                              | DT_EXPANDTABS));
    
    measureItem->itemWidth = size.cx;
    if (false == isTopLevelMenuItem)
    {
        measureItem->itemWidth += ownerDraw->menuCheckmarkScaledWidth;
    }

    measureItem->itemHeight = size.cy + ownerDraw->menuItemScaledVerticalTotalMargin;
// TODO: If top-level, do we need to cap @ GetSystemMetrics(SM_CYMENU)?

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-releasedc
    if (0 == ReleaseDC(ownerDraw->hWnd,  // [in] HWND hWnd
                       hDC))             // [in] HDC  hDC
    {
        Win32LastErrorFPutWSThenAbort(stderr,                               // _In_ FILE          *stream
                                      L"ReleaseDC(ownerDraw->hWnd, hDC)");  // _In_ const wchar_t *msg
    }

    return true;
}

bool
Win32MenuOwnerDrawTryDrawItem(_In_ const struct Win32MenuOwnerDraw *ownerDraw,
                              _In_ const struct Win32WStr          *menuItemTextWStr,
                              _In_ const bool                       isTopLevelMenuItem,
                              _In_ const DRAWITEMSTRUCT            *drawItem)
{
    WIN32_ASSERT(NULL != ownerDraw);  // _In_ const bool assertResult
    Win32WStrAssertValid(menuItemTextWStr);  // _In_  const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != drawItem);  // _In_ const bool assertResult

    if (ODT_MENU != drawItem->CtlType)
    {
        return false;
    }

    const bool isDisabledAndGrayed = (0 != (drawItem->itemState & ODS_DISABLED))
                                  && (0 != (drawItem->itemState & ODS_GRAYED));

    const bool isSelectedOrMouseOver = 0 != (drawItem->itemState & (ODS_SELECTED | ODS_HOTLIGHT));

    const int bgSysColorIndex = isSelectedOrMouseOver
        ? (isTopLevelMenuItem ? COLOR_MENUHILIGHT : COLOR_HIGHLIGHT)
        : (isTopLevelMenuItem ? COLOR_MENUBAR : COLOR_MENU);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolorbrush
    // Ref(nIndex): https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor
// TODO: Cache this value in struct Layout 
    HBRUSH hBrush = GetSysColorBrush(bgSysColorIndex);  // [in] int nIndex
    if (NULL == hBrush)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,                                   // _In_ FILE          *stream
                                        L"GetSysColorBrush(bgSysColorIndex:%d)",  // _In_ const wchar_t *format
                                        bgSysColorIndex);                         // _In_ ...
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-fillrect
    if (0 == FillRect(drawItem->hDC,      // [in] HDC         hDC
                      &drawItem->rcItem,  // [in] const RECT *lprc
                      hBrush))            // [in] HBRUSH      hbr
    {
        Win32LastErrorFPutWSThenAbort(stderr,                            // _In_ FILE          *stream
                                      L"FillRect(drawItem->hDC, ...)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-setbkmode
    if (0 == SetBkMode(drawItem->hDC,  // [in] HDC hdc
                       // "Background is *NOT* filled with the current background color before the text is drawn."
                       TRANSPARENT))   // [in] int mode
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                     // _In_ FILE          *stream
                                      L"SetBkMode(drawItem->hDC, TRANSPARENT)");  // _In_ const wchar_t *msg
    }

    const int textSysColorIndex =
        isDisabledAndGrayed ? COLOR_GRAYTEXT : isSelectedOrMouseOver ? COLOR_HIGHLIGHTTEXT : COLOR_MENUTEXT;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor
    const COLORREF textSysColor = GetSysColor(textSysColorIndex);  // [in] int nIndex

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-settextcolor
    if (CLR_INVALID == SetTextColor(drawItem->hDC,  // [in] HDC      hdc
                                    textSysColor))  // [in] COLORREF color
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                        // _In_ FILE          *stream
                                      L"CLR_INVALID == SetTextColor(drawItem->hDC, textSysColor)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-selectobject
    HFONT hPrevFont = (HFONT) SelectObject(drawItem->hDC,                 // [in] HDC      hdc
                                           (HGDIOBJ) ownerDraw->hFont);  // [in] HGDIOBJ h

    if (NULL == hPrevFont || HGDI_ERROR == hPrevFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                                 // _In_ FILE          *stream
                                      L"NULL|HGDI_ERROR == SelectObject(drawItem->hDC, ownerDraw->hFont)");  // _In_ const wchar_t *msg
    }

    RECT rcText = drawItem->rcItem;
    if (false == isTopLevelMenuItem)
    {
        rcText.left += ownerDraw->menuCheckmarkScaledWidth;
    }

    const UINT drawTextFormat = DT_SINGLELINE
                              | DT_EXPANDTABS
                              | DT_VCENTER
                              | (isTopLevelMenuItem ? DT_CENTER : DT_LEFT);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-drawtextw
    if (0 == DrawTextW(drawItem->hDC,          // [in]      HDC     hdc
                       menuItemTextWStr->arr,  // [in, out] LPCWSTR lpchText
                       menuItemTextWStr->len,  // [in]      int     cchText
                       &rcText,                // [in, out] LPRECT  lprc
                       drawTextFormat))        // [in]      UINT    format
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                  // _In_ FILE          *stream
                                      L"0 == DrawTextW(drawItem->hDC, ...)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-selectobject
    HFONT hPrevFont2 = (HFONT) SelectObject(drawItem->hDC,        // [in] HDC      hdc
                                           (HGDIOBJ) hPrevFont);  // [in] HGDIOBJ h
    if (NULL == hPrevFont2 || HGDI_ERROR == hPrevFont2)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                         // _In_ FILE          *stream
                                      L"NULL|HGDI_ERROR == SelectObject(drawItem->hDC, hPrevFont)");  // _In_ const wchar_t *msg
    }

    return true;
}

