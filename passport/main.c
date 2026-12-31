#include "config.h"
#include "win32_impl.h"
#include "win32_assert.h"
#include "win32_last_error.h"
#include "win32_log.h"
#include "win32_dpi.h"
#include "win32_monitor.h"
#include "win32_rect.h"
#include "win32_text.h"
#include "win32_window_handle.h"
#include "win32_clipboard.h"
#include "win32_focus.h"
#include "win32_message_box.h"
#include "win32_errno.h"
#include "win32_menu.h"
#include "win32_api_macro.h"
#include <stdio.h>
#include <commctrl.h>
#include <windowsx.h>  // required for GET_X/Y_LPARAM()
#include <uxtheme.h>
#include <richedit.h>
#include <shellapi.h>

// Common types:
// See: https://en.cppreference.com/w/c/types/integer -> Format macro constants
// Ref: https://learn.microsoft.com/en-us/windows/win32/winprog/windows-data-types
// WORD     : 16-bit unsigned int
// DWORD    : 32-bit unsigned int
// UINT     : 32-bit unsigned int
// LONG     : 32-bit   signed int
// HRESULT  : 32-bit   signed int
// WPARAM   : 64-bit unsigned long long int
// DWORD_PTR: 64-bit unsigned long long int
// UINT_PTR : 64-bit unsigned long long int
// LPARAM   : 64-bit   signed long long int
// LRESULT  : 64-bit   signed long long int

#define MACRO_APP_CAPTIONW L"Passport: Password Helper"
const struct Win32WStr APP_CAPTION_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(MACRO_APP_CAPTIONW);

enum {
    CUSTOM_WM_OPEN_JSON_CONFIG_DONE = WM_APP + 1,
};

// TODO: Add new resize window shortcuts: Ctrl+Alt+Shift+Left/Right/Up/Down
// TODO: win32 api size grip control: WC_SCROLLBARW: SBS_SIZEGRIP | SBS_SIZEBOXBOTTOMRIGHTALIGN
//       reposition it manually via SetWindowPos during WM_SIZE using GetSystemMetrics(SM_CXVSCROLL) and GetSystemMetrics(SM_CYHSCROLL) for its dimensions.

// Ref: https://stackoverflow.com/a/37272350/257299
// Ref: https://devblogs.microsoft.com/oldnewthing/20041214-00/?p=37013
// Ref: https://learn.microsoft.com/en-us/cpp/mfc/tn020-id-naming-and-numbering-conventions?view=msvc-170
const size_t IDC_LISTVIEW      = 100;
const size_t IDC_RICHEDIT      = 101;
const size_t IDC_BUTTON_OK     = 102;
const size_t IDC_BUTTON_CANCEL = 103;

const size_t ID_SUBCLASS_LISTVIEW = 1;

const size_t IDM_ACCEL_ESCAPE = 200;
const size_t IDM_ACCEL_RETURN = 201;
const size_t IDM_ACCEL_CTRL_C = 202;
const size_t IDM_ACCEL_EXIT   = 203;

const size_t IDM_POPUP_MENU_COPY_USERNAME               = 300;
const struct Win32MenuItemData POPUP_MENU_ITEM_COPY_USERNAME = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Copy &username\tCtrl+C"),
    .isTopLevel = false,
};
const size_t IDM_POPUP_MENU_COPY_PASSWORD               = 301;
const struct Win32MenuItemData POPUP_MENU_ITEM_COPY_PASSWORD = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Copy &password\tEnter"),
    .isTopLevel = false,
};

const size_t IDM_SYSTEM_MENU_ABOUT = 400;

const struct Win32MenuItemData MENU_ITEM_TOP_LEVEL_FILE          = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&File"),
    .isTopLevel = true,
};
const size_t IDM_MENU_FILE_OPEN_JSON_CONFIG                 = 500;
const struct Win32MenuItemData MENU_ITEM_FILE_OPEN_JSON_CONFIG   = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Open JSON config"),
    .isTopLevel = false,
};
const size_t IDM_MENU_FILE_EXIT                             = 501;
const struct Win32MenuItemData MENU_ITEM_FILE_EXIT               = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"E&xit\tAlt+F4"),
    .isTopLevel = false,
};

const struct Win32MenuItemData MENU_ITEM_TOP_LEVEL_EDIT          = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Edit"),
    .isTopLevel = true,
};
const size_t IDM_MENU_EDIT_COPY_USERNAME                    = 600;
const struct Win32MenuItemData MENU_ITEM_COPY_USERNAME           = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Copy &username\tCtrl+C"),
    .isTopLevel = false,
};
const size_t IDM_MENU_EDIT_COPY_PASSWORD                    = 601;
const struct Win32MenuItemData MENU_ITEM_COPY_PASSWORD           = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Copy &password\tEnter"),
    .isTopLevel = false,
};

const struct Win32MenuItemData MENU_ITEM_TOP_LEVEL_WINDOW        = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Window"),
    .isTopLevel = true,
};
const size_t IDM_MENU_WINDOW_HIDE                           = 700;
const struct Win32MenuItemData MENU_ITEM_WINDOW_HIDE             = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Hide\tEscape"),
    .isTopLevel = false,
};

const struct Win32MenuItemData MENU_ITEM_TOP_LEVEL_HELP          = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),
    .isTopLevel = true,
};
const size_t IDM_MENU_HELP_KEYBOARD_SHORTCUTS               = 800;
const struct Win32MenuItemData MENU_ITEM_HELP_KEYBOARD_SHORTCUTS = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Keyboard shortcuts..."),
    .isTopLevel = false,
};
const size_t IDM_MENU_HELP_ABOUT                            = 900;
const struct Win32MenuItemData MENU_ITEM_HELP_ABOUT              = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&About..."),
    .isTopLevel = false,
};

// Ref(ACCEL): https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-accel
// "cmd: WORD: The accelerator identifier. This value is placed in the low-order word of the wParam parameter
//             of the WM_COMMAND or WM_SYSCOMMAND message when the accelerator is pressed."
// Ref(VK_*): https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
const ACCEL ACCEL_ARR[] = {
    { .fVirt = (BYTE) FVIRTKEY,              .key = (WORD) VK_ESCAPE, .cmd = (WORD) IDM_ACCEL_ESCAPE },
    { .fVirt = (BYTE) FVIRTKEY,              .key = (WORD) VK_RETURN, .cmd = (WORD) IDM_ACCEL_RETURN },
    { .fVirt = (BYTE) (FCONTROL | FVIRTKEY), .key = (WORD) 'C',       .cmd = (WORD) IDM_ACCEL_CTRL_C },
    { .fVirt = (BYTE) (FALT | FVIRTKEY),     .key = (WORD) VK_F4,     .cmd = (WORD) IDM_ACCEL_EXIT   },
};

struct LayoutConfig
{
    // Classic font "point" size, e.g., 14
    UINT             fontPointSize;
    // Ref: https://learn.microsoft.com/en-us/typography/font-list/consolas
    // Ex: L"Consolas"
    struct Win32WStr fontFaceNameWStr;
    // Number of pixels (in standard 96 DPI) of spacing between (1) each widget and (2) border of dialog/window, e.g., 5
    UINT             spacing;
    // Ex: 128x128 (in standard 96 DPI)
    SIZE             listViewMinSize;
    // Ex: L"Select password to copy to the clipboard:"
    struct Win32WStr labelDescWStr;
    // Ex: L"Ctrl+C to copy username to the clipboard"
    struct Win32WStr labelTipWStr;
};

struct MenuBar
{
    HMENU hMenuBar;
    HMENU hFileMenu;
    HMENU hEditMenu;
    HMENU hWindowMenu;
    HMENU hHelpMenu;
};

struct Layout
{
    struct LayoutConfig     config;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-createstructw
    CREATESTRUCTW           createStruct;
    struct Win32DPI         dpi;
    // Ex: 5 * 144 / 96 = 7.5 -> 8
    UINT                    scaledSpacing;
    // Ex: 128 * (144 / 96) = 192
    SIZE                    listViewScaledMinSize;
    LONG                    menuCheckmarkScaledWidth;
    LONG                    menuItemScaledVerticalMargin;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-logfontw
    LOGFONTW                logicalFont;
    HFONT                   hFont;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-textmetricw
    TEXTMETRICW             fontMetrics;
    // Ex: L"1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
    struct Win32WStr        fontSampleWStr;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windef/ns-windef-size
    // Ex: 930x33
    SIZE                    fontSampleSize;
    struct Win32MonitorInfo primaryMonitorInfo;
    // Coordinates are relative to 'primaryMonitorInfo'.  .left & .top are x & y coordinates.
    struct RECTEx           windowNonClientRectEx;
    struct RECTEx           labelDescRectEx;
    struct RECTEx           listViewRectEx;
    struct RECTEx           labelTipRectEx;
    struct RECTEx           buttonOkRectEx;
    struct RECTEx           buttonCancelRectEx;
};

struct Window
{
    struct Win32WStr configFilePathWStr;
    struct Config    config;
    bool             isInitDone;
    HACCEL           hAccel;
    struct MenuBar   menuBar;
    struct Layout    layout;
    HWND             hWnd;
    HWND             hStaticDesc;
    HWND             hListView;
    HWND             hStaticTip;
    HWND             hButtonOk;
    HWND             hButtonCancel;
    HHOOK            hHookLowLevelKeyboard;
    HMENU            hPopupMenu;
    // @Nullable
    HANDLE           nullableOpenJsonConfigHThread;
};

// Used by Set/GetWindowLongPtrW(...)
const int WINDOW_PTR_INDEX = 0;

struct Global
{
    WNDCLASSEXW                wndClassExW;
    ATOM                       registerClassExAtom;
    struct Window              win;
    HMODULE                    hModuleRichEdit;
    bool                       isRightMouseButtonDown;
    /** If zero, no Shift key is pressed.  Else: WIN32_KM_SHIFT_LEFT or WIN32_KM_SHIFT_RIGHT. */
    enum EWin32KeyModifierFlag keyModifiersShift;
    /** If zero, no Ctrl key is pressed.  Else: WIN32_KM_CTRL_LEFT or WIN32_KM_CTRL_RIGHT. */
    enum EWin32KeyModifierFlag keyModifiersCtrl;
    /** If zero, no Alt key is pressed.  Else: WIN32_KM_ALT_LEFT or WIN32_KM_ALT_RIGHT. */
    enum EWin32KeyModifierFlag keyModifiersAlt;
    /** If zero, no Windows key is pressed.  Else: WIN32_KM_WIN_LEFT or WIN32_KM_WIN_RIGHT. */
    enum EWin32KeyModifierFlag keyModifiersWin;
};

struct Global global = {0};

void
WindowLayoutPreInit(_In_ const HWND hWnd)
{
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult

    global.win.hWnd = hWnd;

    struct Layout *layout = &global.win.layout;

    Win32DPIGet(&layout->dpi,  // _Inout_ struct Win32DPI *dpi
                hWnd);         // _In_    const HWND       hWnd

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics
    // "The width of the default menu check-mark bitmap, in pixels."
    // Ex: 21
    const int menuCheckmarkWidth = GetSystemMetrics(SM_CXMENUCHECK);  // [in] int nIndex
    if (0 == menuCheckmarkWidth)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                     // _In_ FILE          *stream
                                      L"0 == GetSystemMetrics(SM_CXMENUCHECK)");  // _In_ const wchar_t *msg
    }

    layout->menuCheckmarkScaledWidth = MulDiv(menuCheckmarkWidth,  // [in] int nNumber
                                              layout->dpi.dpi,     // [in] int nNumerator
                                              WIN32_DEFAULT_DPI);  // [in] int nDenominator

    // "The height of a single-line menu bar, in pixels."
    // Ex: 28
    const int menuItemHeight = GetSystemMetrics(SM_CYMENU);  // [in] int nIndex
    // "The height of the default menu check-mark bitmap, in pixels."
    // Ex: 21
    const int menuCheckmarkHeight = GetSystemMetrics(SM_CYMENUCHECK);  // [in] int nIndex

    const int menuItemVerticalMargin = menuItemHeight - menuCheckmarkHeight;

    layout->menuItemScaledVerticalMargin = MulDiv(menuItemVerticalMargin,  // [in] int nNumber
                                                  layout->dpi.dpi,     // [in] int nNumerator
                                                  WIN32_DEFAULT_DPI);  // [in] int nDenominator

    // This is an (in)famous font size formula from Microsoft.
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-muldiv
    // Ref: https://jeffpar.github.io/kbarchive/kb/074/Q74299/
    //      "When an application calls the CreateFont() or CreateFontIndirect() functions and
    //       specifies a negative value for the height parameter, the font mapper provides
    //       the closest match for the character height rather than the cell height."
    // Ref: https://learn.microsoft.com/en-us/windows/win32/learnwin32/dpi-and-device-independent-pixels
    // Ref: http://www.winprog.org/tutorial/fonts.html
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-logfontw
    //      "lfHeight: < 0	The font mapper transforms this value into device units
    //       and matches its absolute value against the character height of the available fonts."
    //      "For the MM_TEXT mapping mode, you can use the following formula to specify a height for a font with a specified point size:
    //       lfHeight = -MulDiv(PointSize, GetDeviceCaps(hDC, LOGPIXELSY), 72);"
    // Ex: -28
    layout->logicalFont.lfHeight =
        -1L * MulDiv(layout->config.fontPointSize,  // [in] int nNumber
                     layout->dpi.dpi,               // [in] int nNumerator
                     WIN32_POINTS_PER_INCH);        // [in] int nDenominator

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strcpy-s-wcscpy-s-mbscpy-s?view=msvc-170
    const errno_t wcscpyErrno =
        wcscpy_s(layout->logicalFont.lfFaceName,                    // [inout] wchar_t *dest
                 WIN32_ARRAY_SIZE(layout->logicalFont.lfFaceName),  // [in]    rsize_t dest_size
                 layout->config.fontFaceNameWStr.arr);              // [int]   const wchar_t *src

    if (0 != wcscpyErrno)
    {
        Win32ErrnoFPrintFW(wcscpyErrno,                                        // _In_    const errno_t  errnum
                           stderr,                                             // _Inout_ FILE          *stream
                                                                               // _In_    const wchar_t *format
                           L"%d == wcscpy_s(layout->logicalFont.lfFaceName, ..., layout->config.fontFaceNameWStr.lpWCharArr[%ls])\n",
                           wcscpyErrno, layout->config.fontFaceNameWStr.arr);  // _In_    ...
        abort();
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-createfontindirectw
    layout->hFont = CreateFontIndirectW(&layout->logicalFont);
    if (NULL == layout->hFont)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                                         // _In_ FILE *stream
            L"CreateFontIndirectW(lfHeight:%ld, lfFaceName[%ls])",          // _In_ const wchar_t *format
            layout->logicalFont.lfHeight, layout->logicalFont.lfFaceName);  // ...
    }
}

void
WindowLayoutPreInitFirst(_In_ const HWND hWnd)
{
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult

    if (0 != global.win.hWnd)
    {
        return;
    }

    WindowLayoutPreInit(hWnd);  // _In_ const HWND hWnd
}

