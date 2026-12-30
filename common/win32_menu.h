#ifndef H_WIN32_COMMON_MENU
#define H_WIN32_COMMON_MENU

#include "win32_dpi.h"
#include "win32_wstr.h"

struct Win32MenuItemData
{
    const struct Win32WStr wstr;
    const bool             isTopLevel;
};

struct Win32MenuOwnerDraw
{
    HWND  hWnd;
    HFONT hFont;
    int   menuCheckmarkScaledWidth;
    int   menuItemScaledVerticalTotalMargin;
};

void
Win32MenuOwnerDrawInit(_In_  const HWND                 hWnd,
                       _In_  const struct Win32DPI     *dpi,
                       _In_  HFONT                      hFont,
                       _Out_ struct Win32MenuOwnerDraw *ownerDraw);

bool
Win32MenuOwnerDrawTryMeasureItem(_In_    const struct Win32MenuOwnerDraw *ownerDraw,
                                 _In_    const struct Win32WStr          *menuItemTextWStr,
                                 _In_    const bool                       isTopLevelMenuItem,
                                 _Inout_ MEASUREITEMSTRUCT               *measureItem);

bool
Win32MenuOwnerDrawTryDrawItem(_In_ const struct Win32MenuOwnerDraw *ownerDraw,
                              _In_ const struct Win32WStr          *menuItemTextWStr,
                              _In_ const bool                       isTopLevelMenuItem,
                              _In_ const DRAWITEMSTRUCT            *drawItem);

#endif  // H_WIN32_COMMON_MENU

