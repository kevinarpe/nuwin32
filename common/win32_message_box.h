/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_MESSAGE_BOX
#define H_WIN32_COMMON_MESSAGE_BOX

#include "win32_wstr.h"

/**
 * {@link Win32MessageBoxInit()} must be called once before this class name can be used.
 */
extern const struct Win32WStr WIN32_MESSAGE_BOX_CLASS_NAME_WSTR;  // = WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_MESSAGE_BOX");

extern const UINT WIN32_MESSAGE_BOX_MESSAGE_HAS_SUNKEN_BORDER;  // = 0x00400000L;

void
Win32MessageBoxInit(// @Nullable
                    _In_ const HINSTANCE nullableHInstance);

// Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/ns-commctrl-taskdialog_button
struct Win32MessageBoxButton
{
    /** Must be positive */
    LONG             id;
    /** Must not be empty */
    struct Win32WStr labelWStr;
};

void
Win32MessageBoxButtonFreeDataOrAbort(_Inout_ struct Win32MessageBoxButton *b);

// Opaque struct
struct Win32MessageBoxRichEditAction;

void
Win32MessageBoxRichEditActionPtrFreeOrAbort(_Inout_ struct Win32MessageBoxRichEditAction **p);

typedef void (*Win32MessageBoxRichEditActionCustom)(HWND hRichEdit);

struct Win32MessageBoxRichEditAction *
Win32MessageBoxRichEditActionCreateAppend(
    _In_ const struct Win32WStr *textWStr,
    _In_ const DWORD             textEffects);

struct Win32MessageBoxRichEditAction *
Win32MessageBoxRichEditActionCreateAppendUrl(
    _In_ const struct Win32WStr *textWStr,
    _In_ const DWORD             textEffects,
    _In_ const struct Win32WStr *urlWStr);

struct Win32MessageBoxRichEditAction *
Win32MessageBoxRichEditActionCreateCustom(
    _In_ const Win32MessageBoxRichEditActionCustom custom);

// Opaque struct
struct Win32MessageBoxBuilder;

struct Win32MessageBoxBuilder *
Win32MessageBoxBuilderCreate();

void
Win32MessageBoxBuilderAssertValid(_In_ const struct Win32MessageBoxBuilder *b);

void
Win32MessageBoxBuilderSetCaption(_Inout_ struct Win32MessageBoxBuilder *b,
                                 _In_    const struct Win32WStr        *captionWStr);

void
Win32MessageBoxBuilderSetIcon(_Inout_  struct Win32MessageBoxBuilder *b,
                              // @Nullable
                              _In_opt_ const HICON                    hNullableIcon);

/**
 * @param idiValue
 *        Ex: {@code IDI_INFORMATION}
 *        Find values here: https://learn.microsoft.com/en-us/windows/win32/menurc/about-icons
 */
void
Win32MessageBoxBuilderSetSystemIcon(_Inout_ struct Win32MessageBoxBuilder *b,
                                    _In_    const wchar_t                 *idiValue);

// Ref: https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shgetstockiconinfo
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/shellapi/ne-shellapi-shstockiconid
void
Win32MessageBoxBuilderSetShellStockIcon(_Inout_ struct Win32MessageBoxBuilder *b,
                                        _In_    const WORD                     shellStockIconId);

void
Win32MessageBoxBuilderSetFont(_Inout_  struct Win32MessageBoxBuilder *b,
                              // @Nullable
                              _In_opt_ const LOGFONT                 *nullableLogicalFont);

void
Win32MessageBoxBuilderSetMessage(_Inout_ struct Win32MessageBoxBuilder        *b,
                                 _In_    const size_t                          count,
                                 _In_    struct Win32MessageBoxRichEditAction *action,
                                 _In_    ...);

void
Win32MessageBoxBuilderSetMessageHasSunkenBorder(_Inout_ struct Win32MessageBoxBuilder *b,
                                                _In_    const bool                     hasSunkenBorder);

void
Win32MessageBoxBuilderSetButtons(_Inout_ struct Win32MessageBoxBuilder *b,
                                 _In_    const size_t                   count,
                                 _In_    struct Win32MessageBoxButton   button,
                                 _In_    ...);

extern const LONG WIN32_MESSAGE_BOX_INVALID_BUTTON_ID;  // = -1;

void
Win32MessageBoxBuilderSetDefaultButtonId(_Inout_ struct Win32MessageBoxBuilder *b,
                                         _In_    const LONG                     defaultButtonId);

void
Win32MessageBoxBuilderSetEscapeButtonId(_Inout_ struct Win32MessageBoxBuilder *b,
                                        _In_    const LONG                     escapeButtonId);

void
Win32MessageBoxBuilderSetHelpButtonId(_Inout_ struct Win32MessageBoxBuilder *b,
                                      _In_    const LONG                     helpButtonId);

size_t
Win32MessageBoxBuilderGetClickedButtonId(_In_ const struct Win32MessageBoxBuilder *b);

HWND
Win32MessageBoxCreateWindow(// @Nullable
                            _In_opt_ const HWND                           nullableParentHWnd,
                            _In_     const struct Win32MessageBoxBuilder *b);

enum EWin32MessageBoxDestroyAfterClose
{
    WIN32_MESSAGE_BOX_DESTORY_AFTER_CLOSE_YES = 1,
    WIN32_MESSAGE_BOX_DESTORY_AFTER_CLOSE_NO
};

LONG
Win32MessageBoxShow(_In_ const HWND                                    hWndMsgBox,
                    _In_ const enum EWin32MessageBoxDestroyAfterClose  destroyAfterClose);

LONG
Win32MessageBoxCreate(// @Nullable
                      _In_opt_ const HWND              nullableParentHWnd,
                      // @Nullable
                      _In_opt_ const LOGFONTW         *nullableLogicalFont,
                      _In_     const struct Win32WStr *textWStr,
                      _In_     const struct Win32WStr *captionWStr,
                      _In_     const UINT              type);

#endif  // H_WIN32_COMMON_MESSAGE_BOX