void
WindowLayoutInit(_In_ const HWND     hWnd,
                 // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-createstructw
                 _In_ CREATESTRUCTW *createStruct)
{
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != createStruct);  // _In_ const bool assertResult

    struct Window *win    = createStruct->lpCreateParams;
    struct Layout *layout = &win->layout;

    WindowLayoutPreInit(hWnd);  // _In_ const HWND hWnd

    // Ex: 5 * 144 / 96 = 7.5 -> 8
    layout->scaledSpacing = MulDiv(layout->config.spacing,  // [in] int nNumber
                                   layout->dpi.dpi,         // [in] int nNumerator
                                   WIN32_DEFAULT_DPI);      // [in] int nDenominator

    // If our monitor is HiDPI, e.g., 4K, then we need to scale our pixels.
    // Ex: 128 x (144 / 96) = 192
    layout->listViewScaledMinSize =
        (SIZE)
        {
            .cx = MulDiv(layout->config.listViewMinSize.cx,  // [in] int nNumber
                         layout->dpi.dpi,                    // [in] int nNumerator
                         WIN32_DEFAULT_DPI),                 // [in] int nDenominator

            .cy = MulDiv(layout->config.listViewMinSize.cy,  // [in] int nNumber
                         layout->dpi.dpi,                    // [in] int nNumerator
                         WIN32_DEFAULT_DPI),                 // [in] int nDenominator
        };

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdc
    HDC hDC = GetDC(hWnd);  // [in] HWND hWnd
    if (NULL == hDC)
    {
        Win32LastErrorFPutWSThenAbort(stderr,           // _In_ FILE          *stream
                                      L"GetDC(hWnd)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-selectobject
    HFONT hPrevFont = (HFONT) SelectObject(hDC,                       // [in] HDC      hdc
                                           (HGDIOBJ) layout->hFont);  // [in] HGDIOBJ h
    if (NULL == hPrevFont || HGDI_ERROR == hPrevFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                   // _In_ FILE          *stream
                                      L"NULL|HGDI_ERROR == SelectObject(hDC, layout->hFont)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-gettextmetricsw
    if (0 == GetTextMetricsW(hDC, &layout->fontMetrics))
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                          // _In_ FILE          *stream
                                      L"GetTextMetricsW(hDC, &layout->fontMetrics)");  // _In_ const wchar_t *msg
    }

    // Digits plus English alphabet twice is 10 + (2 x 26) = 62 chars
    layout->fontSampleWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"1234567890ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");

    // Ex: 930x33
    layout->fontSampleSize =
        Win32TextCalcSize(hDC,                      // _In_ HDC                     hDC
                          &layout->fontSampleWStr,  // _In_ const struct Win32WStr *wstr
                          0);                       // _In_ UINT                    drawTextFormat

    // Ref: https://learn.microsoft.com/en-us/previous-versions/ms997619(v=msdn.10)?redirectedfrom=MSDN
    // "One horizontal dialog unit is equal to one-fourth of the average character width for the current system font."
    const int hdialogUnit      =  4;
    // "One vertical dialog unit is equal to one-eighth of an average character height for the current system font."
    const int vdialogUnit      =  8;
    // "The default height for most single-line controls is 14 DLUs."
    const int vbuttonHeightDLU = 14;
    // "Size of Common Dialog Box Controls: Command buttons: Width (DLUs): 50"
    const int hbuttonWidthDLU  = 50;

    // Ex: 930 * 50 / (4 * 62) = 188
    const int buttonWidth = MulDiv(layout->fontSampleSize.cx,                  // [in] int nNumber
                                   hbuttonWidthDLU,                            // [in] int nNumerator
                                   hdialogUnit * layout->fontSampleWStr.len);  // [in] int nDenominator
    // Ex: 33 * 14 / 8 = 58
    const int buttonHeight = MulDiv(layout->fontMetrics.tmHeight,  // [in] int nNumber
                                    vbuttonHeightDLU,              // [in] int nNumerator
                                    vdialogUnit);                  // [in] int nDenominator
    // Ex: 555x33
    const SIZE labelDescTextSize =
        Win32TextCalcSize(hDC,                            // _In_ HDC                     hDC
                          &layout->config.labelDescWStr,  // _In_ const struct Win32WStr *wstr
                          DT_NOPREFIX | DT_SINGLELINE);   // _In_ UINT                    drawTextFormat
    // Ex: 540x33
    const SIZE labelTipTextSize =
        Win32TextCalcSize(hDC,                           // _In_ HDC                     hDC
                          &layout->config.labelTipWStr,  // _In_ const struct Win32WStr *wstr
                          DT_NOPREFIX | DT_SINGLELINE);  // _In_ UINT                    drawTextFormat

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-releasedc
    if (0 == ReleaseDC(hWnd,  // [in] HWND hWnd
                       hDC))  // [in] HDC  hDC
    {
        Win32LastErrorFPutWSThenAbort(stderr,                    // _In_ FILE          *stream
                                      L"ReleaseDC(hWnd, hDC)");  // _In_ const wchar_t *msg
    }

    // Ex: 5 * 144 / 96 -> 7.5 -> 8
    const size_t sp = layout->scaledSpacing;

    // Ex: 555
    const LONG minWidthWithoutEdgeSpacing =
        max(
            max(
                max(layout->listViewScaledMinSize.cx,
                    labelDescTextSize.cx),
                labelTipTextSize.cx),
            buttonWidth + sp + sp + buttonWidth);

    // Ex: 565
    const LONG width = sp + minWidthWithoutEdgeSpacing + sp;

    // Ex: 405
    const LONG height = sp + labelDescTextSize.cy + sp + layout->listViewScaledMinSize.cy
                      + sp + labelTipTextSize.cy + sp + buttonHeight + sp;

    Win32MonitorGetInfoForPrimary(&layout->primaryMonitorInfo);  // _Out_ struct Win32MonitorInfo *info

    // Ex: 1024
    const LONG primaryMonitorWidth  = Win32RectGetWidth(layout->primaryMonitorInfo.monitorInfo.rcWork);  // _In_ const RECT r
    // Ex: 768
    const LONG primaryMonitorHeight = Win32RectGetHeight(layout->primaryMonitorInfo.monitorInfo.rcWork);  // _In_ const RECT r

    // Ex: 229
    const LONG left = (primaryMonitorWidth - width) / 2;
    // Ex: 181
    const LONG top  = (primaryMonitorHeight - height) / 2;

    // Ref: https://stackoverflow.com/a/61681245/257299
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-adjustwindowrectex
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-adjustwindowrectexfordpi
    RECT adjRect = { .left   = left,
                     .top    = top,
                     .right  = left + width,
                     .bottom = top + height };

    if (0 == AdjustWindowRectExForDpi(
                 &adjRect,                                      // [in, out] LPRECT lpRect
                 createStruct->style,                           // [in]      DWORD  dwStyle
                 (NULL == createStruct->hMenu) ? FALSE : TRUE,  // [in]      BOOL   bMenu
                 createStruct->dwExStyle,                       // [in]      DWORD  dwExStyle
                 layout->dpi.dpi))                              // [in]      UINT   dpi
    {
        Win32LastErrorFPutWSThenAbort(stderr,                        // _In_ FILE          *stream
                                      L"AdjustWindowRectExForDpi");  // _In_ const wchar_t *msg
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: AdjustWindowRectExForDpi(): RECT{.left = %d->%d, .top = %d->%d, .right = %d->%d, .bottom = %d->%d}\n",
                      left, adjRect.left, top, adjRect.top, left + width, adjRect.right, top + height, adjRect.bottom);

    layout->windowNonClientRectEx = Win32RectCreateEx(adjRect);  // _In_ const RECT r

    layout->labelDescRectEx =
        Win32RectCreateEx((RECT) { .left   = sp,
                                   .top    = sp,
                                   .right  = sp + labelDescTextSize.cx,
                                   .bottom = sp + labelDescTextSize.cy });  // _In_ const RECT r

    layout->listViewRectEx =
        Win32RectCreateEx((RECT) { .left   = layout->labelDescRectEx.r.left,
                                   .top    = layout->labelDescRectEx.r.bottom + sp,
                                   .right  = layout->labelDescRectEx.r.left + minWidthWithoutEdgeSpacing,
                                   .bottom = layout->labelDescRectEx.r.bottom + sp + layout->listViewScaledMinSize.cy });  // _In_ const RECT r

    layout->labelTipRectEx =
        Win32RectCreateEx((RECT) { .left   = layout->labelDescRectEx.r.left,
                                   .top    = layout->listViewRectEx.r.bottom + sp,
                                   .right  = layout->labelDescRectEx.r.left + labelTipTextSize.cx,
                                   .bottom = layout->listViewRectEx.r.bottom + sp + labelTipTextSize.cy });  // _In_ const RECT r

    layout->buttonOkRectEx =
        Win32RectCreateEx((RECT) { .left   = layout->labelDescRectEx.r.left,
                                   .top    = layout->labelTipRectEx.r.bottom + sp,
                                   .right  = layout->labelDescRectEx.r.left + buttonWidth,
                                   .bottom = layout->labelTipRectEx.r.bottom + sp + buttonHeight });  // _In_ const RECT r

    layout->buttonCancelRectEx =
        Win32RectCreateEx((RECT) { .left   = layout->listViewRectEx.r.right - buttonWidth,
                                   .top    = layout->labelTipRectEx.r.bottom + sp,
                                   .right  = layout->listViewRectEx.r.right,
                                   .bottom = layout->labelTipRectEx.r.bottom + sp + buttonHeight });  // _In_ const RECT r
    WIN32_DEBUG_BREAKPOINT;
}

void
ListViewSubclassProc_WM_RBUTTONDOWN_WM_MOUSEMOVE(__attribute__((unused))
                                                 _In_    const WPARAM   wParam,
                                                 __attribute__((unused))
                                                 _In_    const LPARAM   lParam,
                                                 _Inout_ struct Window *win)
{
    // "lParam
    //  The low-order word specifies the horizontal position of the cursor, in screen coordinates, at the time of the mouse click.
    //  The high-order word specifies the vertical position of the cursor, in screen coordinates, at the time of the mouse click."
    // These are "client" (widget) coordinates, where 0,0 is top left in win->hListView.
    // This does not work due to undocumented bug.
    // Ref: https://stackoverflow.com/a/64503734/257299
//    const LONG xMouseClientPos = GET_X_LPARAM(lParam);
//    const LONG yMouseClientPos = GET_Y_LPARAM(lParam);

    const DWORD messagePos = GetMessagePos();
    const POINTS messagePointShort = MAKEPOINTS(messagePos);

    LVHITTESTINFO info = {0};
    // "The position to hit test, in client coordinates."
    info.pt = (POINT) { .x = (LONG) messagePointShort.x,
                        .y = (LONG) messagePointShort.y };

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-hittest
    // "Returns the index of the item at the specified position, if any, or -1 otherwise."
    const LRESULT indexUnderMouse =
        SendMessage(
            win->hListView,   // [in] HWND   hWnd
            LVM_HITTEST,      // [in] UINT   Msg
            // "Must be 0."
            (WPARAM) 0,       // [in] WPARAM wParam
            // "Pointer to an LVHITTESTINFO structure that contains the position
            //  to hit test and receives information about the results of the hit test."
            (LPARAM) &info);  // [in] LPARAM lParam

    if (-1 == indexUnderMouse)
    {
        return;
    }

    LVITEMW item = {0};
    item.mask  = LVIF_STATE;
    item.iItem = indexUnderMouse;
    item.state = LVIS_SELECTED;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-setitem
    const LRESULT setItemResult =
        SendMessage(
            win->hListView,   // [in] HWND   hWnd
            LVM_SETITEM,      // [in] UINT   Msg
            // "Must be zero."
            (WPARAM) 0,       // [in] WPARAM wParam
            // "Pointer to an LVITEM structure that contains the new item attributes."
            (LPARAM) &item);  // [in] LPARAM lParam

    if (FALSE == setItemResult)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,            // _In_ FILE          *stream
                                                           // _In_ const wchar_t *format
                                        L"SendMessage(win->hListView, LVM_SETITEM, (WPARAM) 0, (LPARAM) (LVITEMW) { .mask = LVIF_STATE, .iItem = indexUnderMouse:%d, .state = LVIS_SELECTED }",
                                        indexUnderMouse);  // _In_ ...
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-contextmenu
void
ListViewSubclassProc_WM_CONTEXTMENU(__attribute__((unused))
                                    _In_    const WPARAM   wParam,
                                    _In_    const LPARAM   lParam,
                                    _Inout_ struct Window *win)
{
    // "lParam
    //  The low-order word specifies the horizontal position of the cursor, in screen coordinates, at the time of the mouse click.
    //  The high-order word specifies the vertical position of the cursor, in screen coordinates, at the time of the mouse click."
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windowsx/nf-windowsx-get_x_lparam
    const LONG xMousePos = GET_X_LPARAM(lParam);
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windowsx/nf-windowsx-get_y_lparam
    const LONG yMousePos = GET_Y_LPARAM(lParam);

    POINT popupMenuPoint = {0};

    // "If the context menu is generated from the keyboard for example, if the user types SHIFT+F10 then the x- and y-coordinates are -1
    //  and the application should display the context menu at the location of the current selection rather than at (xPos, yPos)."
    // TL;DR: Context menu key was pushed (instead of right mouse button)
    if (false == (-1 == xMousePos && -1 == yMousePos))
    {
        popupMenuPoint.x = xMousePos;
        popupMenuPoint.y = yMousePos;
    }
    else
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-getnextitem
        // "Returns the index of the next item if successful, or -1 otherwise."
        const LRESULT selectedIndex =
            SendMessage(
                win->hListView,           // [in] HWND   hWnd,
                LVM_GETNEXTITEM,          // [in] UINT   Msg,
                // "Index of the item to begin the search with, or -1 to find the first item that matches the specified flags.
                //  The specified item itself is excluded from the search."
                (WPARAM) -1,              // [in] WPARAM wParam,
                // "Specifies the relationship to the item specified in wParam."
                (LPARAM) LVNI_SELECTED);  // [in] LPARAM lParam

        if (-1 == selectedIndex)
        {
// TODO: Why does this return -1?
            return;
        }

        RECT rect = {0};
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lb-getitemrect
        // "If an error occurs, the return value is LB_ERR."
        const LRESULT lResult =
            SendMessage(
                win->hListView,          // [in] HWND   hWnd
                LVM_GETITEMRECT,         // [in] UINT   Msg
                // "Index of the list-view item."
                (WPARAM) selectedIndex,  // [in] WPARAM wParam
                // "Pointer to a RECT structure that receives the bounding rectangle.
                //  When the message is sent, the left member of this structure is used to specify
                //  the portion of the list-view item from which to retrieve the bounding rectangle."
                (LPARAM) &rect);         // [in] LPARAM lParam

        if (FALSE == lResult)
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,          // _In_ FILE *stream
                L"FALSE == SendMessage(win->hListView, LB_GETITEMRECT, selectedIndex:%ld, &rect)",  // _In_ const wchar_t *format
                selectedIndex);  // ...
        }

        popupMenuPoint.x = rect.left + (2 * win->layout.scaledSpacing);
        popupMenuPoint.y = rect.bottom - MulDiv(1,                         // [in] int nNumber
                                                win->layout.dpi.dpi,       // [in] int nNumerator
                                                USER_DEFAULT_SCREEN_DPI);  // [in] int nDenominator
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-clienttoscreen
        if (FALSE == ClientToScreen(win->hListView,    // [in]      HWND    hWnd
                                    &popupMenuPoint))  // [in, out] LPPOINT lpPoint
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,                           // _In_ FILE *stream
                L"FALSE == ClientToScreen(win->hListView, &popupMenuPoint:%ld,%ld)",  // _In_ const wchar_t *format
            popupMenuPoint.x, popupMenuPoint.y);  // ...
        }
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-trackpopupmenuex
    if (FALSE == TrackPopupMenuEx(win->hPopupMenu,       // [in]           HMENU       hMenu
                                  (UINT) (                 // [in]           UINT        uFlags
                                      TPM_LEFTALIGN        // "Positions the shortcut menu so that its left side is aligned
                                                           //  with the coordinate specified by the x parameter."
                                      | TPM_TOPALIGN       // "Positions the shortcut menu so that its top side is aligned
                                                           //  with the coordinate specified by the y parameter."
                                      | TPM_RIGHTBUTTON    // "The user can select menu items with both the left and right mouse buttons."
                                      | TPM_NOANIMATION),  // "Displays menu without animation."
                                  // "The horizontal location of the shortcut menu, in screen coordinates."
                                  (int) popupMenuPoint.x,  // [in]           int         x
                                  // "The vertical location of the shortcut menu, in screen coordinates."
                                  (int) popupMenuPoint.y,  // [in]           int         y
                                  // "A handle to the window that owns the shortcut menu.
                                  //  This window receives all messages from the menu.
                                  //  The window does not receive a WM_COMMAND message from the menu until the function returns."
                                  win->hListView,          // [in]           HWND        hwnd
                                  NULL))                   // [in, optional] LPTPMPARAMS lptpm
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                          // _In_ FILE          *stream
                                      L"FALSE == TrackPopupMenuEx(hPopupMenu, ...)");  // _In_ const wchar_t *msg
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-measureitem
/**
 * @return if this message was processed
 */
bool
ListViewSubclassProc_WM_MEASUREITEM_Try(__attribute__((unused))
                                        _In_    const WPARAM   wParam,
                                        _In_    const LPARAM   lParam,
                                        _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    MEASUREITEMSTRUCT *measureItem = (MEASUREITEMSTRUCT *) lParam;
    if (ODT_MENU != measureItem->CtlType)
    {
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdc
    HDC hDC = GetDC(win->hWnd);  // [in] HWND hWnd
    if (NULL == hDC)
    {
        Win32LastErrorFPutWSThenAbort(stderr,           // _In_ FILE          *stream
                                      L"GetDC(hWnd)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-selectobject
    HFONT hPrevFont = (HFONT) SelectObject(hDC,                           // [in] HDC      hdc
                                           (HGDIOBJ) win->layout.hFont);  // [in] HGDIOBJ h
    if (NULL == hPrevFont || HGDI_ERROR == hPrevFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                       // _In_ FILE          *stream
                                      L"NULL|HGDI_ERROR == SelectObject(hDC, win->layout.hFont)");  // _In_ const wchar_t *msg
    }

    const struct Win32MenuItemData *menuItemData = (const struct Win32MenuItemData *) measureItem->itemData;

    const SIZE size =
        Win32TextCalcSize(hDC,                    // _In_ HDC                     hDC
                          &menuItemData->wstr,    // _In_ const struct Win32WStr *wstr
                          (UINT) (                // _In_ UINT                    drawTextFormat
                              DT_SINGLELINE
                              | DT_EXPANDTABS));

    measureItem->itemWidth = size.cx;
    if (false == menuItemData->isTopLevel)
    {
        measureItem->itemWidth += win->layout.menuCheckmarkScaledWidth;
    }

    measureItem->itemHeight = size.cy + win->layout.menuItemScaledVerticalMargin;
// TODO: If top-level, do we need to cap @ GetSystemMetrics(SM_CYMENU)?

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-releasedc
    if (0 == ReleaseDC(win->hWnd,  // [in] HWND hWnd
                       hDC))       // [in] HDC  hDC
    {
        Win32LastErrorFPutWSThenAbort(stderr,                    // _In_ FILE          *stream
                                      L"ReleaseDC(hWnd, hDC)");  // _In_ const wchar_t *msg
    }

    return true;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-drawitem
/**
 * @return if this message was processed
 */
bool
ListViewSubclassProc_WM_DRAWITEM_Try(__attribute__((unused))
                                     _In_    const WPARAM   wParam,
                                     _In_    const LPARAM   lParam,
                                     _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    DRAWITEMSTRUCT *drawItem = (DRAWITEMSTRUCT *) lParam;
    if (ODT_MENU != drawItem->CtlType)
    {
        return false;
    }

    const struct Win32MenuItemData *menuItemData = (const struct Win32MenuItemData *) drawItem->itemData;

    const bool isDisabledAndGrayed = (0 != (drawItem->itemState & ODS_DISABLED))
                                  && (0 != (drawItem->itemState & ODS_GRAYED));

    const bool isSelectedOrMouseOver = 0 != (drawItem->itemState & (ODS_SELECTED | ODS_HOTLIGHT));

    const int bgSysColorIndex = isSelectedOrMouseOver
        ? (menuItemData->isTopLevel ? COLOR_MENUHILIGHT : COLOR_HIGHLIGHT)
        : (menuItemData->isTopLevel ? COLOR_MENUBAR : COLOR_MENU);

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
                                           (HGDIOBJ) win->layout.hFont);  // [in] HGDIOBJ h
    if (NULL == hPrevFont || HGDI_ERROR == hPrevFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                                 // _In_ FILE          *stream
                                      L"NULL|HGDI_ERROR == SelectObject(drawItem->hDC, win->layout.hFont)");  // _In_ const wchar_t *msg
    }

    RECT rcText = drawItem->rcItem;
    if (false == menuItemData->isTopLevel)
    {
        rcText.left += win->layout.menuCheckmarkScaledWidth;
    }

    const UINT drawTextFormat = DT_SINGLELINE
                              | DT_EXPANDTABS
                              | DT_VCENTER
                              | (menuItemData->isTopLevel ? DT_CENTER : DT_LEFT);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-drawtextw
    if (0 == DrawTextW(drawItem->hDC,           // [in]      HDC     hdc
                       menuItemData->wstr.arr,  // [in, out] LPCWSTR lpchText
                       menuItemData->wstr.len,  // [in]      int     cchText
                       &rcText,                 // [in, out] LPRECT  lprc
                       drawTextFormat))         // [in]      UINT    format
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

enum ECopyFailIfNoSelectedIndex
{
    ECopyFailIfNoSelectedIndex_No  = false,
    ECopyFailIfNoSelectedIndex_Yes = true,
};

// @Nullable
const struct ConfigEntry *
TryGetConfigEntryForSelectedListViewItem(_In_ const struct Window                   *win,
                                         _In_ const enum ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult
    WIN32_ASSERT(ECopyFailIfNoSelectedIndex_No == eCopyFailIfNoSelectedIndex
                 || ECopyFailIfNoSelectedIndex_Yes == eCopyFailIfNoSelectedIndex);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
    // "In a single-selection list box, the return value is the zero-based index of the currently selected item.
    //  If there is no selection, the return value is LB_ERR."
    const LRESULT selectedIndex =
        SendMessage(win->hListView,           // [in] HWND   hWnd
                    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lb-getcursel
                    LVM_GETNEXTITEM,          // [in] UINT   Msg
                    // "Index of the item to begin the search with, or -1 to find the first item that matches the specified flags.
                    //  The specified item itself is excluded from the search."
                    (WPARAM) -1,              // [in] WPARAM wParam
                    // "Specifies the relationship to the item specified in wParam."
                    (LPARAM) LVNI_SELECTED);  // [in] WPARAM wParam

    if (-1 == selectedIndex)
    {
        if (ECopyFailIfNoSelectedIndex_Yes == eCopyFailIfNoSelectedIndex)
        {
            Win32LastErrorFPutWSThenAbort(
                stderr,  // _In_ FILE          *stream
                         // _In_ const wchar_t *msg
                L"TryGetConfigEntryForSelectedListViewItem: -1 == SendMessage(win->hListView, LVM_GETNEXTITEM, (WPARAM) -1, (LPARAM) LVNI_SELECTED)");
        }
        return NULL;
    }
    else
    {
        const struct ConfigEntry *configEntry = win->config.configEntryArr.arr + selectedIndex;
        return configEntry;
    }
}

void
CopyUsername(_In_ const struct Window                   *win,
             _In_ const enum ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex)
{
    // @Nullable
    const struct ConfigEntry *configEntry =
        TryGetConfigEntryForSelectedListViewItem(win,                          // _In_ struct Window                    *win
                                                 eCopyFailIfNoSelectedIndex);  // _In_ const ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex
    if (NULL != configEntry)
    {
        Win32ClipboardWriteWStrOrAbort(win->hWnd,                    // _In_  HWND                    hNullableWnd
                                       &configEntry->usernameWStr);  // _In_  const struct Win32WStr *wstr

    }
}

void
CopyPassword(_In_ const struct Window                   *win,
             _In_ const enum ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex)
{
    // @Nullable
    const struct ConfigEntry *configEntry =
        TryGetConfigEntryForSelectedListViewItem(win,                          // _In_ struct Window                    *win
                                                 eCopyFailIfNoSelectedIndex);  // _In_ const ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex
    if (NULL != configEntry)
    {
        Win32ClipboardWriteWStrOrAbort(win->hWnd,                    // _In_  HWND                    hNullableWnd
                                       &configEntry->passwordWStr);  // _In_  const struct Win32WStr *wstr

    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-command
// "Use of the wParam and lParam parameters are summarized here.
//  Message Source | wParam (high word)                | wParam (low word)              | lParam
//  Menu           | 0                                 | Menu identifier (IDM_*)        | 0
//  Accelerator    | 1                                 | Accelerator identifier (IDM_*) | 0
//  Control        | Control-defined notification code | Control identifier             | Handle to the control window"
static void
ListViewSubclassProc_WM_COMMAND(__attribute__((unused))
                                _In_    const WPARAM   wParam,
                                _In_    const LPARAM   lParam,
                                _Inout_ struct Window *win)
{
    if (0 == HIWORD(wParam) || 0 == lParam)
    {
        if (IDM_POPUP_MENU_COPY_USERNAME == LOWORD(wParam))
        {
            CopyUsername(win,                              // _In_ struct Window                    *win
                         // If nothing is selected, then fail on error.  It makes no sense to have nothing selected if context menu is shown.
                         ECopyFailIfNoSelectedIndex_Yes);  // _In_ const ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex
        }
        else if (IDM_POPUP_MENU_COPY_PASSWORD == LOWORD(wParam))
        {
            CopyPassword(win,                              // _In_ struct Window                    *win
                         // If nothing is selected, then fail on error.  It makes no sense to have nothing selected if context menu is shown.
                         ECopyFailIfNoSelectedIndex_Yes);  // _In_ const ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex
        }
    }
}

// Ref: https://stackoverflow.com/a/31659946/257299
// Ref: https://devblogs.microsoft.com/oldnewthing/?p=41883
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-setwindowsubclass
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-removewindowsubclass
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nc-commctrl-subclassproc
LRESULT CALLBACK
ListViewSubclassProc(_In_    HWND            hWnd,
                     _In_    UINT            uMsg,
                     _In_    const WPARAM    wParam,
                     _In_    const LPARAM    lParam,
                     _In_    const UINT_PTR  uIdSubclass,
                     _Inout_ const DWORD_PTR dwRefData)
{
    struct Window *win = (struct Window *) dwRefData;
    WIN32_DEBUG_LOGWF(stdout, L"INFO: ListViewSubclassProc(HWND hWnd[%p]: UINT uMsg[%u/%ls], WPARAM wParam[%llu], LPARAM lParam[%lld], UINT_PTR uIdSubclass[%llu], DWORD_PTR dwRefData[%llu])\n",
                      hWnd, uMsg, Win32MsgToTextW(uMsg), wParam, lParam, uIdSubclass, dwRefData);
    switch (uMsg)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-rbuttondown
        case WM_RBUTTONDOWN:
        {
            global.isRightMouseButtonDown = true;
            ListViewSubclassProc_WM_RBUTTONDOWN_WM_MOUSEMOVE(wParam,  // _In_    const WPARAM   wParam
                                                             lParam,  // _In_    const LPARAM   lParam
                                                             win);    // _Inout_ struct Window *win
            // "If an application processes this message, it should return zero."
            // Intentional: Do not return zero.  Use 'break' to call DefSubclassProc() which will generate WM_CONTEXTMENU.
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousemove
        case WM_MOUSEMOVE:
        {
            if (true == global.isRightMouseButtonDown)
            {
                ListViewSubclassProc_WM_RBUTTONDOWN_WM_MOUSEMOVE(wParam,  // _In_    const WPARAM   wParam
                                                                 lParam,  // _In_    const LPARAM   lParam
                                                                 win);    // _Inout_ struct Window *win
            }
            // "If an application processes this message, it should return zero."
            // Intentional: Do not return zero.  Use 'break' to call DefSubclassProc() which will generate WM_CONTEXTMENU.
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-rbuttonup
        case WM_RBUTTONUP:
        {
            global.isRightMouseButtonDown = false;
            // "If an application processes this message, it should return zero."
            // Intentional: Do not return zero.  Use 'break' to call DefSubclassProc() which will generate WM_CONTEXTMENU.
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-contextmenu
        case WM_CONTEXTMENU:
        {
            ListViewSubclassProc_WM_CONTEXTMENU(wParam,  // _In_    const WPARAM   wParam
                                                lParam,  // _In_    const LPARAM   lParam
                                                win);    // _Inout_ struct Window *win
            // "No return value."
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-measureitem
        case WM_MEASUREITEM:
        {
            if (ListViewSubclassProc_WM_MEASUREITEM_Try(wParam,  // _In_    const WPARAM   wParam
                                                        lParam,  // _In_    const LPARAM   lParam
                                                        win))    // _Inout_ struct Window *win
            {
                // "If an application processes this message, it should return TRUE."
                return TRUE;
            }
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-drawitem
        case WM_DRAWITEM:
        {
            if (ListViewSubclassProc_WM_DRAWITEM_Try(wParam,  // _In_    const WPARAM   wParam
                                                     lParam,  // _In_    const LPARAM   lParam
                                                     win))    // _Inout_ struct Window *win
            {
                // "If an application processes this message, it should return TRUE."
                return TRUE;
            }
            break;
        }
        case WM_COMMAND:
        {
            ListViewSubclassProc_WM_COMMAND(wParam,  // _In_    const WPARAM   wParam
                                            lParam,  // _In_    const LPARAM   lParam
                                            win);    // _Inout_ struct Window *win
            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-ncdestroy
        // Ref: https://devblogs.microsoft.com/oldnewthing/?p=41883
        case WM_NCDESTROY:
        {
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-removewindowsubclass
            if (0 == RemoveWindowSubclass(win->hListView,         // [in] HWND         hWnd
                                          &ListViewSubclassProc,  // [in] SUBCLASSPROC pfnSubclass
                                          ID_SUBCLASS_LISTVIEW))  // [in] UINT_PTR     uIdSubclass
            {
                Win32LastErrorFPutWSThenAbort(
                    stderr,  // _In_ FILE          *stream
                             // _In_ const wchar_t *msg
                    L"RemoveWindowSubclass(g_window.hListView, &ListViewSubclassProc, ID_SUBCLASS_LISTVIEW)");
            }
            // "If an application processes this message, it should return zero."
            return 0;
        }
    }
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-defsubclassproc
    const LRESULT x = DefSubclassProc(hWnd,     // [in] HWND   hWnd
                                      uMsg,     // [in] UINT   uMsg
                                      wParam,   // [in] WPARAM wParam
                                      lParam);  // [in] LPARAM lParam
    return x;
}

// Ref: https://docs.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc
static LRESULT CALLBACK
LowLevelKeyboardProc(_In_ const int    nCode,
                     _In_ const WPARAM wParam,  // Any of: WM_KEYDOWN, WM_KEYUP, WM_SYSKEYDOWN, or WM_SYSKEYUP
                     _In_ const LPARAM lParam)
{
    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-kbdllhookstruct
    const KBDLLHOOKSTRUCT* info = (KBDLLHOOKSTRUCT *) lParam;
    const bool isInjected = (LLKHF_INJECTED == (info->flags & LLKHF_INJECTED));
    if (HC_ACTION == nCode && false == isInjected)
    {
        // Is this key stroke a function key (F1, etc.) or a numpad key?
//        const BOOL bIsExtended = (0 != (info->flags & LLKHF_EXTENDED));

        // If TRUE, then 'wParam' will be WM_SYSKEYDOWN or WM_SYSKEYUP
//        const BOOL bIsAltDown = (0 != (info->flags & LLKHF_ALTDOWN));

        // If TRUE, then key is pressed (down).  If FALSE, then key is (being) released (up).
        const bool isKeyDown = (0 == (info->flags & LLKHF_UP));
        WIN32_DEBUG_LOGWF(stdout, L"INFO: isKeyDown:%s, global.keyModifiersShift:%d, global.keyModifiersCtrl:%d, global.keyModifiersAlt:%d, global.keyModifiersWin:%d, info->vkCode:%u\n",
                          isKeyDown ? "true" : "false", global.keyModifiersShift, global.keyModifiersCtrl, global.keyModifiersAlt, global.keyModifiersWin, info->vkCode);

        switch (info->vkCode)
        {
            case VK_LSHIFT:
            {
                if (isKeyDown)
                {
                    global.keyModifiersShift |= WIN32_KM_SHIFT_LEFT;
                }
                else {
                    global.keyModifiersShift &= ~WIN32_KM_SHIFT_LEFT;
                }
                break;
            }
            case VK_RSHIFT:
            {
                if (isKeyDown)
                {
                    global.keyModifiersShift |= WIN32_KM_SHIFT_RIGHT;
                }
                else {
                    global.keyModifiersShift &= ~WIN32_KM_SHIFT_RIGHT;
                }
                break;
            }
            case VK_LCONTROL:
            {
                if (isKeyDown)
                {
                    global.keyModifiersCtrl |= WIN32_KM_CTRL_LEFT;
                }
                else {
                    global.keyModifiersCtrl &= ~WIN32_KM_CTRL_LEFT;
                }
                break;
            }
            case VK_RCONTROL:
            {
                if (isKeyDown)
                {
                    global.keyModifiersCtrl |= WIN32_KM_CTRL_RIGHT;
                }
                else {
                    global.keyModifiersCtrl &= ~WIN32_KM_CTRL_RIGHT;
                }
                break;
            }
            case VK_LMENU:
            {
                if (isKeyDown)
                {
                    global.keyModifiersAlt |= WIN32_KM_ALT_LEFT;
                }
                else {
                    global.keyModifiersAlt &= ~WIN32_KM_ALT_LEFT;
                }
                break;
            }
            case VK_RMENU:
            {
                if (isKeyDown)
                {
                    global.keyModifiersAlt |= WIN32_KM_ALT_RIGHT;
                }
                else {
                    global.keyModifiersAlt &= ~WIN32_KM_ALT_RIGHT;
                }
                break;
            }
            case VK_LWIN:
            {
                if (isKeyDown)
                {
                    global.keyModifiersWin |= WIN32_KM_WIN_LEFT;
                }
                else {
                    global.keyModifiersWin &= ~WIN32_KM_WIN_LEFT;
                }
                break;
            }
            case VK_RWIN:
            {
                if (isKeyDown)
                {
                    global.keyModifiersWin |= WIN32_KM_WIN_RIGHT;
                }
                else {
                    global.keyModifiersWin &= ~WIN32_KM_WIN_RIGHT;
                }
                break;
            }
            default:
            {
                if (isKeyDown)
                {
                    for (size_t i = 0; i < global.win.config.shortcutKeyArr.len; ++i)
                    {
                        struct Win32ShortcutKey *key = global.win.config.shortcutKeyArr.arr + i;
                        if ((0 == global.keyModifiersShift || 0 != (global.keyModifiersShift & key->keyModifiersShift))
                            && (0 == global.keyModifiersCtrl || 0 != (global.keyModifiersCtrl & key->keyModifiersCtrl))
                            && (0 == global.keyModifiersAlt || 0 != (global.keyModifiersAlt & key->keyModifiersAlt))
                            && (0 == global.keyModifiersWin || 0 != (global.keyModifiersWin & key->keyModifiersWin))
                            && info->vkCode == key->vkCode)
                        {
                            WIN32_DEBUG_LOGW(stdout, L"INFO: Shortcut key pressed\r\n");
                            // Is window minimised?  Show.
                            // Is window hidden?  Show.
                            // Is window visible?  Activate.

                            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getforegroundwindow
                            // "The return value is a handle to the foreground window.
                            //  The foreground window can be NULL in certain circumstances, such as when a window is losing activation."
                            const HWND hNullableFgWin = GetForegroundWindow();

                            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-showwindow
                            ShowWindow(global.win.hWnd,  // [in] HWND hWnd
                                       // "Activates and displays a window. If the window is minimized or maximized, the system restores it to its original size and position.
                                       //  An application should specify this flag when displaying the window for the first time."
                                       SW_NORMAL);       // [in] int  nCmdShow

                            if (NULL != hNullableFgWin)
                            {
                                const HWND hFgWin = hNullableFgWin;
                                RECT fgRect = {0};
                                // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getwindowrect
                                if (0 == GetWindowRect(hFgWin,    // [in]  HWND   hWnd,
                                                           &fgRect))  // [out] LPRECT lpRect
                                {
                                    Win32LastErrorFPrintFWThenAbort(
                                        stderr,   // _In_ FILE *stream
                                        L"0 == GetWindowRect(hFgWin:%p, &fgRect)",  // _In_ const wchar_t *format
                                        hFgWin);  // ...
                                }

                                // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getwindowrect
                                RECT rect = {0};
                                if (0 == GetWindowRect(global.win.hWnd,  // [in]  HWND   hWnd,
                                                       &rect))           // [out] LPRECT lpRect
                                {
                                    Win32LastErrorFPrintFWThenAbort(
                                        stderr,   // _In_ FILE *stream
                                        L"0 == GetWindowRect(hFgWin:%p, &fgRect)",  // _In_ const wchar_t *format
                                        hFgWin);  // ...
                                }

                                const long width  = rect.right  - rect.left;
                                const long height = rect.bottom - rect.top;

                                const long fgWidth  = fgRect.right  - fgRect.left;
                                const long fgHeight = fgRect.bottom - fgRect.top;

                                const long fgMidX = fgRect.left + (fgWidth / 2);
                                const long fgMidY = fgRect.top  + (fgHeight / 2);

                                rect.left   = fgMidX - (width  / 2);
                                rect.right  = rect.left + width;
                                rect.top    = fgMidY - (height / 2);
                                rect.bottom = rect.top + height;

                                // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos
                                if (0 == SetWindowPos(global.win.hWnd,  // [in]           HWND hWnd
                                                      NULL,             // [in, optional] HWND hWndInsertAfter
                                                      (int) rect.left,  // [in]           int  X
                                                      (int) rect.top,   // [in]           int  Y
                                                      (int) width,     // [in]           int  cx
                                                      (int) height,    // [in]           int  cy
                                                      (UINT) (          // [in]           UINT uFlags
                                                          // "Displays the window."
                                                          SWP_SHOWWINDOW)))
                                {
                                    Win32LastErrorFPrintFWThenAbort(
                                        stderr,                                 // _In_ FILE          *stream
                                                                                // _In_ const wchar_t *format
                                        L"0 == SetWindowPos(global.win.hWnd, hWndInsertAfter:NULL, X:%d, Y:%d, width:%d, height:%d, ...)",
                                        rect.left, rect.top, width, height);  // ...
                                }
                            }
                            break;  // for (size_t i = 0; i < global.win.config.shortcutKeyArr.len; ++i)
                        }
                    }
                }
            }
        }
    }
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-callnexthookex
    const LRESULT x = CallNextHookEx((HHOOK) 0,  // [in, optional] HHOOK  hhk
                                     nCode,      // [in]           int    nCode
                                     wParam,     // [in]           WPARAM wParam
                                     lParam);    // [in]           LPARAM lParam
    return x;
}

void
ReloadListViewItemsFromConfig(_In_ const struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-deleteallitems
    const LRESULT deleteAllItemsResult =
        SendMessage(
            win->hListView,      // [in] HWND   hWnd
            LVM_DELETEALLITEMS,  // [in] UINT   Msg
            // "Must be zero."
            0,          // [in] WPARAM wParam
            // "Must be zero."
            0);         // [in] LPARAM lParam

    if (FALSE == deleteAllItemsResult)
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"FALSE == SendMessage(win->hListView, LVM_DELETEALLITEMS, 0, 0)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-setitemcount
    const LRESULT setItemCountResult =
        SendMessage(
            win->hListView,                           // [in] HWND   hWnd
            LVM_SETITEMCOUNT,                         // [in] UINT   Msg
            // "Number of items that the list-view control will ultimately contain."
            (WPARAM) win->config.configEntryArr.len,  // [in] WPARAM wParam
            // "Values that specify the behavior of the list-view control after resetting the item count."
            0);                                       // [in] LPARAM lParam

    if (0 == setItemCountResult)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,                           // _In_ FILE          *stream
                                                                          // _In_ const wchar_t *format
                                        L"SendMessage(win->hListView, LVM_SETITEMCOUNT, (WPARAM) win->config.configEntryArr.len:%zu, 0)",
                                        win->config.configEntryArr.len);  // _In_ ...
    }

    for (size_t i = 0; i < win->config.configEntryArr.len; ++i)
    {
        const struct ConfigEntry *configEntry = win->config.configEntryArr.arr + i;

        const LVITEMW itemUsername = {
            .mask     = (UINT) (LVIF_TEXT),
            .iItem    = i,
            .iSubItem = 0,
            .pszText  = configEntry->usernameWStr.arr,
        };

        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-insertitem
        const LRESULT insertItemResult =
            SendMessage(
                win->hListView,           // [in] HWND   hWnd
                LVM_INSERTITEM,           // [in] UINT   Msg
                // "Must be zero."
                0,               // [in] WPARAM wParam
                // "Pointer to an LVITEM structure that specifies the attributes of the list-view item."
                (LPARAM) &itemUsername);  // [in] LPARAM lParam

        if (-1 == insertItemResult)
        {
            Win32LastErrorFPrintFWThenAbort(stderr,                          // _In_ FILE          *stream
                                                                             // _In_ const wchar_t *format
                                            L"SendMessage(win->hListView, LVM_INSERTITEM, 0, (LPARAM) &itemUsername:L\"%ls\")",
                                            configEntry->usernameWStr.arr);  // _In_ ...
        }

        const LVITEMW itemComment = {
            .mask     = (UINT) (LVIF_TEXT),
            .iItem    = i,
            .iSubItem = 1,
            .pszText  = configEntry->commentWStr.arr,
        };

        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-setitem
        const LRESULT setItemResult =
            SendMessage(
                win->hListView,          // [in] HWND   hWnd
                LVM_SETITEM,             // [in] UINT   Msg
                // "Must be zero."
                0,                       // [in] WPARAM wParam
                // "Pointer to an LVITEM structure that contains the new item attributes."
                (LPARAM) &itemComment);  // [in] LPARAM lParam

        if (FALSE == setItemResult)
        {
            Win32LastErrorFPrintFWThenAbort(stderr,                         // _In_ FILE          *stream
                                                                            // _In_ const wchar_t *format
                                            L"SendMessage(win->hListView, LVM_SETITEM, 0, (LPARAM) &itemComment:L\"%ls\")",
                                            configEntry->commentWStr.arr);  // _In_ ...
        }
        WIN32_DEBUG_BREAKPOINT;
    }
    WIN32_DEBUG_BREAKPOINT;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-create
void
WindowProc_WM_CREATE(_In_ const HWND   hWnd,
                     __attribute__((unused))
                     _In_ const WPARAM wParam,
                     _In_ const LPARAM lParam)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-createstructw
    CREATESTRUCTW *createStruct = (CREATESTRUCTW *) lParam;
    struct Window *win = createStruct->lpCreateParams;

    Win32WindowHandleSetWindowPtr(hWnd,                                                // _In_ const HWND     hWnd
                                  WINDOW_PTR_INDEX,                                    // _In_ const int      index
                                  win,                                                 // _In_ const void    *nullablePtr
                                  L"SetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX, win)");  // _In_ const wchar_t *description

    win->layout.createStruct = *createStruct;
    win->hWnd = hWnd;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/uxtheme/nf-uxtheme-setwindowtheme
    const HRESULT setWindowThemeHResult = SetWindowTheme(hWnd,         // [in] HWND    hwnd,
                                                         L"Explorer",  // [in] LPCWSTR pszSubAppName
                                                         NULL);        // [in] LPCWSTR pszSubIdList
    if (S_OK != setWindowThemeHResult)
    {
        WIN32_DEBUG_LOGWF(stdout, L"ERROR: S_OK:%d != %d:SetWindowTheme(hWnd, L\"Explorer\", NULL)\n", S_OK, setWindowThemeHResult);
    }

    WindowLayoutInit(hWnd, createStruct);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos
    if (0 == SetWindowPos(hWnd,                                      // [in]           HWND hWnd
                          NULL,                                      // [in, optional] HWND hWndInsertAfter
                          // "The new position of the left side of the window, in client coordinates."
                          // Note: For top-level windows (NULL == hWndParent), "client coordinates" are actually "screen coordinates".
                          win->layout.windowNonClientRectEx.r.left,  // [in]           int  X
                          win->layout.windowNonClientRectEx.r.top,   // [in]           int  Y
                          // "The new width of the window, in pixels."
                          win->layout.windowNonClientRectEx.width,   // [in]           int  cx
                          // "The new height of the window, in pixels."
                          win->layout.windowNonClientRectEx.height,  // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))            // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                       // _In_ FILE          *stream
                                      L"SetWindowPos(hWnd, ...)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createwindowexw
    win->hStaticDesc =
        CreateWindowExW(
            0,                                     // [in]           DWORD     dwExStyle
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/static-controls
            WC_STATICW,                            // [in, optional] LPCWSTR   lpClassName
            win->layout.config.labelDescWStr.arr,  // [in, optional] LPCWSTR   lpWindowName,
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                              // [in]           DWORD     dwStyle
                WS_CHILD  // The window is a child window. A window with this style cannot have a menu bar. This style cannot be used with the WS_POPUP style.
                | WS_VISIBLE  // The window is initially visible.
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/static-control-styles
                | SS_LEFT  // A simple rectangle and left-aligns the text in the rectangle. The text is formatted before it is displayed.
                           // Words that extend past the end of a line are automatically wrapped to the beginning of the next left-aligned line.
                           // Words that are longer than the width of the control are truncated.
                | SS_NOPREFIX),  // Prevents interpretation of any ampersand (&) characters in the control's text as accelerator prefix characters.
                                 // These are displayed with the ampersand removed and the next character in the string underlined.
                                 // This static control style may be included with any of the defined static controls.
                                 // You can combine SS_NOPREFIX with other styles.
                                 // This can be useful when filenames or other strings that may contain an ampersand (&)
                                 // must be displayed in a static control in a dialog box.
            win->layout.labelDescRectEx.r.left,    // [in]           int       X
            win->layout.labelDescRectEx.r.top,     // [in]           int       Y
            win->layout.labelDescRectEx.width,     // [in]           int       nWidth
            win->layout.labelDescRectEx.height,    // [in]           int       nHeight
            hWnd,                                  // [in, optional] HWND      hWndParent
            NULL,                                  // [in, optional] HMENU     hMenu
            createStruct->hInstance,               // [in, optional] HINSTANCE hInstance
            NULL);                                 // [in, optional] LPVOID    lpParam

    if (NULL == win->hStaticDesc)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,       // _In_ FILE *stream
            L"hStaticDesc: CreateWindowExW(lpClassName[%ls], ...)",  // _In_ const wchar_t *format
            WC_STATICW);  // ...
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: hStaticDesc: %p\n", win->hStaticDesc);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
    // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-setfont?redirectedfrom=MSDN
    // "This message does not return a value."
    SendMessage(
        win->hStaticDesc,            // [in] HWND   hWnd
        WM_SETFONT,                  // [in] UINT   Msg
        (WPARAM) win->layout.hFont,  // [in] WPARAM wParam
        // "The low-order word of lParam specifies whether the control should be redrawn immediately upon setting the font.
        //  If this parameter is TRUE, the control redraws itself."
        MAKELPARAM(                  // [in] LPARAM lParam
            FALSE,  // [in] WORD loword
            0));    // [in] WORD hiword

    // Before this function returns, the following window messages are received by wndproc: WM_PARENTNOTIFY
    win->hListView =
        CreateWindowExW(
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/list-box-styles
            (DWORD) (                           // [in]           DWORD     dwExStyle
                WS_EX_CLIENTEDGE),    // "The window has a border with a sunken edge."
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/list-boxes
            WC_LISTVIEW,                        // [in, optional] LPCWSTR   lpClassName
            NULL,                               // [in, optional] LPCWSTR   lpWindowName,
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                           // [in]           DWORD     dwStyle
                WS_CHILD  // "The window is a child window. A window with this style cannot have a menu bar. This style cannot be used with the WS_POPUP style."
                | WS_VISIBLE  // "The window is initially visible."
                | WS_TABSTOP    // "The window is a control that can receive the keyboard focus when the user presses the TAB key.
                                //  Pressing the TAB key changes the keyboard focus to the next control with the WS_TABSTOP style."
                | WS_HSCROLL  // "The window has a horizontal scroll bar."
                | WS_VSCROLL  // "The window has a vertical scroll bar."
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/list-view-window-styles
                | LVS_REPORT  // "This style specifies report view. When using the LVS_REPORT style with a list-view control,
                              //  the first column is always left-aligned. You cannot use LVCFMT_RIGHT to change this alignment."
                | LVS_SHOWSELALWAYS  // "The selection, if any, is always shown, even if the control does not have the focus."
                | LVS_SINGLESEL),    // "Only one item at a time can be selected. By default, multiple items may be selected."
            win->layout.listViewRectEx.r.left,  // [in]           int       X
            win->layout.listViewRectEx.r.top,   // [in]           int       Y
            win->layout.listViewRectEx.width,   // [in]           int       nWidth
            win->layout.listViewRectEx.height,  // [in]           int       nHeight
            hWnd,                               // [in, optional] HWND      hWndParent
            (HMENU) IDC_LISTVIEW,               // [in, optional] HMENU     hMenu
                                                // "For a child window, hMenu specifies the child-window identifier, an integer value used by a dialog box control to notify its parent about events.
                                                //  The application determines the child-window identifier; it must be unique for all child windows with the same parent window."
            createStruct->hInstance,            // [in, optional] HINSTANCE hInstance
            NULL);                              // [in, optional] LPVOID    lpParam

    if (NULL == win->hListView)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                           // _In_ FILE *stream
            L"hListView: CreateWindowExW(lpClassName[%ls])",  // _In_ const wchar_t *format
            WC_LISTVIEW);                                     // ...
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: hListView: %p\n", win->hListView);

    // "This message does not return a value."
    SendMessage(
        win->hListView,              // [in] HWND   hWnd
        WM_SETFONT,                  // [in] UINT   Msg
        (WPARAM) win->layout.hFont,  // [in] WPARAM wParam
        // "The low-order word of lParam specifies whether the control should be redrawn immediately upon setting the font.
        //  If this parameter is TRUE, the control redraws itself."
        MAKELPARAM(                  // [in] LPARAM lParam
            FALSE,  // [in] WORD loword
            0));    // [in] WORD hiword

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/ns-commctrl-lvcolumnw
    const LVCOLUMNW col0 = {
        .mask    = (UINT) (LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_MINWIDTH),
        .fmt     = LVCFMT_LEFT,
        .cx      = 200,  // "Width of the column, in pixels."
        .pszText = L"Username",  // "... column header text"
        .cxMin   = 200,  // "Minimum width of the column in pixels."
    };

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-insertcolumn
    // "Returns the index of the new column if successful, or -1 otherwise."
    const LRESULT insertColumn0Result =
        SendMessage(
            win->hListView,    // [in] HWND   hWnd
            LVM_INSERTCOLUMN,  // [in] UINT   Msg
            // "Index of the new column."
            (WPARAM) 0,        // [in] WPARAM wParam
            // "Pointer to an LVCOLUMN structure that contains the attributes of the new column."
            (LPARAM) &col0);   // [in] LPARAM lParam

    if (-1 == insertColumn0Result)
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"SendMessage(win->hListView, LVM_INSERTCOLUMN, (WPARAM) 0, (LPARAM) &col1)");  // _In_ const wchar_t *msg
    }

    const LVCOLUMNW col1 = {
        .mask    = (UINT) (LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_MINWIDTH),
        .fmt     = LVCFMT_LEFT,
        .cx      = 200,  // "Width of the column, in pixels."
        .pszText = L"Comment",  // "... column header text"
        .cxMin   = 200,  // "Minimum width of the column in pixels."
    };

    const LRESULT insertColumn1Result =
        SendMessage(
            win->hListView,    // [in] HWND   hWnd
            LVM_INSERTCOLUMN,  // [in] UINT   Msg
            // "Index of the new column."
            (WPARAM) 1,        // [in] WPARAM wParam
            // "Pointer to an LVCOLUMN structure that contains the attributes of the new column."
            (LPARAM) &col1);   // [in] LPARAM lParam

    if (-1 == insertColumn1Result)
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"SendMessage(win->hListView, LVM_INSERTCOLUMN, (WPARAM) 1, (LPARAM) &col1)");  // _In_ const wchar_t *msg
    }

    ReloadListViewItemsFromConfig(win);  // _In_ const struct Window *win

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lvm-setextendedlistviewstyle
    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/extended-list-view-styles
    // "Returns a DWORD value that contains the previous extended list-view control styles."
    SendMessage(
        win->hListView,                // [in] HWND   hWnd
        LVM_SETEXTENDEDLISTVIEWSTYLE,  // [in] UINT   Msg
        // "DWORD value that specifies which styles in lParam are to be affected."
        (DWORD) (                      // [in] WPARAM wParam
            LVS_EX_AUTOSIZECOLUMNS     // "Automatically size listview columns."
            | LVS_EX_DOUBLEBUFFER      // "Paints via double-buffering, which reduces flicker."
            | LVS_EX_FULLROWSELECT),   // "When an item is selected, the item and all its subitems are highlighted.
                                       //  This style is available only in conjunction with the LVS_REPORT style."
        // "DWORD value that specifies the extended list-view control styles to set."
        (DWORD) (                      // [in] LPARAM lParam
            LVS_EX_AUTOSIZECOLUMNS
            | LVS_EX_DOUBLEBUFFER
            | LVS_EX_FULLROWSELECT));

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-setwindowsubclass
    if (FALSE == SetWindowSubclass(win->hListView,        // [in] HWND         hWnd
                                   ListViewSubclassProc,  // [in] SUBCLASSPROC pfnSubclass
                                   ID_SUBCLASS_LISTVIEW,  // [in] UINT_PTR     uIdSubclass
                                   (DWORD_PTR) win))      // [in] DWORD_PTR    dwRefData
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                 // _In_ FILE          *stream
                                      L"SetWindowSubclass(hListView, ...)");  // _In_ const wchar_t *msg
    }

    // Before this function returns, the following window messages are received by wndproc: WM_PARENTNOTIFY
    win->hStaticTip =
        CreateWindowExW(
            0,                                    // [in]           DWORD     dwExStyle
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/static-controls
            WC_STATICW,                           // [in, optional] LPCWSTR   lpClassName
            win->layout.config.labelTipWStr.arr,  // [in, optional] LPCWSTR   lpWindowName
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                             // [in]           DWORD     dwStyle
                WS_CHILD  // The window is a child window. A window with this style cannot have a menu bar. This style cannot be used with the WS_POPUP style.
                | WS_VISIBLE  // The window is initially visible.
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/static-control-styles
                | SS_LEFT  // A simple rectangle and left-aligns the text in the rectangle. The text is formatted before it is displayed.
                           // Words that extend past the end of a line are automatically wrapped to the beginning of the next left-aligned line.
                           // Words that are longer than the width of the control are truncated.
                | SS_NOPREFIX),  // Prevents interpretation of any ampersand (&) characters in the control's text as accelerator prefix characters.
                                 // These are displayed with the ampersand removed and the next character in the string underlined.
                                 // This static control style may be included with any of the defined static controls.
                                 // You can combine SS_NOPREFIX with other styles.
                                 // This can be useful when filenames or other strings
                                 // that may contain an ampersand (&) must be displayed in a static control in a dialog box.
            win->layout.labelTipRectEx.r.left,    // [in]           int       X
            win->layout.labelTipRectEx.r.top,     // [in]           int       Y
            win->layout.labelTipRectEx.width,     // [in]           int       nWidth
            win->layout.labelTipRectEx.height,    // [in]           int       nHeight
            hWnd,                                 // [in, optional] HWND      hWndParent
            NULL,                                 // [in, optional] HMENU     hMenu
            createStruct->hInstance,              // [in, optional] HINSTANCE hInstance
            NULL);                                // [in, optional] LPVOID    lpParam

    if (NULL == win->hStaticTip)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                            // _In_ FILE *stream
            L"hStaticTip: CreateWindowExW(lpClassName[%ls])",  // _In_ const wchar_t *format
            WC_STATICW);                                       // ...
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: hStaticTip: %p\r\n", win->hStaticTip);

    // "This message does not return a value."
    SendMessage(
        win->hStaticTip,             // [in] HWND   hWnd
        WM_SETFONT,                  // [in] UINT   Msg
        (WPARAM) win->layout.hFont,  // [in] WPARAM wParam
        // "The low-order word of lParam specifies whether the control should be redrawn immediately upon setting the font.
        //  If this parameter is TRUE, the control redraws itself."
        MAKELPARAM(                  // [in] LPARAM lParam
            FALSE,  // [in] WORD loword
            0));    // [in] WORD hiword

    // Before this function returns, the following window messages are received by wndproc: WM_PARENTNOTIFY
    win->hButtonOk =
        CreateWindowExW(
            0,                                  // [in]           DWORD     dwExStyle
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/buttons
            WC_BUTTONW,                         // [in, optional] LPCWSTR   lpClassName
            L"&OK",                             // [in, optional] LPCWSTR   lpWindowName
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                           // [in]           DWORD     dwStyle
                WS_CHILD            // The window is a child window. A window with this style cannot have a menu bar.
                                    // This style cannot be used with the WS_POPUP style.
                | WS_VISIBLE        // The window is initially visible.
                | WS_TABSTOP        // The window is a control that can receive the keyboard focus when the user presses the TAB key.
                                    // Pressing the TAB key changes the keyboard focus to the next control with the WS_TABSTOP style.
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/button-styles
                | BS_CENTER         // Centers text horizontally in the button rectangle.
                | BS_VCENTER        // Places text in the middle (vertically) of the button rectangle.
                | BS_DEFPUSHBUTTON  // (default push button) Creates a push button that behaves like a BS_PUSHBUTTON style button, but has a distinct appearance.
                                    // If the button is in a dialog box, the user can select the button by pressing the ENTER key,
                                    // even when the button does not have the input focus.
                                    // This style is useful for enabling the user to quickly select the most likely (default) option.
                | BS_PUSHBUTTON     // Creates a push button that posts a WM_COMMAND message to the owner window when the user selects the button.
                | BS_TEXT),         // Specifies that the button displays text.
            win->layout.buttonOkRectEx.r.left,  // [in]           int       X
            win->layout.buttonOkRectEx.r.top,   // [in]           int       Y
            win->layout.buttonOkRectEx.width,   // [in]           int       nWidth
            win->layout.buttonOkRectEx.height,  // [in]           int       nHeight
            hWnd,                               // [in, optional] HWND      hWndParent
            (HMENU) IDC_BUTTON_OK,              // [in, optional] HMENU     hMenu
                                  // "For a child window, hMenu specifies the child-window identifier, an integer value used by a dialog box control to notify its parent about events.
                                  //  The application determines the child-window identifier; it must be unique for all child windows with the same parent window."
            createStruct->hInstance,            // [in, optional] HINSTANCE hInstance
            NULL);                              // [in, optional] LPVOID    lpParam

    if (NULL == win->hButtonOk)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                           // _In_ FILE *stream
            L"hButtonOk: CreateWindowExW(lpClassName[%ls])",  // _In_ const wchar_t *format
            WC_BUTTONW);                                      // ...
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: hButtonOk: %p\n", win->hButtonOk);

    // "This message does not return a value."
    SendMessage(
        win->hButtonOk,              // [in] HWND   hWnd
        WM_SETFONT,                  // [in] UINT   Msg
        (WPARAM) win->layout.hFont,  // [in] WPARAM wParam
        // "The low-order word of lParam specifies whether the control should be redrawn immediately upon setting the font.
        //  If this parameter is TRUE, the control redraws itself."
        MAKELPARAM(                    // [in] LPARAM lParam
            FALSE,  // [in] WORD loword
            0));    // [in] WORD hiword

    // Before this function returns, the following window messages are received by wndproc: WM_PARENTNOTIFY
    win->hButtonCancel =
        CreateWindowExW(
            0,                                      // [in]           DWORD     dwExStyle
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/buttons
            WC_BUTTONW,                             // [in, optional] LPCWSTR   lpClassName
            L"&Cancel",                             // [in, optional] LPCWSTR   lpWindowName
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                               // [in]           DWORD     dwStyle
                WS_CHILD         // The window is a child window. A window with this style cannot have a menu bar. This style cannot be used with the WS_POPUP style.
                | WS_VISIBLE     // The window is initially visible.
                | WS_TABSTOP     // The window is a control that can receive the keyboard focus when the user presses the TAB key.
                                 // Pressing the TAB key changes the keyboard focus to the next control with the WS_TABSTOP style.
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/button-styles
                | BS_CENTER      // Centers text horizontally in the button rectangle.
                | BS_VCENTER     // Places text in the middle (vertically) of the button rectangle.
                | BS_PUSHBUTTON  // Creates a push button that posts a WM_COMMAND message to the owner window when the user selects the button.
                | BS_TEXT),      // Specifies that the button displays text.
            win->layout.buttonCancelRectEx.r.left,  // [in]           int       X
            win->layout.buttonCancelRectEx.r.top,   // [in]           int       Y
            win->layout.buttonCancelRectEx.width,   // [in]           int       nWidth
            win->layout.buttonCancelRectEx.height,  // [in]           int       nHeight
            hWnd,                                   // [in, optional] HWND      hWndParent
            (HMENU) IDC_BUTTON_CANCEL,              // [in, optional] HMENU     hMenu
                                                    // "For a child window, hMenu specifies the child-window identifier, an integer value used by a dialog box control to notify its parent about events.
                                                    //  The application determines the child-window identifier; it must be unique for all child windows with the same parent window."
            createStruct->hInstance,                // [in, optional] HINSTANCE hInstance
            NULL);                                  // [in, optional] LPVOID    lpParam

    if (NULL == win->hButtonCancel)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                               // _In_ FILE *stream
            L"hButtonCancel: CreateWindowExW(lpClassName[%ls])",  // _In_ const wchar_t *format
            WC_BUTTONW);                                          // ...
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: hButtonCancel: %p\r\n", win->hButtonCancel);

    // "This message does not return a value."
    SendMessage(
        win->hButtonCancel,          // [in] HWND   hWnd
        WM_SETFONT,                  // [in] UINT   Msg
        (WPARAM) win->layout.hFont,  // [in] WPARAM wParam
        // "The low-order word of lParam specifies whether the control should be redrawn immediately upon setting the font.
        //  If this parameter is TRUE, the control redraws itself."
        MAKELPARAM(                    // [in] LPARAM lParam
            FALSE,  // [in] WORD loword
            0));    // [in] WORD hiword

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowshookexw
    win->hHookLowLevelKeyboard =
        SetWindowsHookEx(WH_KEYBOARD_LL,           // [in] int       idHook
                         LowLevelKeyboardProc,     // [in] HOOKPROC  lpfn
                         createStruct->hInstance,  // [in] HINSTANCE hmod
                         (DWORD) 0);               // [in] DWORD     dwThreadId

    if (NULL == win->hHookLowLevelKeyboard)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                     // _In_ FILE          *stream
                                      L"SetWindowsHookEx(WH_KEYBOARD_LL, ...)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createpopupmenu
    win->hPopupMenu = CreatePopupMenu();
    if (NULL == win->hPopupMenu)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                         // _In_ FILE          *stream
                                      L"NULL == CreatePopupMenu()");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-appendmenuw
    if (0 == AppendMenuW(win->hPopupMenu,                            // [in]           HMENU    hMenu
                         MF_OWNERDRAW,                               // [in]           UINT     uFlags
                         (UINT_PTR) IDM_POPUP_MENU_COPY_USERNAME,    // [in]           UINT_PTR uIDNewItem
                         (LPCWSTR) &POPUP_MENU_ITEM_COPY_USERNAME))  // [in, optional] LPCWSTR  lpNewItem
    {
        Win32LastErrorFPutWSThenAbort(
            stderr,  // _In_ FILE *stream
            L"0 == AppendMenuW(hPopupMenu, MF_OWNERDRAW, IDM_POPUP_MENU_COPY_USERNAME, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == AppendMenuW(win->hPopupMenu,                            // [in]           HMENU    hMenu
                         MF_OWNERDRAW,                               // [in]           UINT     uFlags
                         (UINT_PTR) IDM_POPUP_MENU_COPY_PASSWORD,    // [in]           UINT_PTR uIDNewItem
                         (LPCWSTR) &POPUP_MENU_ITEM_COPY_PASSWORD))  // [in, optional] LPCWSTR  lpNewItem
    {
        Win32LastErrorFPutWSThenAbort(
            stderr,  // _In_ FILE *stream
            L"0 == AppendMenuW(hPopupMenu, MF_OWNERDRAW, IDM_POPUP_MENU_COPY_PASSWORD, ...)");  // _In_ const wchar_t *msg
    }

    // Ref: https://www.codeproject.com/Articles/17339/Modifying-the-System-Menu
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmenu
    const HMENU hSystemMenu =
        GetSystemMenu(hWnd,    // [in] HWND hWnd,
                      // "If this parameter is FALSE, GetSystemMenu returns a handle to the copy of the window menu currently in use.
                      //  The copy is initially identical to the window menu, but it can be modified."
                      FALSE);  // [in] BOOL bRevert

    if (NULL == hSystemMenu)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                          // _In_ FILE *stream
                                      L"NULL == GetSystemMenu(hWnd, bRevert:FALSE)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-appendmenuw
    if (0 == AppendMenuW(hSystemMenu,                     // [in]           HMENU    hMenu
                         MF_STRING,                       // [in]           UINT     uFlags
                         IDM_SYSTEM_MENU_ABOUT,           // [in]           UINT_PTR uIDNewItem
                         L"&About " MACRO_APP_CAPTIONW))  // [in, optional] LPCWSTR  lpNewItem
    {
        Win32LastErrorFPutWSThenAbort(
            stderr,  // _In_ FILE *stream
            L"0 == AppendMenuW(hSystemMenu, MF_STRING, IDM_SYSTEM_MENU_ABOUT, ...)");  // _In_ const wchar_t *msg
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-getminmaxinfo?redirectedfrom=MSDN
// Ref: https://stackoverflow.com/questions/5794630/setting-a-windows-minimum-and-maximum-size-using-winapi
// Note: During resize, this is sent *before* WM_SIZE.
void
WindowProc_WM_GETMINMAXINFO(_In_ const HWND   hWnd,
                            __attribute__((unused))
                            _In_ const WPARAM wParam,
                            _In_ const LPARAM lParam)
{
    // @Nullable
    const struct Window *win =
        Win32WindowHandleTryGetWindowPtr(hWnd,                                           // _In_ const HWND     hWnd
                                         WINDOW_PTR_INDEX,                               // _In_ const int      index
                                         L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description
    if (NULL != win)
    {
        MINMAXINFO *lpMINMAXINFO = (MINMAXINFO *) lParam;
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-minmaxinfo
        // "The minimum tracking width (x member) and the minimum tracking height (y member) of the window."
        // Ref: https://stackoverflow.com/a/22261818/257299
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsystemmetrics
        // SM_CXMINTRACK: The minimum tracking width of a window, in pixels.
        //                The user cannot drag the window frame to a size smaller than these dimensions.
        //                A window can override this value by processing the WM_GETMINMAXINFO message.
        lpMINMAXINFO->ptMinTrackSize = (POINT) {.x = win->layout.windowNonClientRectEx.width,
                                                .y = win->layout.windowNonClientRectEx.height};
    }
}

void
ShowKeyboardShortcutsMessageBox(_In_ const HWND hWnd)
{
    const struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    // Intentional: We need to set an *unscaled* logical font.
    LOGFONTW logicalFont = win->layout.logicalFont;
    logicalFont.lfHeight = win->layout.config.fontPointSize;

    __attribute__((unused))
    const LONG clickedButtonId =
        Win32MessageBoxCreate(
            hWnd,                            // _In_opt_ const HWND              nullableParentHWnd
            &logicalFont,                    // _In_opt_ const LOGFONTW         *nullableLogicalFont
            &WIN32_WSTR_FROM_CONST_LITERAL(  // _In_     const struct Win32WStr *textWStr
                L"List of shortcut keys:"
                L"\n"
                L"\nEscape: Hide the main window"
                L"\nReturn: Copy the selected password to the clipboard, then hide the main window"
                L"\nCtrl+C: Copy the selected username to the clipboard"
                L"\nAlt+F4: Exit the application"
                L"\n"),
            &APP_CAPTION_WSTR,               // _In_     const struct Win32WStr *captionWStr
            (UINT) (                         // _In_     const UINT              type
                MB_ICONINFORMATION  // "An icon consisting of a lowercase letter i in a circle appears in the message box."
                | MB_OK             // "The message box contains one push button: OK. This is the default."
                | WIN32_MESSAGE_BOX_MESSAGE_HAS_SUNKEN_BORDER));
}

void
ShowAboutMessageBox(_In_ const HWND hWnd)
{
    const struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    struct Win32MessageBoxBuilder *b = Win32MessageBoxBuilderCreate();

    Win32MessageBoxBuilderSetCaption(b,                   // _Inout_ struct Win32MessageBoxBuilder *b
                                     &APP_CAPTION_WSTR);  // _In_    const struct Win32WStr        *captionWStr

    Win32MessageBoxBuilderSetSystemIcon(b,                 // _Inout_ struct Win32MessageBoxBuilder *b
                                        IDI_INFORMATION);  // _In_    const wchar_t                 *idiValue

    // Intentional: We need to set an *unscaled* logical font.
    LOGFONTW logicalFont = win->layout.logicalFont;
    logicalFont.lfHeight = win->layout.config.fontPointSize;

    Win32MessageBoxBuilderSetFont(b,              // _Inout_  struct Win32MessageBoxBuilder *b
                                  &logicalFont);  // _In_opt_ const LOGFONT                 *nullableLogicalFont

    const struct Win32WStr messageWStr = WIN32_WSTR_FROM_CONST_LITERAL(
        L"Passport: A Simple Password Manager"
        L"\n"
        L"\nGitHub project: ");

    const struct Win32WStr urlWStr = WIN32_WSTR_FROM_CONST_LITERAL(
        L"https://github.com/kevinarpe/nuwin32/tree/master/passport");

    const struct Win32WStr messageWStr2 = WIN32_WSTR_FROM_CONST_LITERAL(
        L"\n"
        L"\nAuthor: Kevin Connor ARPE (アープ・ケビン・コーナ)"
        L"\nEmail: kevinarpe@gmail.com");

    Win32MessageBoxBuilderSetMessage(b,                                          // _Inout_ struct Win32MessageBoxBuilder        *b
                                     3,                                          // _In_    const size_t                          count
                                     Win32MessageBoxRichEditActionCreateAppend(  // _In_    struct Win32MessageBoxRichEditAction *action
                                         &messageWStr,  // _In_ const struct Win32WStr *textWStr
                                         0),            // _In_ const DWORD             textEffects
                                     Win32MessageBoxRichEditActionCreateAppendUrl(  // _In_    struct Win32MessageBoxRichEditAction *action
                                         &urlWStr,   // _In_ const struct Win32WStr *textWStr
                                         0,          // _In_ const DWORD             textEffects
                                         &urlWStr),  // _In_ const struct Win32WStr *urlWStr
                                     Win32MessageBoxRichEditActionCreateAppend(  // _In_    struct Win32MessageBoxRichEditAction *action
                                         &messageWStr2,  // _In_ const struct Win32WStr *textWStr
                                         0));            // _In_ const DWORD             textEffects

    Win32MessageBoxBuilderSetMessageHasSunkenBorder(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                                    true);  // _In_    const bool                     hasSunkenBorder

    Win32MessageBoxBuilderSetButtons(b,   // _Inout_ struct Win32MessageBoxBuilder *b
                                     1,   // _In_    const size_t                   count
                                     (struct Win32MessageBoxButton) {
                                         .id = IDOK,
                                         .labelWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"&OK"),
                                     });  // _In_    struct Win32MessageBoxButton   button

    Win32MessageBoxBuilderSetDefaultButtonId(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                             IDOK);  // _In_    const LONG                     defaultButtonId

    Win32MessageBoxBuilderSetEscapeButtonId(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                            IDOK);  // _In_    const LONG                     escapeButtonId

    const HWND hWndMsgBox =
        Win32MessageBoxCreateWindow(
            hWnd,  // _In_opt_ const HWND                           nullableParentHWnd
            b);    // _In_     const struct Win32MessageBoxBuilder *b

    __attribute__((unused))
    const LONG clickedButtonId =
        Win32MessageBoxShow(
            hWndMsgBox,                                  // _In_ const HWND                                   hWndMsgBox,
            WIN32_MESSAGE_BOX_DESTORY_AFTER_CLOSE_YES);  // _In_ const enum EWin32MessageBoxDestroyAfterClose destroyAfterClose

    WIN32_DEBUG_BREAKPOINT;
}

// Ref: https://learn.microsoft.com/en-us/previous-versions/windows/desktop/legacy/ms686736(v=vs.85)
DWORD WINAPI
OpenJsonConfigThreadProc(_In_ void *data)
{
    WIN32_ASSERT(NULL != data);  // _In_ const bool assertResult

    WIN32_DEBUG_LOGW(stdout, L"INFO: OpenJsonConfigThreadProc: Begin");

    const struct Window *win = (const struct Window *) data;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/shellapi/ns-shellapi-shellexecuteinfow
    SHELLEXECUTEINFOW sei = {0};
    sei.cbSize = sizeof(SHELLEXECUTEINFOW);
    // "Use to indicate that the hProcess member receives the process handle."
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.hwnd = win->hWnd;
    sei.lpVerb = L"open";
    sei.lpFile = L"notepad.exe";
    sei.lpParameters = win->configFilePathWStr.arr;
    sei.nShow = SW_SHOWNORMAL;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shellexecuteexw
    if (0 == ShellExecuteExW(&sei))  // [in, out] SHELLEXECUTEINFOW *pExecInfo
    {
        Win32LastErrorFPutWSThenAbort(stderr,                         // _In_ FILE          *stream
                                      L"0 == ShellExecuteExW(...)");  // _In_ const wchar_t *msg
    }

    WIN32_ASSERT(NULL != sei.hProcess);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitforsingleobject
    const DWORD waitResult =
        WaitForSingleObject(
            sei.hProcess, // [in] HANDLE hHandle,
            INFINITE);    // [in] DWORD  dwMilliseconds

    if (WAIT_FAILED == waitResult)
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"WAIT_FAILED == WaitForSingleObject(sei.hProcess, INFINITE)");  // _In_ const wchar_t *msg
    }

    WIN32_ASSERTF(WAIT_OBJECT_0 == waitResult,           // _In_ const bool     assertResult
                  L"WAIT_OBJECT_0:%u == waitResult:%u",  // _In_ const wchar_t *format
                  WAIT_OBJECT_0, waitResult);            // _In_ ...

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-closehandle
    if (0 == CloseHandle(sei.hProcess))  // [in] HANDLE hObject
    {
        Win32LastErrorFPutWSThenAbort(stderr,                              // _In_ FILE          *stream
                                      L"0 == CloseHandle(sei.hProcess)");  // _In_ const wchar_t *msg
    }

    // Intentional: Async not sync (SendMessage)
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postmessagew
    if (0 == PostMessageW(win->hWnd,                        // [in, optional] HWND   hWnd
                          CUSTOM_WM_OPEN_JSON_CONFIG_DONE,  // [in]           UINT   Msg
                          0,                                // [in]           WPARAM wParam
                          0))                               // [in]           LPARAM lParam
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"0 == PostMessageW(win->hWnd, CUSTOM_WM_OPEN_JSON_CONFIG_DONE, 0, 0)");  // _In_ const wchar_t *msg
    }

    WIN32_DEBUG_LOGW(stdout, L"INFO: OpenJsonConfigThreadProc: End");

    return 0;
}

void
OpenJsonConfig(_In_ struct Window *win)
{
    DWORD threadId = 0;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-createthread
    const HANDLE hThread =
        CreateThread(
            // "If lpThreadAttributes is NULL, the thread gets a default security descriptor and the handle cannot be inherited."
            NULL,                       // [in, optional]  LPSECURITY_ATTRIBUTES   lpThreadAttributes,
            // "If this parameter is zero, the new thread uses the default size for the executable."
            0,                          // [in]            SIZE_T                  dwStackSize,
            &OpenJsonConfigThreadProc,  // [in]            LPTHREAD_START_ROUTINE  lpStartAddress,
            win,                        // [in, optional]  __drv_aliasesMem LPVOID lpParameter,
            // "The thread runs immediately after creation."
            0,                          // [in]            DWORD                   dwCreationFlags,
            &threadId);                 // [out, optional] LPDWORD                 lpThreadId

    if (NULL == hThread)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                         // _In_ FILE          *stream
                                      L"NULL == CreateThread(..., &OpenJsonConfigThreadProc, win, ...)");  // _In_ const wchar_t *msg
    }

    win->nullableOpenJsonConfigHThread = hThread;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enablemenuitem
    if (-1 == EnableMenuItem(win->menuBar.hFileMenu,          // [in] HMENU hMenu
                             IDM_MENU_FILE_OPEN_JSON_CONFIG,  // [in] UINT  uIDEnableItem
                             MF_BYCOMMAND | MF_GRAYED))       // [in] UINT  uEnable
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                               // _In_ const wchar_t *format
                                      L"-1 == EnableMenuItem(win->menuBar.hFileMenu, IDM_MENU_FILE_OPEN_JSON_CONFIG, MF_BYCOMMAND | MF_GRAYED)");
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-command
// "Use of the wParam and lParam parameters are summarized here.
//  Message Source | wParam (high word)                | wParam (low word)              | lParam
//  Menu           | 0                                 | Menu identifier (IDM_*)        | 0
//  Accelerator    | 1                                 | Accelerator identifier (IDM_*) | 0
//  Control        | Control-defined notification code | Control identifier             | Handle to the control window"
void
WindowProc_WM_COMMAND(_In_ const HWND   hWnd,
                      _In_ const WPARAM wParam,
                      _In_ const LPARAM lParam)
{
    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description
    bool mustHideMainWindow = false;
    bool mustCopyUsername = false;
    bool mustCopyPassword = false;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/lbn-dblclk
    // "wParam: The LOWORD contains the identifier of the list box. The HIWORD specifies the notification code.
    //  lParam: Handle to the list box."
    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/bn-clicked
    // "wParam: The LOWORD contains the button's control identifier. The HIWORD specifies the notification code.
    //  lParam: A handle to the button."
/*    if (IDC_LISTBOX == LOWORD(wParam) && LBN_DBLCLK == HIWORD(wParam))
    {
        __attribute__((unused))
        const HWND hListBox = (HWND) lParam;
        mustCopyPassword = TRUE;
        mustHideMainWindow = TRUE;
    }
    else*/ if (IDC_BUTTON_OK == LOWORD(wParam) && BN_CLICKED == HIWORD(wParam))
    {
        __attribute__((unused))
        const HWND hButtonOk = (HWND) lParam;
        mustCopyPassword = true;
    }
    else if (IDC_BUTTON_CANCEL == LOWORD(wParam) && BN_CLICKED == HIWORD(wParam))
    {
        __attribute__((unused))
        const HWND hButtonCancel = (HWND) lParam;
        mustHideMainWindow = true;
    }
    else if (0 == HIWORD(wParam) && IDM_MENU_FILE_OPEN_JSON_CONFIG == LOWORD(wParam))
    {
        OpenJsonConfig(win);  // _In_ const struct Window *win
    }
    else if ((0 == HIWORD(wParam) && IDM_MENU_FILE_EXIT == LOWORD(wParam))
             || (1 == HIWORD(wParam) && IDM_ACCEL_EXIT == LOWORD(wParam)))  // TODO: Does not work on Linux/Wine!
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postmessagew       
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close
        if (0 == PostMessageW(hWnd,      // [in, optional] HWND   hWnd,
                              WM_CLOSE,  // [in]           UINT   Msg,
                              // "This parameter is not used."
                              0,         // [in]           WPARAM wParam,
                              // "This parameter is not used."
                              0))        // [in]           LPARAM lParam
        {
            Win32LastErrorFPutWSThenAbort(stderr,                                 // _In_ FILE          *stream
                                          L"PostMessageW(hWnd, WM_CLOSE, ...)");  // _In_ const wchar_t *msg
        }
    }
    else if ((0 == HIWORD(wParam) && IDM_MENU_EDIT_COPY_USERNAME == LOWORD(wParam))
             || (1 == HIWORD(wParam) && IDM_ACCEL_CTRL_C == LOWORD(wParam)))  // TODO: Does not work on Linux/Wine!
    {
        mustCopyUsername = true;
    }
    else if ((0 == HIWORD(wParam) && IDM_MENU_EDIT_COPY_PASSWORD == LOWORD(wParam))
             || (1 == HIWORD(wParam) && IDM_ACCEL_RETURN == LOWORD(wParam)))
    {
        mustCopyPassword = true;
    }
    else if ((0 == HIWORD(wParam) && IDM_MENU_WINDOW_HIDE == LOWORD(wParam))
             || (1 == HIWORD(wParam) && IDM_ACCEL_ESCAPE == LOWORD(wParam)))
    {
        mustHideMainWindow = true;
    }
    else if (0 == HIWORD(wParam) && IDM_MENU_HELP_KEYBOARD_SHORTCUTS == LOWORD(wParam))
    {
        ShowKeyboardShortcutsMessageBox(hWnd);  // _In_ const HWND hWnd
    }
    else if (0 == HIWORD(wParam) && IDM_MENU_HELP_ABOUT == LOWORD(wParam))
    {
        ShowAboutMessageBox(hWnd);  // _In_ const HWND hWnd
    }
    //
    if (mustCopyUsername)
    {
        mustHideMainWindow = false;  // explicit
        CopyUsername(win,                             // _In_ struct Window                    *win
                     // If nothing is selected, then Ctrl+C will do nothing.
                     ECopyFailIfNoSelectedIndex_No);  // _In_ const ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex)
    }
    //
    if (mustCopyPassword)
    {
        mustHideMainWindow = true;
        CopyPassword(win,                             // _In_ struct Window                    *win
                     // If nothing is selected, then Ctrl+C will do nothing.
                     ECopyFailIfNoSelectedIndex_No);  // _In_ const ECopyFailIfNoSelectedIndex  eCopyFailIfNoSelectedIndex)
    }
    //
    if (mustHideMainWindow)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-showwindow
        // "If the window was previously visible, the return value is nonzero.
        //  If the window was previously hidden, the return value is zero."
        ShowWindow(win->hWnd,  // [in] HWND hWnd,
                   SW_HIDE);   // [in] int  nCmdShow
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-size
void
WindowProc_WM_SIZE(__attribute__((unused))
                   _In_ const HWND   hWnd,
                   _In_ const WPARAM wParam,
                   _In_ const LPARAM lParam)
{
/*    _logMessage(L"WM_SIZE", wParam, lParam, _printfLParamWM_SIZE,
                L"SIZE_MAXHIDE", (WPARAM) 4, L"SIZE_MAXIMIZED", (WPARAM) 2, L"SIZE_MAXSHOW", (WPARAM) 3, L"SIZE_MINIMIZED", (WPARAM) 1, L"SIZE_RESTORED", (WPARAM) 0,
                NULL);*/
    const struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description
    if (false == win->isInitDone)
    {
        return;
    }

    if (SIZE_MINIMIZED == wParam)
    {
        return;
    }

    // The low-order word of lParam specifies the new width of the client area.
    const DWORD dwWidth  = LOWORD(lParam);
    // The high-order word of lParam specifies the new height of the client area.
    const DWORD dwHeight = HIWORD(lParam);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos
    if (0 == SetWindowPos(win->hListView,                  // [in]           HWND hWnd
                          NULL,                            // [in, optional] HWND hWndInsertAfter
                          win->layout.scaledSpacing,       // [in]           int  X
                                                           // [in]           int  Y
                          win->layout.scaledSpacing + win->layout.labelDescRectEx.height + win->layout.scaledSpacing,
                                                           // [in]           int  cx
                          dwWidth - win->layout.scaledSpacing - win->layout.scaledSpacing,
                                                           // [in]           int  cy
                          dwHeight - win->layout.scaledSpacing - win->layout.buttonOkRectEx.height
                              - win->layout.scaledSpacing - win->layout.labelTipRectEx.height
                              - win->layout.scaledSpacing - win->layout.scaledSpacing
                              - win->layout.labelDescRectEx.height - win->layout.scaledSpacing,
                          SWP_NOACTIVATE | SWP_NOZORDER))  // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                            // _In_ FILE          *stream
                                      L"SetWindowPos(hListView, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hStaticTip,                              // [in]           HWND hWnd
                          NULL,                                         // [in, optional] HWND hWndInsertAfter
                          win->layout.scaledSpacing,                    // [in]           int  X
                                                                        // [in]           int  Y
                          dwHeight - win->layout.scaledSpacing - win->layout.buttonOkRectEx.height
                              - win->layout.scaledSpacing - win->layout.labelTipRectEx.height,
                          0,                                            // [in]           int  cx
                          0,                                            // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER))  // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                             // _In_ FILE          *stream
                                      L"SetWindowPos(hStaticTip, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hButtonOk,                               // [in]           HWND hWnd
                          NULL,                                         // [in, optional] HWND hWndInsertAfter
                                                                        // [in]           int  X
                          win->layout.scaledSpacing,
                                                                        // [in]           int  Y
                          dwHeight - win->layout.scaledSpacing - win->layout.buttonOkRectEx.height,
                          0,                                            // [in]           int  cx
                          0,                                            // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER))  // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                            // _In_ FILE          *stream
                                      L"SetWindowPos(hButtonOk, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hButtonCancel,                           // [in]           HWND hWnd
                          NULL,                                         // [in, optional] HWND hWndInsertAfter
                                                                        // [in]           int  X
                          dwWidth - win->layout.scaledSpacing - win->layout.buttonCancelRectEx.width,
                                                                        // [in]           int  Y
                          dwHeight - win->layout.scaledSpacing - win->layout.buttonCancelRectEx.height,
                          0,                                            // [in]           int  cx
                          0,                                            // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER))  // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                // _In_ FILE          *stream
                                      L"SetWindowPos(hButtonCancel, ...)");  // _In_ const wchar_t *msg
    }
}

void
WindowProc_WM_SETFOCUS(_In_ const HWND   hWnd,
                       __attribute__((unused))
                       _In_ const WPARAM wParam,
                       __attribute__((unused))
                       _In_ const LPARAM lParam)
{
    const struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    Win32SetFocusOrAbort(win->hListView,           // _In_opt_ HWND           hNullableWnd
                         L"SetFocus(hListView)");  // _In_     const wchar_t *errorFormat
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged
void
WindowProc_WM_DPICHANGED(_In_ const HWND   hWnd,
                         _In_ const WPARAM wParam,
                         _In_ const LPARAM lParam)
{
    const WORD xDpi = LOWORD(wParam);
    const WORD yDpi = HIWORD(wParam);

    // "The values of the X-axis and the Y-axis are identical for Windows apps."
    WIN32_ASSERTF(xDpi == yDpi,             // _In_ const bool     assertResult
                  L"xDpi:%hu == yDpi:%hu",  // _In_ const wchar_t *format
                  xDpi, yDpi);              // _In_ ...

    // "A pointer to a RECT structure that provides a suggested size and position of the current window scaled for the new DPI.
    //  The expectation is that apps will reposition and resize windows based on the suggestions provided by lParam when handling this message."
    __attribute__((unused))
    const RECT *rect = (RECT *) lParam;

    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    // TODO: If window is dragged between monitors with diff DPI, this will not work!  This func always centers on main monitor.
    // Ref: https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows
    // "Common Pitfalls (Win32): Not using the suggested rectangle that is provided in WM_DPICHANGED"
    WindowLayoutInit(win->hWnd, &win->layout.createStruct);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos
    if (0 == SetWindowPos(win->hWnd,                                 // [in]           HWND hWnd
                          NULL,                                      // [in, optional] HWND hWndInsertAfter
                          // "The new position of the left side of the window, in client coordinates."
                          // Note: For top-level windows (NULL == hWndParent), "client coordinates" are actually "screen coordinates".
                          win->layout.windowNonClientRectEx.r.left,  // [in]           int  X
                          win->layout.windowNonClientRectEx.r.top,   // [in]           int  Y
                          // "The new width of the window, in pixels."
                          win->layout.windowNonClientRectEx.width,   // [in]           int  cx
                          // "The new height of the window, in pixels."
                          win->layout.windowNonClientRectEx.height,  // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))            // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                       // _In_ FILE          *stream
                                      L"SetWindowPos(hWnd, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hStaticDesc,                    // [in]           HWND hWnd
                          NULL,                                // [in, optional] HWND hWndInsertAfter
                          win->layout.labelDescRectEx.r.left,  // [in]           int  X
                          win->layout.labelDescRectEx.r.top,   // [in]           int  Y
                          win->layout.labelDescRectEx.width,   // [in]           int  cx
                          win->layout.labelDescRectEx.height,  // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))      // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                              // _In_ FILE          *stream
                                      L"SetWindowPos(hStaticDesc, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hListView,                    // [in]           HWND hWnd
                          NULL,                              // [in, optional] HWND hWndInsertAfter
                          win->layout.listViewRectEx.r.left,  // [in]           int  X
                          win->layout.listViewRectEx.r.top,   // [in]           int  Y
                          win->layout.listViewRectEx.width,   // [in]           int  cx
                          win->layout.listViewRectEx.height,  // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))    // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                           // _In_ FILE          *stream
                                      L"SetWindowPos(hListView, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hStaticTip,                    // [in]           HWND hWnd
                          NULL,                               // [in, optional] HWND hWndInsertAfter
                          win->layout.labelTipRectEx.r.left,  // [in]           int  X
                          win->layout.labelTipRectEx.r.top,   // [in]           int  Y
                          win->layout.labelTipRectEx.width,   // [in]           int  cx
                          win->layout.labelTipRectEx.height,  // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))     // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                             // _In_ FILE          *stream
                                      L"SetWindowPos(hStaticTip, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hButtonOk,                     // [in]           HWND hWnd
                          NULL,                               // [in, optional] HWND hWndInsertAfter
                          win->layout.buttonOkRectEx.r.left,  // [in]           int  X
                          win->layout.buttonOkRectEx.r.top,   // [in]           int  Y
                          win->layout.buttonOkRectEx.width,   // [in]           int  cx
                          win->layout.buttonOkRectEx.height,  // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))     // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                            // _In_ FILE          *stream
                                      L"SetWindowPos(hButtonOk, ...)");  // _In_ const wchar_t *msg
    }

    if (0 == SetWindowPos(win->hButtonCancel,                     // [in]           HWND hWnd
                          NULL,                                   // [in, optional] HWND hWndInsertAfter
                          win->layout.buttonCancelRectEx.r.left,  // [in]           int  X
                          win->layout.buttonCancelRectEx.r.top,   // [in]           int  Y
                          win->layout.buttonCancelRectEx.width,   // [in]           int  cx
                          win->layout.buttonCancelRectEx.height,  // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))         // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                // _In_ FILE          *stream
                                      L"SetWindowPos(hButtonCancel, ...)");  // _In_ const wchar_t *msg
    }
}

bool
WindowProc_WM_MEASUREITEM_Try(_In_ const HWND   hWnd,
                              _In_ const WPARAM wParam,
                              _In_ const LPARAM lParam)
{
    WindowLayoutPreInitFirst(hWnd);  // _In_ const HWND hWnd

    const bool b = ListViewSubclassProc_WM_MEASUREITEM_Try(wParam,        // _In_    const WPARAM   wParam
                                                           lParam,        // _In_    const LPARAM   lParam
                                                           &global.win);  // _Inout_ struct Window *win
    return b;
}

bool
WindowProc_WM_DRAWITEM_Try(_In_ const HWND   hWnd,
                           _In_ const WPARAM wParam,
                           _In_ const LPARAM lParam)
{
    WIN32_ASSERTF(hWnd == global.win.hWnd,           // _In_ const bool     assertResult
                  L"hWnd:%p == global.win.hWnd:%p",  // _In_ const wchar_t *format
                  hWnd, global.win.hWnd);            // _In_ ...

    const bool b = ListViewSubclassProc_WM_DRAWITEM_Try(wParam,        // _In_    const WPARAM   wParam
                                                        lParam,        // _In_    const LPARAM   lParam
                                                        &global.win);  // _Inout_ struct Window *win
    return b;
}

void
WindowProc_CUSTOM_WM_OPEN_JSON_CONFIG_DONE(_In_ const HWND   hWnd,
                                           __attribute__((unused))
                                           _In_ const WPARAM wParam,
                                           __attribute__((unused))
                                           _In_ const LPARAM lParam)
{
    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitforsingleobject
    const DWORD waitResult =
        WaitForSingleObject(
            win->nullableOpenJsonConfigHThread, // [in] HANDLE hHandle,
            INFINITE);                          // [in] DWORD  dwMilliseconds

    if (WAIT_FAILED == waitResult)
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"WAIT_FAILED == WaitForSingleObject(win->nullableOpenJsonConfigHThread, INFINITE)");  // _In_ const wchar_t *msg
    }

    WIN32_ASSERTF(WAIT_OBJECT_0 == waitResult,           // _In_ const bool     assertResult
                  L"WAIT_OBJECT_0:%u == waitResult:%u",  // _In_ const wchar_t *format
                  WAIT_OBJECT_0, waitResult);            // _In_ ...

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/handleapi/nf-handleapi-closehandle
    if (0 == CloseHandle(win->nullableOpenJsonConfigHThread))  // [in] HANDLE hObject
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"0 == CloseHandle(win->nullableOpenJsonConfigHThread)");  // _In_ const wchar_t *msg
    }

    win->nullableOpenJsonConfigHThread = NULL;

    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;
    struct Config config = CONFIG_EMPTY;

    if (false == ConfigTryParseFile(&win->configFilePathWStr,  // _In_  const struct Win32WStr *filePathWStr
                                    &config,                   // _Out_ struct Config          *config
                                    &errorWStr))               // _Out_ struct Win32WStr       *errorWStr
    {
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strstr-wcsstr-mbsstr-mbsstr-l?view=msvc-170
        // @Nullable
        wchar_t *p = wcsstr(errorWStr.arr,  // const wchar_t *str,
                             L": Error");    // const wchar_t *strSearch
        if (NULL != p)
        {
            p[1] = L'\n';
        }

        // Intentional: We need to set an *unscaled* logical font.
        LOGFONTW logicalFont = win->layout.logicalFont;
        logicalFont.lfHeight = win->layout.config.fontPointSize;

        __attribute__((unused))
        const LONG clickedButtonId =
            Win32MessageBoxCreate(
                hWnd,           // _In_opt_ const HWND              nullableParentHWnd
                &logicalFont,   // _In_opt_ const LOGFONTW         *nullableLogicalFont
                &errorWStr,     // _In_     const struct Win32WStr *textWStr
            &APP_CAPTION_WSTR,  // _In_     const struct Win32WStr *captionWStr
            (UINT) (            // _In_     const UINT              type
                MB_ICONEXCLAMATION  // "An exclamation-point icon appears in the message box."
                | MB_OK             // "The message box contains one push button: OK. This is the default."
                | WIN32_MESSAGE_BOX_MESSAGE_HAS_SUNKEN_BORDER));

        Win32WStrFreeDataOrAbort(&errorWStr);  // _Inout_ struct Win32WStr *wstr
    }
    else {
        ConfigFreeDataOrAbort(&win->config);  // _Inout_ struct Config *config

        win->config = config;

        ReloadListViewItemsFromConfig(win);  // _In_ const struct Window *win

        // Intentional: We need to set an *unscaled* logical font.
        LOGFONTW logicalFont = win->layout.logicalFont;
        logicalFont.lfHeight = win->layout.config.fontPointSize;

        __attribute__((unused))
        const LONG clickedButtonId =
            Win32MessageBoxCreate(
                hWnd,               // _In_opt_ const HWND              nullableParentHWnd
                &logicalFont,       // _In_opt_ const LOGFONTW         *nullableLogicalFont
                &WIN32_WSTR_FROM_CONST_LITERAL(L"JSON config reloaded."),  // _In_     const struct Win32WStr *textWStr
                &APP_CAPTION_WSTR,  // _In_     const struct Win32WStr *captionWStr
                (UINT) (            // _In_     const UINT              type
                    MB_ICONINFORMATION  // "An icon consisting of a lowercase letter i in a circle appears in the message box."
                    | MB_OK));          // "The message box contains one push button: OK. This is the default."

        WIN32_DEBUG_BREAKPOINT;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enablemenuitem
    if (-1 == EnableMenuItem(win->menuBar.hFileMenu,          // [in] HMENU hMenu
                             IDM_MENU_FILE_OPEN_JSON_CONFIG,  // [in] UINT  uIDEnableItem
                             MF_BYCOMMAND | MF_ENABLED))      // [in] UINT  uEnable
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                               // _In_ const wchar_t *format
                                      L"-1 == EnableMenuItem(win->menuBar.hFileMenu, IDM_MENU_FILE_OPEN_JSON_CONFIG, MF_BYCOMMAND | MF_ENABLED)");
    }
}

/**
 * @param result
 *        result if return value is {@code true}
 *
 * @return {@code true} if message processed and {@code result} is set
 *         {@code false} if message not processed and {@code result} is unset
 */
// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-syscommand
bool
WindowProc_WM_SYSCOMMAND(_In_ const HWND    hWnd,
                         // "The type of system command requested."
                         _In_ const WPARAM  wParam,
                         // "The low-order word specifies the horizontal position of the cursor, in screen coordinates,
                         //  if a window menu command is chosen with the mouse. Otherwise, this parameter is not used.
                         //  The high-order word specifies the vertical position of the cursor, in screen coordinates,
                         //  if a window menu command is chosen with the mouse.
                         //  This parameter is 1 if the command is chosen using a system accelerator, or zero if using a mnemonic."
                         __attribute__((unused))
                         _In_ const LPARAM  lParam,
                         _Out_ LRESULT     *result)
{
    WIN32_ASSERT(NULL != result);  // _In_ const bool assertResult

    if (IDM_SYSTEM_MENU_ABOUT == wParam)
    {
        ShowAboutMessageBox(hWnd);  // _In_ const HWND hWnd
        // "An application should return zero if it processes this message."
        *result = 0;
        return true;
    }
    return false;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close
void
WindowProc_WM_CLOSE(_In_ const HWND   hWnd,
                    // "This parameter is not used."
                    _In_ const WPARAM wParam,
                    // "This parameter is not used."
                    _In_ const LPARAM lParam)
{
    const struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,                                           // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,                               // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    // Intentional: We need to set an *unscaled* logical font.
    LOGFONTW logicalFont = win->layout.logicalFont;
    logicalFont.lfHeight = win->layout.config.fontPointSize;

    const LONG clickedButtonId =
        Win32MessageBoxCreate(
            hWnd,                                      // _In_opt_ const HWND              nullableParentHWnd
            &logicalFont,                              // _In_opt_ const LOGFONTW         *nullableLogicalFont
            &WIN32_WSTR_FROM_CONST_LITERAL(L"Exit?"),  // _In_     const struct Win32WStr *textWStr
            &APP_CAPTION_WSTR,                         // _In_     const struct Win32WStr *captionWStr
            (UINT) (                                   // _In_     const UINT              type
                MB_ICONQUESTION     // "A question-mark icon appears in the message box."
                | MB_OKCANCEL       // "The message box contains two push buttons: OK and Cancel."
                | MB_DEFBUTTON2));  // "The second button is the default button."

    if (IDOK == clickedButtonId)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-defwindowprocw
        // "By default, the DefWindowProcW function calls the DestroyWindow function to destroy the window."
        __attribute__((unused))
        const LRESULT x = DefWindowProcW(hWnd,      // [in] HWND   hWnd
                                         WM_CLOSE,  // [in] UINT   Msg
                                         wParam,    // [in] WPARAM wParam
                                         lParam);   // [in] LPARAM lParam
        return;
    }
}

// Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nc-winuser-wndproc
LRESULT CALLBACK
WindowProc(_In_ const HWND   hWnd,
           _In_ const UINT   uMsg,
           _In_ const WPARAM wParam,
           _In_ const LPARAM lParam)
{
//    DEBUG_LOGWF(stdout, L"INFO: WindowProc(HWND hWnd[%p], UINT uMsg[%u/%ls], WPARAM wParam[%llu]hi:%lu,lo:%lu, LPARAM lParam[%lld])\n",
//                hWnd, uMsg, Win32MsgToText(uMsg), wParam, HIWORD(wParam), LOWORD(wParam), lParam);
    switch (uMsg)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-create
        case WM_CREATE:
        {
            WindowProc_WM_CREATE(hWnd,     // _In_ const HWND   hWnd
                                 wParam,   // _In_ const WPARAM wParam
                                 lParam);  // _In_ const LPARAM lParam
            // "If an application processes this message, it should return zero to continue creation of the window."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-getminmaxinfo?redirectedfrom=MSDN
        // Ref: https://stackoverflow.com/questions/5794630/setting-a-windows-minimum-and-maximum-size-using-winapi
        // Note: During resize, this is sent *before* WM_SIZE.
        case WM_GETMINMAXINFO:
        {
            WindowProc_WM_GETMINMAXINFO(hWnd,     // _In_ const HWND   hWnd
                                        wParam,   // _In_ const WPARAM wParam
                                        lParam);  // _In_ const LPARAM lParam
            // "If an application processes this message, it should return zero."
            return 0;
        }
        case WM_COMMAND:
        {
            WindowProc_WM_COMMAND(hWnd,     // _In_ const HWND   hWnd
                                  wParam,   // _In_ const WPARAM wParam
                                  lParam);  // _In_ const LPARAM lParam
            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-size
        case WM_SIZE:
        {
            WindowProc_WM_SIZE(hWnd,     // _In_ const HWND   hWnd
                               wParam,   // _In_ const WPARAM wParam
                               lParam);  // _In_ const LPARAM lParam
            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-setfocus
        // "Sent to a window after it has gained the keyboard focus."
        case WM_SETFOCUS:
        {
            WindowProc_WM_SETFOCUS(hWnd,     // _In_ const HWND   hWnd
                                   wParam,   // _In_ const WPARAM wParam
                                   lParam);  // _In_ const LPARAM lParam
            // "An application should return zero if it processes this message."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged
        case WM_DPICHANGED:
        {
            WindowProc_WM_DPICHANGED(hWnd,     // _In_ const HWND   hWnd
                                     wParam,   // _In_ const WPARAM wParam
                                     lParam);  // _In_ const LPARAM lParam
            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-measureitem
        case WM_MEASUREITEM:
        {
            if (WindowProc_WM_MEASUREITEM_Try(hWnd,     // _In_ const HWND   hWnd
                                              wParam,   // _In_ const WPARAM wParam
                                              lParam))  // _In_ const LPARAM lParam
            {
                // "If an application processes this message, it should return TRUE."
                return TRUE;
            }
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-drawitem
        case WM_DRAWITEM:
        {
            if (WindowProc_WM_DRAWITEM_Try(hWnd,     // _In_ const HWND   hWnd
                                           wParam,   // _In_ const WPARAM wParam
                                           lParam))  // _In_ const LPARAM lParam
            {
                // "If an application processes this message, it should return TRUE."
                return TRUE;
            }
            break;
        }
        case CUSTOM_WM_OPEN_JSON_CONFIG_DONE:
        {
            WindowProc_CUSTOM_WM_OPEN_JSON_CONFIG_DONE(hWnd,     // _In_ const HWND   hWnd
                                                       wParam,   // _In_ const WPARAM wParam
                                                       lParam);  // _In_ const LPARAM lParam
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-syscommand
        case WM_SYSCOMMAND:
        {
            LRESULT lResult = LLONG_MIN;
            if (true == WindowProc_WM_SYSCOMMAND(hWnd,       // _In_  const HWND    hWnd
                                                 wParam,     // _In_  const WPARAM  wParam
                                                 lParam,     // _In_  const LPARAM  lParam
                                                 &lResult))  // _Out_ LRESULT      *lpResult
            {
                return lResult;
            }
            // Else: Return result from: DefWindowProcW(...)
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close
        // "By default, the DefWindowProcW function calls the DestroyWindow function to destroy the window."
        case WM_CLOSE:
        {
            WindowProc_WM_CLOSE(hWnd,     // _In_ const HWND   hWnd
                                wParam,   // _In_ const WPARAM wParam
                                lParam);  // _In_ const LPARAM lParam
            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-destroy
        case WM_DESTROY:
        {
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postquitmessage
            PostQuitMessage(0);  // [in] int nExitCode
            // "If an application processes this message, it should return zero."
            return 0;
        }
    }
//    DEBUG_LOGW(stdout, L"DefWindowProcW(...)\n");
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-defwindowprocw
    const LRESULT x = DefWindowProcW(hWnd,     // [in] HWND   hWnd
                                     uMsg,     // [in] UINT   Msg
                                     wParam,   // [in] WPARAM wParam
                                     lParam);  // [in] LPARAM lParam
    return x;
}

void
ShowHelpThenExit(// @Nullable
                 _In_opt_ const wchar_t *nullableErrorMsgFmt,
                 _In_     ...)
{
    if (NULL != nullableErrorMsgFmt)
    {
        puts("\nError: ");

        // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/va-arg-va-copy-va-end-va-start?view=msvc-170
        va_list ap;
        va_start(ap, nullableErrorMsgFmt);
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/vprintf-vprintf-l-vwprintf-vwprintf-l?view=msvc-170
        vwprintf(nullableErrorMsgFmt, ap);
        va_end(ap);

        puts("\n");
    }

    printf("\n");
    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/argc-argv-wargv?view=msvc-180
    printf("Usage: %ls CONFIG_FILE_PATH [/?] [-h] [-help] [--help]\n", __wargv[0]);
    wprintf(L"%ls\n", APP_CAPTION_WSTR.arr);
    printf("\n");
    printf("Required Arguments:\n");
    printf("    CONFIG_FILE_PATH: path to config file\n");
    printf("        Example: \"C:\\src\\path-to-my-config-file.txt\"\n");
    printf("\n");
    printf("        Example config file:\n");
    printf("            # This is a comment.  Whitespace and empty lines are ignored.\n");
    printf("            // This is also a comment.\n");
    printf("            {\n");
    printf("                # One or more shortcut keys\n");
    printf("                \"shortcut_keys\": [ \"Ctrl+Shift+Alt+P\", \"Ctrl+Shift+Alt+Q\", ... ],\n");
    printf("\n");
    printf("                \"entries\": [\n");
    printf("                    {\n");
    printf("                        \"username\": \"username\",\n");
    printf("                        \"password\": \"password\",\n");
    printf("                        \"comment\":  \"comment\"\n");
    printf("                    },\n");
    printf("                    {\n");
    printf("                        \"username\": \"username2\",\n");
    printf("                        \"password\": \"password2\",\n");
    printf("                        \"comment\":  \"comment2\"\n");
    printf("                    },\n");
    printf("                    ...\n");
    printf("                ]\n");
    printf("            }\n");
    printf("\n");
    printf("        Config file format:\n");
    printf("\n");
    printf("            <shortcut-key> format: {L/RCtrl+}{L/RShift+}{L/RAlt+}<virtual-key-code>\n");
    printf("\n");
    printf("            ... where {LCtrl+} and {RCtrl+} are optional left/right Control key indicators,\n");
    printf("                e.g., LCtrl+0x70 for LCtrl+F1 or RCtrl+0x71 for RCtrl+F2\n");
    printf("\n");
    printf("            ... where {LShift+} and {RShift+} are optional left/right Shift key indicators,\n");
    printf("                e.g., LShift+0x70 for LShift+F1 or RShift+0x71 for RShift+F2\n");
    printf("\n");
    printf("            ... where {LAlt+} and {RAlt+} are optional left/right Alt key indicators,\n");
    printf("                e.g., LAlt+0x70 for LAlt+F1 or RAlt+0x71 for RAlt+F2\n");
    printf("\n");
    printf("            ... where L/RCtrl, L/RShift, L/RAlt modifiers may be combined,\n");
    printf("                e.g., LCtrl+LShift+LAlt+0x70 for LCtrl+LShift+LAlt+F1\n");
    printf("\n");
    printf("            ... where <virtual-key-code> is hexidecimal code (with 0x prefix) for Win32 virtual-key code,\n");
    printf("                e.g., 0x70 for F1\n");
    printf("                Read more here: https://docs.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes\n");
    printf("\n");
    printf("Optional Arguments:\n");
    printf("    /? or -h or -help or --help\n");
    printf("        Show this help page\n");
    printf("\n");

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-exitprocess
    ExitProcess(1);
}

void
ParseCommandLineArgsOrAbort(_Out_ struct Win32WStr *configFilePathWStr)
{
    Win32WStrAssertValid(configFilePathWStr);  // const struct Win32WStr *wstr

    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/argc-argv-wargv?view=msvc-170
    if (1 == __argc)
    {
        ShowHelpThenExit(L"Missing argument: CONFIG_FILE_PATH");  // _In_opt_ const wchar_t *nullableErrorMsgFmt
    }

    // Intentional: Skip 0 == i which is path to executable.
    for (int i = 1; i < __argc; ++i)
    {
        if (0 == wcscmp(L"/?", __wargv[i]) || 0 == wcscmp(L"-h", __wargv[i]) || 0 == wcscmp(L"-help", __wargv[i]) || 0 == wcscmp(L"--help", __wargv[i]))
        {
            ShowHelpThenExit(NULL);  // _In_opt_ const wchar_t *nullableErrorMsgFmt
        }
    }

    if (__argc > 2)
    {
        ShowHelpThenExit(L"Too many arguments: Expected exactly one (CONFIG_FILE_PATH), but found %d",
                               (__argc - 1));
    }

    const DWORD dwAttr = GetFileAttributes(__wargv[1]);  // [in] LPCWSTR lpFileName
    if (INVALID_FILE_ATTRIBUTES == dwAttr)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                     // _In_ FILE          *stream
            L"GetFileAttributes(%ls)",  // _In_ const wchar_t *format
            __wargv[1]);                // ...
    }

    if (FILE_ATTRIBUTE_DIRECTORY & dwAttr)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                     // _In_ FILE          *stream
            L"CONFIG_FILE_PATH is a directory: [%ls]",  // _In_ const wchar_t *format
            __wargv[1]);                                // ...
    }

    Win32WStrSprintf(configFilePathWStr,  // _Inout_ struct Win32WStr *destWStr
                     L"%ls",              // _In_    const wchar_t    *format
                     __wargv[1]);         // _In_    ...
}

struct MenuBar
CreateMainMenu()
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createmenu
    HMENU hMenuBar = CreateMenu();

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createpopupmenu
    HMENU hFileMenu   = CreatePopupMenu();
    HMENU hEditMenu   = CreatePopupMenu();
    HMENU hWindowMenu = CreatePopupMenu();
    HMENU hHelpMenu   = CreatePopupMenu();

    WIN32_API_MACRO_APPEND_MENUW(hMenuBar,                              // [in]           HMENU    hMenu
                                 MF_POPUP | MF_OWNERDRAW,               // [in]           UINT     uFlags
                                 (UINT_PTR) hFileMenu,                  // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_TOP_LEVEL_FILE);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hMenuBar,                              // [in]           HMENU    hMenu
                                 MF_POPUP | MF_OWNERDRAW,               // [in]           UINT     uFlags
                                 (UINT_PTR) hEditMenu,                  // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_TOP_LEVEL_EDIT);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hMenuBar,                                // [in]           HMENU    hMenu
                                 MF_POPUP | MF_OWNERDRAW,                 // [in]           UINT     uFlags
                                 (UINT_PTR) hWindowMenu,                  // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_TOP_LEVEL_WINDOW);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hMenuBar,                              // [in]           HMENU    hMenu
                                 MF_POPUP | MF_OWNERDRAW,               // [in]           UINT     uFlags
                                 (UINT_PTR) hHelpMenu,                  // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_TOP_LEVEL_HELP);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hFileMenu,                                    // [in]           HMENU    hMenu
                                 MF_OWNERDRAW,                                 // [in]           UINT     uFlags
                                 (UINT_PTR) IDM_MENU_FILE_OPEN_JSON_CONFIG,    // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_FILE_OPEN_JSON_CONFIG);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hFileMenu,     // [in]           HMENU    hMenu
                                 MF_SEPARATOR,  // [in]           UINT     uFlags
                                 (UINT_PTR) 0,  // [in]           UINT_PTR uIDNewItem
                                 NULL);         // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hFileMenu,                        // [in]           HMENU    hMenu
                                 MF_OWNERDRAW,                     // [in]           UINT     uFlags
                                 (UINT_PTR) IDM_MENU_FILE_EXIT,    // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_FILE_EXIT);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hEditMenu,                               // [in]           HMENU    hMenu
                                 MF_OWNERDRAW,                            // [in]           UINT     uFlags
                                 (UINT_PTR) IDM_MENU_EDIT_COPY_USERNAME,  // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_COPY_USERNAME);     // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hEditMenu,                               // [in]           HMENU    hMenu
                                 MF_OWNERDRAW,                            // [in]           UINT     uFlags
                                 (UINT_PTR) IDM_MENU_EDIT_COPY_PASSWORD,  // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_COPY_PASSWORD);     // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hWindowMenu,                        // [in]           HMENU    hMenu
                                 MF_OWNERDRAW,                       // [in]           UINT     uFlags
                                 (UINT_PTR) IDM_MENU_WINDOW_HIDE,    // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_WINDOW_HIDE);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hHelpMenu,                                      // [in]           HMENU    hMenu
                                 MF_OWNERDRAW,                                   // [in]           UINT     uFlags
                                 (UINT_PTR) IDM_MENU_HELP_KEYBOARD_SHORTCUTS,    // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_HELP_KEYBOARD_SHORTCUTS);  // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hHelpMenu,     // [in]           HMENU    hMenu
                                 MF_SEPARATOR,  // [in]           UINT     uFlags
                                 (UINT_PTR) 0,  // [in]           UINT_PTR uIDNewItem
                                 NULL);         // [in, optional] LPCWSTR  lpNewItem

    WIN32_API_MACRO_APPEND_MENUW(hHelpMenu,                         // [in]           HMENU    hMenu
                                 MF_OWNERDRAW,                      // [in]           UINT     uFlags
                                 (UINT_PTR) IDM_MENU_HELP_ABOUT,    // [in]           UINT_PTR uIDNewItem
                                 (LPCWSTR) &MENU_ITEM_HELP_ABOUT);  // [in, optional] LPCWSTR  lpNewItem
    struct MenuBar menuBar = {
        .hMenuBar    = hMenuBar,
        .hFileMenu   = hFileMenu,
        .hEditMenu   = hEditMenu,
        .hWindowMenu = hWindowMenu,
        .hHelpMenu   = hHelpMenu,
    };
    return menuBar;
}

// Ref: https://stackoverflow.com/a/13872211/257299
// Ref: https://docs.microsoft.com/en-us/windows/win32/learnwin32/winmain--the-application-entry-point
int WINAPI
wWinMain(HINSTANCE hInstance,      // The operating system uses this value to identify the executable (EXE) when it is loaded in memory.
         __attribute__((unused))
         HINSTANCE hPrevInstance,  // ... has no meaning. It was used in 16-bit Windows, but is now always zero.
         __attribute__((unused))
         PWSTR     lpCmdLine,      // ... contains the command-line arguments as a Unicode string.
         __attribute__((unused))
         int       nCmdShow)       // ... is a flag that says whether the main application window will be minimized, maximized, or shown normally.
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setprocessdpiawarenesscontext
    // Return value: "This function returns TRUE if the operation was successful, and FALSE otherwise."
    // Ref: https://learn.microsoft.com/en-us/windows/win32/hidpi/dpi-awareness-context
    // Param DPI_AWARE...: "Also known as Per Monitor v2. An advancement over the original per-monitor DPI awareness mode,
    //                      which enables applications to access new DPI-related scaling behaviors on a per top-level window basis."
    if (FALSE == SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2))  // [in] DPI_AWARENESS_CONTEXT value
    {
        // Intentional: Do not call abort().  This is best effort.  From Linux/WINE, Win32 Last Error will be: 5: Access denied
        Win32LastErrorTryFPutWS(stderr,   // _In_    FILE          *stream
                                          // _In_    const wchar_t *msg
                                L"FALSE == SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)",
                                stderr);  // _Inout_ FILE          *errorStream
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/ns-commctrl-initcommoncontrolsex
    const INITCOMMONCONTROLSEX initCommonControlsEx = {
        .dwSize = (DWORD) sizeof(INITCOMMONCONTROLSEX),
        // "The set of bit flags that indicate which common control classes will be loaded from the DLL."
        // "Load tab and tooltip control classes."
        .dwICC  = (
            ICC_LISTVIEW_CLASSES  // "Load list-view and header control classes."
            | ICC_TAB_CLASSES)    // "Load tab and tooltip control classes."
    };

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-initcommoncontrolsex
    if (FALSE == InitCommonControlsEx(&initCommonControlsEx))  // [in] const INITCOMMONCONTROLSEX *picce
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                    // _In_ FILE          *stream
                                      L"FALSE == InitCommonControlsEx(&initCommonControlsEx)");  // _In_ const wchar_t *msg
    }

    Win32MessageBoxInit(hInstance);  // _In_ const HINSTANCE hInstance

    global.win.configFilePathWStr = WIN32_WSTR_EMPTY;

    ParseCommandLineArgsOrAbort(&global.win.configFilePathWStr);  // _Out_ struct Win32WStr *configFilePathWStr

    ConfigParseFileOrAbort(&global.win.configFilePathWStr,  // _In_  const struct Win32WStr *filePathWStr
                           &global.win.config);             // _Out_ struct Config          *config

    global.win.isInitDone = false;
    global.win.layout     = (struct Layout) {
        .config = {
            .fontPointSize    = 12,
            .fontFaceNameWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"Consolas"),
            .spacing          = 5,
            .listViewMinSize  = { .cx = 256, .cy = 256 },
            .labelDescWStr    = WIN32_WSTR_FROM_CONST_LITERAL(L"Select password to copy to clipboard:"),
            .labelTipWStr     = WIN32_WSTR_FROM_CONST_LITERAL(L"Ctrl+C to copy username to clipboard"),
        },
        .dpi    = WIN32_DPI_INIT,
    };

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createacceleratortablew
    global.win.hAccel =
        CreateAcceleratorTableW(
            (ACCEL *) ACCEL_ARR,           // [in] LPACCEL paccel
            WIN32_ARRAY_SIZE(ACCEL_ARR));  // [in] int     cAccel

    if (NULL == global.win.hAccel)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                       // _In_ FILE          *stream
                                      L"CreateAcceleratorTableW");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-loadcursorw
    // @Nullable
    const HCURSOR hNullableCursor =
        LoadCursorW(
            // "To use one of the predefined cursors, the application must set the hInstance parameter to NULL
            //  and the lpCursorName parameter to one the following values."
            NULL,        // [in, optional] HINSTANCE hInstance
            IDC_ARROW);  // [in]           LPCWSTR   lpCursorName

    if (NULL == hNullableCursor)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                 // _In_ FILE          *stream
                                      L"LoadCursorW(hInstance, IDC_ARROW)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-wndclassexw
    global.wndClassExW = (WNDCLASSEXW) {
        // "The size, in bytes, of this structure. Set this member to sizeof(WNDCLASSEX). Be sure to set this member before calling the GetClassInfoEx function."
        .cbSize = (UINT) sizeof(WNDCLASSEXW),
        // "The class style(s). This member can be any combination of the Class Styles."
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-class-styles
        .style = (UINT) CS_DROPSHADOW,
        // "A pointer to the window procedure. You must use the CallWindowProc function to call the window procedure."
        .lpfnWndProc = (WNDPROC) WindowProc,
        // "The number of extra bytes to allocate following the window-class structure. The system initializes the bytes to zero."
        .cbClsExtra = (int) 0,
        // "The number of extra bytes to allocate following the window instance. The system initializes the bytes to zero."
        // Ref: https://stackoverflow.com/a/65876605/257299
        .cbWndExtra = (int) 1 * sizeof(void *),
        // "A handle to the instance that contains the window procedure for the class."
        // Ref: https://stackoverflow.com/questions/20140117/why-does-createwindow-take-a-hinstance-as-an-argument-if-was-already-provided
        // Ref: https://devblogs.microsoft.com/oldnewthing/20050418-59/?p=35873
        .hInstance = hInstance,
        // "A handle to the class icon. This member must be a handle to an icon resource. If this member is NULL, the system provides a default icon."
        .hIcon = (HICON) 0,
        // "A handle to the class cursor. This member must be a handle to a cursor resource.
        //  If this member is NULL, an application must explicitly set the cursor shape whenever the mouse moves into the application's window.
        .hCursor = hNullableCursor,
        // "A handle to the class background brush. This member can be a handle to the physical brush to be used for painting the background, or it can be a color value.
        //  A color value must be one of the following standard system colors (the value 1 must be added to the chosen color)."
        .hbrBackground = (HBRUSH) (1 + COLOR_BTNFACE),
        // "Pointer to a null-terminated character string that specifies the resource name of the class menu, as the name appears in the resource file.
        //  If you use an integer to identify the menu, use the MAKEINTRESOURCE macro. If this member is NULL, windows belonging to this class have no default menu."
        .lpszMenuName = (LPCWSTR) 0,
        // "A pointer to a null-terminated string or is an atom. If this parameter is an atom,
        //  it must be a class atom created by a previous call to the RegisterClass or RegisterClassEx function.
        //  The atom must be in the low-order word of lpszClassName; the high-order word must be zero.
        //  If lpszClassName is a string, it specifies the window class name. The class name can be any name registered with RegisterClass or RegisterClassEx,
        //  or any of the predefined control-class names.
        //  The maximum length for lpszClassName is 256. If lpszClassName is greater than the maximum length, the RegisterClassEx function will fail."
        .lpszClassName = (LPCWSTR) APP_CAPTION_WSTR.arr,
        // "A handle to a small icon that is associated with the window class.
        //  If this member is NULL, the system searches the icon resource specified by the hIcon member for an icon of the appropriate size to use as the small icon."
        .hIconSm = (HICON) NULL,
    };

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-registerclassexw
    global.registerClassExAtom = RegisterClassExW(&global.wndClassExW);
    if (0 == global.registerClassExAtom)
    {
        Win32LastErrorFPutWSThenAbort(stderr,              // _In_ FILE          *stream
                                      L"RegisterClassW");  // _In_ const wchar_t *msg
    }

    global.win.menuBar = CreateMainMenu();

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createwindowexw
    // Before this function returns, the following window messages are received by wndproc: WM_GETMINMAXINFO, WM_NCCREATE, WM_NCCALCSIZE, WM_CREATE
    // @Nullable
    const HWND hNullableWnd =
        CreateWindowExW(
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles
            (DWORD) (                          // [in]           DWORD     dwExStyle
                WS_EX_APPWINDOW                // "Forces a top-level window onto the taskbar when the window is visible."
                | WS_EX_WINDOWEDGE             // "The window has a border with a raised edge."
                | WS_EX_CLIENTEDGE             // "The window has a border with a sunken edge."
                | WS_EX_TOPMOST),              // "The window should be placed above all non-topmost windows and should stay above them, even when the window is deactivated."
            global.wndClassExW.lpszClassName,  // [in, optional] LPCWSTR   lpClassName
            // caption / title bar text
            global.wndClassExW.lpszClassName,  // [in, optional] LPCWSTR   lpWindowName
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                          // [in]           DWORD     dwStyle
                WS_OVERLAPPED                  // "The window is an overlapped window. An overlapped window has a title bar and a border. Same as the WS_TILED style."
                | WS_CAPTION                   // "The window has a title bar (includes the WS_BORDER style)."
                | WS_SYSMENU                   // "The window has a window menu on its title bar. The WS_CAPTION style must also be specified."
                | WS_THICKFRAME                // "The window has a sizing border. Same as the WS_SIZEBOX style."
                | WS_MINIMIZEBOX               // "The window has a minimize button. Cannot be combined with the WS_EX_CONTEXTHELP style.
                                               //  The WS_SYSMENU style must also be specified."
                | WS_MAXIMIZEBOX               // "The window has a maximize button. Cannot be combined with the WS_EX_CONTEXTHELP style.
                                               //  The WS_SYSMENU style must also be specified."
                | WS_VISIBLE                   // "The window is initially visible."
                ),
            // "If x is set to CW_USEDEFAULT, the system selects the default position for the window's upper-left corner and ignores the y parameter."
            CW_USEDEFAULT,                     // [in]           int       X
            // "If the y parameter is CW_USEDEFAULT, then the window manager calls ShowWindow with the SW_SHOW flag after the window has been created.
            //  If the y parameter is some other value, then the window manager calls ShowWindow with that value as the nCmdShow parameter."
            CW_USEDEFAULT,                     // [in]           int       Y
            // "If nWidth is CW_USEDEFAULT, the system selects a default width and height for the window"
            CW_USEDEFAULT,                     // [in]           int       nWidth
            // "If the nWidth parameter is set to CW_USEDEFAULT, the system ignores nHeight."
            0,                                 // [in]           int       nHeight
            NULL,                              // [in, optional] HWND      hWndParent
            global.win.menuBar.hMenuBar,       // [in, optional] HMENU     hMenu
            hInstance,                         // [in, optional] HINSTANCE hInstance
            &global.win);                      // [in, optional] LPVOID    lpParam

    if (NULL == hNullableWnd)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,                                      // _In_ FILE          *stream
                                        L"hWnd: CreateWindowExW(lpClassName[%ls])",  // _In_ const wchar_t *format
                                        global.wndClassExW.lpszClassName);           // ...
    }

    global.win.isInitDone = true;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-msg
    MSG msg = {0};
    while (TRUE)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getmessagew
        const BOOL bRet = GetMessageW(&msg,  // [out]          LPMSG lpMsg
                                      NULL,  // [in, optional] HWND  hWnd
                                      0,     // [in]           UINT  wMsgFilterMin
                                      0);    // [in]           UINT  wMsgFilterMax
        if (-1 == bRet)
        {
            Win32LastErrorFPutWSThenAbort(stderr,           // _In_ FILE          *stream
                                          L"GetMessageW");  // _In_ const wchar_t *msg
        }

        WIN32_DEBUG_LOGWF(stdout, L"INFO: GetMessageW(msg{HWND hwnd[%p], UINT message[%u/0x%04X/%ls], WPARAM wParam[%llu/0x%X], LPARAM lParam[%lld], DWORD time[%u], POINT pt{LONG x[%d], LONG y[%d]}, ...)\n",
                    msg.hwnd, msg.message, msg.message, Win32MsgToTextW(msg.message), msg.wParam, msg.wParam, msg.lParam, msg.time, msg.pt.x, msg.pt.y);

        if (FALSE == bRet)
        {
            break;  // WM_QUIT received
        }

        // Ref: https://stackoverflow.com/questions/29276275/should-i-call-isdialogmessage-before-translateaccelerator
        // TL;DR: Must call TranslateAcceleratorW() before IsDialogMessageW()
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-translateacceleratorw
        // "If the function fails, the return value is zero."
        // Ignore this part(!): "To get extended error information, call GetLastError."
        if (0 == TranslateAcceleratorW(hNullableWnd,       // [in] HWND   hWnd
                                       global.win.hAccel,  // [in] HACCEL hAccTable
                                       &msg))              // [in] LPMSG  lpMsg
        {
            // Ref: https://stackoverflow.com/a/3299290/257299
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-isdialogmessagew
            // "If the message has not been processed, the return value is zero."
            if (0 == IsDialogMessageW(hNullableWnd,  // [in] HWND  hDlg
                                      &msg))         // [in] LPMSG lpMsg
            {
                // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-translatemessage
                // "If the message is translated (that is, a character message is posted to the thread's message queue),
                //  the return value is nonzero.
                //  If the message is not translated (that is, a character message is not posted to the thread's message queue),
                //  the return value is zero."
                __attribute__((unused))
                const BOOL bRet2 = TranslateMessage(&msg);  // [in] const MSG *lpMsg
                if (FALSE == bRet2)
                {
                    WIN32_DEBUG_BREAKPOINT;
                }

                // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-dispatchmessagew
                // "The return value specifies the value returned by the window procedure.
                //  Although its meaning depends on the message being dispatched, the return value generally is ignored."
                __attribute__((unused))
                const LRESULT lResult = DispatchMessageW(&msg);  // [in] const MSG *lpMsg

                WIN32_DEBUG_BREAKPOINT;
            }
            WIN32_DEBUG_BREAKPOINT;
        }
        WIN32_DEBUG_BREAKPOINT;
    }

    // Return the exit code to the system from PostQuitMessage()
    return msg.wParam;
}

