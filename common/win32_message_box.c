/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_message_box.h"
#include "win32_assert.h"
#include "win32_last_error.h"
#include "win32_errno.h"
#include "win32_dpi.h"
#include "win32_malloc.h"
#include "win32_hash_map.h"
#include "win32_message_box_button_arr.h"
#include "win32_log.h"
#include "win32_window_handle.h"
#include "win32_monitor.h"
#include "win32_rect.h"
#include "win32_text.h"
#include "win32_icon.h"
#include "win32_impl.h"
#include "win32_layout.h"
#include "win32_rect_ex_arr.h"
#include "win32_hwnd_arr.h"
#include "win32_rich_text.h"
#include "win32_message_box_rich_edit_action_ptr_arr.h"
#include "win32_wstr_builder.h"
#include "win32_clipboard.h"
#include "win32_rect.h"
#include "win32_stack_trace.h"
#include "win32_menu.h"
#include "win32_api_macro.h"
#include "win32_flag.h"
#include <commctrl.h>
#include <shellapi.h>
#include <richedit.h>
#include <windowsx.h>  // required for GET_X/Y_LPARAM()
#include <stdint.h>

// extern
const struct Win32WStr WIN32_MESSAGE_BOX_CLASS_NAME_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_MESSAGE_BOX");

// extern
const UINT WIN32_MESSAGE_BOX_MESSAGE_HAS_SUNKEN_BORDER = 0x00400000L;

// Ref: https://stackoverflow.com/a/37272350/257299
// Ref: https://devblogs.microsoft.com/oldnewthing/20041214-00/?p=37013
// Ref: https://learn.microsoft.com/en-us/cpp/mfc/tn020-id-naming-and-numbering-conventions?view=msvc-170
enum {
    MB_IDC_ICON     = 10000,
    MB_IDC_RICHEDIT = 10001,

    MB_IDM_ACCEL_RETURN = 10002,
    MB_IDM_ACCEL_ESCAPE = 10003,

    MB_RICHTEXT_IDM_UNDO      = 10004,
    MB_RICHTEXT_IDM_CUT       = 10005,
    MB_RICHTEXT_IDM_COPY      = 10006,
    MB_RICHTEXT_IDM_PASTE     = 10007,
    MB_RICHTEXT_IDM_DELETE    = 10008,
    MB_RICHTEXT_IDM_SELECTALL = 10009,

    MB_RICHTEXT_URL_IDM_OPEN_LINK         = 10010,
    MB_RICHTEXT_URL_IDM_COPY_LINK_ADDRESS = 10011,
    MB_RICHTEXT_URL_IDM_COPY_LINK_TEXT    = 10012,
};

// Ref(ACCEL): https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-accel
// "cmd: WORD: The accelerator identifier. This value is placed in the low-order word of the wParam parameter
//             of the WM_COMMAND or WM_SYSCOMMAND message when the accelerator is pressed."
// Ref(VK_*): https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
const ACCEL RETURN_ACCEL_ARR[] = {
    { .fVirt = (BYTE) FVIRTKEY, .key = (WORD) VK_RETURN, .cmd = (WORD) MB_IDM_ACCEL_RETURN },
};

const ACCEL ESCAPE_ACCEL_ARR[] = {
    { .fVirt = (BYTE) FVIRTKEY, .key = (WORD) VK_ESCAPE, .cmd = (WORD) MB_IDM_ACCEL_ESCAPE },
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_IDM_UNDO = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Undo"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_IDM_CUT = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Cu&t"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_IDM_COPY = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Copy"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_IDM_PASTE = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Paste"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_IDM_DELETE = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Delete"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_IDM_SELECTALL = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Select &All"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_URL_IDM_OPEN_LINK = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"&Open link"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_URL_IDM_COPY_LINK_ADDRESS = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Copy link &address"),
    .isTopLevel = false,
};

const struct Win32MenuItemData POPUP_MENU_ITEM_RICHTEXT_URL_IDM_COPY_LINK_TEXT = {
    .wstr       = WIN32_WSTR_FROM_CONST_LITERAL(L"Copy link &text"),
    .isTopLevel = false,
};

// Used by Set/GetWindowLongPtrW(...)
static const int WINDOW_PTR_INDEX = 0;

struct Global
{
    WNDCLASSEXW wndClassExW;
    ATOM        registerClassExAtom;
    HMODULE     hModuleRichEdit;
};

static struct Global global = {0};

// extern
const LONG WIN32_MESSAGE_BOX_INVALID_BUTTON_ID = -1;

struct Buttons
{
    struct Win32MessageBoxButtonArr  arr;
    // Keys: int, Values: struct Win32WStr
    struct Win32HashMap             *buttonIdToTextWStrHashMap;
    // Keys: struct Win32WStr, Values: int
    struct Win32HashMap             *buttonTextWStrToIdHashMap;
    LONG                             defaultButtonId;
    LONG                             escapeButtonId;
    LONG                             helpButtonId;
};

void
Win32MessageBoxButtonFreeDataOrAbort(_Inout_ struct Win32MessageBoxButton *b)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    Win32WStrFreeDataOrAbort(&b->labelWStr);  // _Inout_ struct Win32WStr *wstr
}

enum ERichTextActionType
{
    ACTION_APPEND = 1,
    ACTION_CUSTOM,
};

struct RichEditActionAppend
{
    /* Visible text */
    struct Win32WStr textWStr;
    /**
     * If zero, plain text.  Else, one or more bitwise values from here:
     * https://learn.microsoft.com/en-us/windows/win32/api/richedit/ns-richedit-charformat2w_1
     */
    DWORD            textEffects;
    /** If {@code textEffects} contains {@code CFE_LINK}, this is the underlying URL. */
    // @EmptyStringAllowed
    struct Win32WStr urlWStr;
};

struct Win32MessageBoxRichEditAction
{
    enum ERichTextActionType type;
    union {
        struct RichEditActionAppend         append;
        Win32MessageBoxRichEditActionCustom custom;
    };
};

void
Win32MessageBoxRichEditActionPtrFreeOrAbort(_Inout_ struct Win32MessageBoxRichEditAction **p)
{
    WIN32_ASSERT(NULL != p);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != *p);  // _In_ const bool assertResult

    if (ACTION_APPEND == (*p)->type)
    {
        struct RichEditActionAppend *s = (struct RichEditActionAppend *) *p;
        {
            struct Win32WStr *wstr = &s->textWStr;
            Win32WStrFreeOrAbort(&wstr);  // _Inout_ struct Win32WStr **wstr
        }
    }
    Win32FreeOrAbort((void **) p);  // _Inout_ void **p
}

struct Win32MessageBoxRichEditAction *
Win32MessageBoxRichEditActionCreateAppend(
    _In_ const struct Win32WStr *textWStr,
    _In_ const DWORD             textEffects)
{
    Win32WStrAssertValid(textWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(0 != textWStr->len);
    WIN32_ASSERT(0 == (CFE_LINK & textEffects));  // _In_ const bool assertResult

    struct Win32MessageBoxRichEditAction *a =
        Win32CAllocOrAbort(1,                                              // _In_ const size_t numItem
                           sizeof(struct Win32MessageBoxRichEditAction));  // _In_ const size_t sizeOfEachItem
    a->type = ACTION_APPEND;
    a->append = (struct RichEditActionAppend) {
        .textWStr    = WIN32_WSTR_EMPTY,
        .textEffects = textEffects,
        .urlWStr     = WIN32_WSTR_EMPTY,
    };

    Win32WStrCopyWStrData(&a->append.textWStr,         // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          textWStr);                   // _In_    const struct Win32WStr    *srcWStr
    return a;
}

struct Win32MessageBoxRichEditAction *
Win32MessageBoxRichEditActionCreateAppendUrl(
    _In_ const struct Win32WStr *textWStr,
    _In_ const DWORD             textEffects,
    _In_ const struct Win32WStr *urlWStr)
{
    Win32WStrAssertValid(urlWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(0 != urlWStr->len);

    const DWORD textEffectsWithoutLink = ~CFE_LINK & textEffects;

    struct Win32MessageBoxRichEditAction *a =
        Win32MessageBoxRichEditActionCreateAppend(
            textWStr,                 // _In_ const struct Win32WStr *textWStr
            textEffectsWithoutLink);  // _In_ const DWORD             textEffects

    a->append.textEffects |= CFE_LINK;

    Win32WStrCopyWStrData(&a->append.urlWStr,          // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          urlWStr);                    // _In_    const struct Win32WStr    *srcWStr
    return a;
}

struct Win32MessageBoxRichEditAction *
Win32MessageBoxRichEditActionCreateCustom(
    _In_ const Win32MessageBoxRichEditActionCustom custom)
{
    WIN32_ASSERT(NULL != custom);  // _In_ const bool assertResult

    struct Win32MessageBoxRichEditAction *a =
        Win32CAllocOrAbort(1,                                              // _In_ const size_t numItem
                           sizeof(struct Win32MessageBoxRichEditAction));  // _In_ const size_t sizeOfEachItem
    a->type   = ACTION_CUSTOM;
    a->custom = custom;

    return a;
}

// Intentional: Forward declaration
struct Window;

struct Win32MessageBoxBuilder
{
    struct Win32WStr                            captionWStr;
    // @Nullable
    HICON                                       hNullableIcon;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-logfontw
    // Unset if L'\0' == lfFaceName[0]
    LOGFONTW                                    unscaledLogicalFont;
    struct Win32MessageBoxRichEditActionPtrArr  richEditActionPtrArr;
    bool                                        richEditHasSunkenBorder;
    struct Win32WStr                            messageWStr;
    // Keys: CHARRANGE, Values: struct Url
    struct Win32HashMap                        *richEditCharRangeToUrlHashMap;
    struct Buttons                              buttons;
    struct Window                              *win;
// TODO: Use me: When true == isShowing, do not allow updates.
    bool                                        isShowing;
};

struct Url
{
    struct Win32WStr textWStr;
    struct Win32WStr urlWStr;
};

static void
StaticBuilderFreeOrAbort(_Inout_ struct Win32MessageBoxBuilder **b)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != *b);  // _In_ const bool assertResult

    struct Win32MessageBoxBuilder *bb = *b;

    Win32WStrFreeDataOrAbort(&bb->captionWStr);  // _Inout_ struct Win32WStr *wstr

    Win32WStrFreeDataOrAbort(&bb->messageWStr);  // _Inout_ struct Win32WStr *wstr

    if (NULL != bb->richEditCharRangeToUrlHashMap)
    {
        Win32HashMapFreeOrAbort(&bb->richEditCharRangeToUrlHashMap);  // _Inout_ struct Win32HashMap **map
    }

    Win32MessageBoxButtonArrFreeDataOrAbort(&bb->buttons.arr);  // _Inout_ struct Win32MessageBoxButtonArr *arr

    Win32HashMapFreeOrAbort(&bb->buttons.buttonIdToTextWStrHashMap);  // _Inout_ struct Win32HashMap **map
    Win32HashMapFreeOrAbort(&bb->buttons.buttonTextWStrToIdHashMap);  // _Inout_ struct Win32HashMap **map

    // Intentional: Do not touch bb->win.  This will be handled from: StaticWindowFreeOrAbort().
    bb->win = NULL;  // explicit

    Win32FreeOrAbort((void **) b);  // _Inout_ void **p
};

// Space between child window and edge of dialog
static const LONG SPACING = 10;

struct Layout
{   
    struct Win32DPI  dpi;
    SIZE             iconSize;
    LONG             unscaledFontPointSize;
    LOGFONTW         scaledLogicalFont;
    struct Win32WStr fontFaceNameWStr;
    HFONT            hFont;
    // Coordinates are relative to 'primaryMonitorInfo'.  .left & .top are x & y coordinates.
    struct RECTEx    windowNonClientRectEx;
    SIZE             clientSize;
    struct RECTEx    iconRectEx;
    SIZE             richEditMinSize;
    struct RECTEx    messageRectEx;
    struct RECTExArr buttonRectExArr;
};

static void
StaticLayoutFreeDataOrAbort(_Inout_ struct Layout *layout)
{
    WIN32_ASSERT(NULL != layout);  // _In_ const bool assertResult

    // Below, the Win32 API DeleteObject() return value is ambiguous.
    // Zero can indicate (a) error, or (b) invalid handle/selected into a DC.
    // The trick: Clean the last error, send message, then check if last error is non-zero (error).

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
    SetLastError(0);  // [in] DWORD dwErrCode

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-deleteobject
    // "If the specified handle is not valid or is currently selected into a DC, the return value is zero."
    if (false == DeleteObject((HGDIOBJ) layout->hFont))  // [in] HGDIOBJ ho
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror
        const DWORD lastError = GetLastError();
        if (0 != lastError)
        {
            Win32LastErrorFPutWSThenAbort(stderr,                                   // _In_ FILE          *stream
                                          L"false == DeleteObject(layout->hFont)"); // _In_ const wchar_t *msg
        }
    }
}

struct Window
{
    HWND                           hWnd;
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-createstructw
    CREATESTRUCTW                  createStruct;
    struct Win32MessageBoxBuilder *b;
    HCURSOR                        hArrowCursor;
    struct Win32MenuOwnerDraw      menuOwnerDraw;
    struct Layout                  layout;
    // @Nullable
    HWND                           nullableHWndStaticIcon;
    HWND                           hWndRichEditMessage;
    struct HWNDArr                 hWndButtonArr;
    HACCEL                         nullableEscapeHAccel;
    HACCEL                         nullableEnterHAccel;
    HMENU                          hMenuRichEditPopupRegular;
    HMENU                          hMenuRichEditPopupUrl;
    // @Nullable
    HMENU                          nullableHMenuShowing;
    // @Nullable
    struct Url                    *nullableContextMenuUrl;
    LONG                           clickedButtonId;  // reset to WIN32_MESSAGE_BOX_INVALID_BUTTON_ID on show
};

static void
StaticDestroyAcceleratorTable(_Inout_ HACCEL                 *hAccel,
                              _In_    const struct Win32WStr *desc)
{
    WIN32_ASSERT(NULL != hAccel);  // _In_ const bool assertResult
    Win32WStrAssertValid(desc);  // _In_ const struct Win32WStr *wstr

    if (NULL != *hAccel)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-destroyacceleratortable
        if (0 == DestroyAcceleratorTable(*hAccel))  // [in] HACCEL hAccel
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,                                // _In_ FILE          *stream
                L"0 == DestroyAcceleratorTable(%ls)",  // _In_ const wchar_t *format
                desc->arr);                            // _In_ ...
        }

        *hAccel = NULL;
    }
}

static void
StaticDestroyPopupMenu(_Inout_ HMENU                  *hMenu,
                       _In_    const struct Win32WStr *desc)
{
    WIN32_ASSERT(NULL != hMenu);  // _In_ const bool assertResult
    Win32WStrAssertValid(desc);  // _In_ const struct Win32WStr *wstr

    if (NULL != *hMenu)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-destroymenu
        if (0 == DestroyMenu(*hMenu))  // [in] HMENU hMenu
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,                    // _In_ FILE          *stream
                L"0 == DestroyMenu(%ls)",  // _In_ const wchar_t *format
                desc->arr);                // _In_ ...
        }

        *hMenu = NULL;
    }
}

static void
StaticWindowFreeOrAbort(_Inout_ struct Window **win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != *win);  // _In_ const bool assertResult

    struct Window *wwin = *win;

    StaticBuilderFreeOrAbort(&wwin->b);  // _Inout_ struct Win32MessageBoxBuilder **b

    StaticLayoutFreeDataOrAbort(&wwin->layout);  // _Inout_ struct Layout *layout)

    HWNDArrFreeDataOrAbort(&wwin->hWndButtonArr);

    StaticDestroyAcceleratorTable(&wwin->nullableEscapeHAccel,                                     // _Inout_ HACCEL                 *hAccel
                                  &WIN32_WSTR_FROM_CONST_LITERAL(L"wwin->nullableEscapeHAccel"));  // _In_    const struct Win32WStr *desc

    StaticDestroyAcceleratorTable(&wwin->nullableEnterHAccel,                                     // _Inout_ HACCEL                 *hAccel
                                  &WIN32_WSTR_FROM_CONST_LITERAL(L"wwin->nullableEnterHAccel"));  // _In_    const struct Win32WStr *desc

    StaticDestroyPopupMenu(&wwin->hMenuRichEditPopupRegular,                                     // _Inout_ HMENU                  *hMenu
                           &WIN32_WSTR_FROM_CONST_LITERAL(L"wwin->hMenuRichEditPopupRegular"));  // _In_    const struct Win32WStr *desc

    StaticDestroyPopupMenu(&wwin->hMenuRichEditPopupUrl,                                     // _Inout_ HMENU                  *hMenu
                           &WIN32_WSTR_FROM_CONST_LITERAL(L"wwin->hMenuRichEditPopupUrl"));  // _In_    const struct Win32WStr *desc

    Win32FreeOrAbort((void **) win);  // _Inout_ void **p
}

/**
 * Function signature matches {@link Win32HashMapKeyHashFunc}.
 */ 
static size_t
StaticHashMapIntKeyHash(_In_ const void *key)
{
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult

    const int *i = key;
    return *i;
}

/**
 * Function signature matches {@link Win32HashMapKeyIsEqualFunc}.
 */
static bool
StaticHashMapIntKeyIsEqual(_In_ const void *key1,
                           _In_ const void *key2)
{   
    WIN32_ASSERT(NULL != key1);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != key2);  // _In_ const bool assertResult

    const int *i1 = key1;
    const int *i2 = key2;

    const bool b = (*i1 == *i2);
    return b;
}   

/**
 * Function signature matches {@link Win32HashMapKeyOrValueCopyFunc}.
 */
static void *
StaticHashMapSharedPtrKeyOrValueCopy(_In_ const void *keyOrValue)
{   
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    return (void *) keyOrValue;
}

/**
 * Function signature matches {@link Win32HashMapKeyOrValueFunc}.
 */
static void
StaticHashMapSharedPtrKeyOrValueFreeOrAbort(_In_ void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult
}

/**
 * Function signature matches {@link Win32HashMapKeyHashFunc}.
 */ 
static size_t
StaticHashMapRichEditCharRangeKeyHash(_In_ const void *key)
{
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult

    const CHARRANGE *cr = key;
    const DWORD cpMaxU = (DWORD) cr->cpMax;
    const DWORD cpMinU = (DWORD) cr->cpMin;
    const size_t x = ((size_t) (cpMaxU << sizeof(cpMaxU))) + ((size_t) cpMinU);
    return x;
}

/**
 * Function signature matches {@link Win32HashMapKeyIsEqualFunc}.
 */
static bool
StaticHashMapRichEditCharRangeKeyIsEqual(_In_ const void *key1,
                                         _In_ const void *key2)
{   
    WIN32_ASSERT(NULL != key1);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != key2);  // _In_ const bool assertResult

    const CHARRANGE *cr1 = key1;
    const CHARRANGE *cr2 = key2;

    const bool b = (cr1->cpMin == cr2->cpMin) && (cr1->cpMax == cr2->cpMax);
    return b;
}   

/**
 * Function signature matches {@link Win32HashMapKeyOrValueCopyFunc}.
 */
static void *
StaticHashMapRichEditCharRangeCopy(_In_ const void *keyOrValue)
{   
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    const CHARRANGE *cr = keyOrValue;

    CHARRANGE *cr2 = 
        Win32CAllocOrAbort(1,                   // _In_ const size_t numItem
                           sizeof(CHARRANGE));  // _In_ const size_t sizeOfEachItem

    *cr2 = *cr;
    return cr2;
}

/**
 * Function signature matches {@link Win32HashMapKeyOrValueFunc}.
 */
static void
StaticHashMapRichEditCharRangeFreeOrAbort(_In_ void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    CHARRANGE *cr = keyOrValue;

    Win32FreeOrAbort((void **) &cr);  // _Inout_ void **p
}

/**
 * Function signature matches {@link Win32HashMapKeyOrValueCopyFunc}.
 */
static void *
StaticHashMapUrlCopy(_In_ const void *keyOrValue)
{   
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    const struct Url *url = keyOrValue;

    struct Url *url2 = 
        Win32CAllocOrAbort(1,                    // _In_ const size_t numItem
                           sizeof(struct Url));  // _In_ const size_t sizeOfEachItem

    *url2 = *url;
    return url2;
}

/**
 * Function signature matches {@link Win32HashMapKeyOrValueFunc}.
 */
static void
StaticHashMapUrlFreeOrAbort(_In_ void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    struct Url *url = keyOrValue;

    Win32FreeOrAbort((void **) &url);  // _Inout_ void **p
}

static const struct Win32HashMapPutPolicyFunctor HASH_MAP_PUT_POLICY_FUNCTOR =
    {
        .policyFunc   = &Win32HashMapPutPolicyNewOnly,
        .nullableData = NULL,
    };

struct Win32MessageBoxBuilder *
Win32MessageBoxBuilderCreate()
{
    struct Win32MessageBoxBuilder *b =
        Win32CAllocOrAbort(1,                                       // _In_ const size_t numItem
                           sizeof(struct Win32MessageBoxBuilder));  // _In_ const size_t sizeOfEachItem

    b->captionWStr = WIN32_WSTR_EMPTY;

    b->richEditActionPtrArr = WIN32_MESSAGE_BOX_RICH_EDIT_ACTION_PTR_ARR_EMPTY;

    b->richEditHasSunkenBorder = false;

    b->messageWStr = WIN32_WSTR_EMPTY;

    b->richEditCharRangeToUrlHashMap =
        Win32HashMapCreate(WIN32_HASH_MAP_DEFAULT_CAPACITY,              // _In_ const size_t                            capacity
                           WIN32_HASH_MAP_UNLIMITED_CAPACITY,            // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,           // _In_ const double                            loadFactor
                           &StaticHashMapRichEditCharRangeKeyHash,       // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &StaticHashMapRichEditCharRangeKeyIsEqual,    // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &StaticHashMapRichEditCharRangeCopy,          // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &StaticHashMapRichEditCharRangeFreeOrAbort);  // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    b->buttons.arr = WIN32_MESSAGE_BOX_BUTTON_ARR_EMPTY;

    b->buttons.buttonIdToTextWStrHashMap =
        Win32HashMapCreate(WIN32_HASH_MAP_DEFAULT_CAPACITY,                // _In_ const size_t                            capacity
                           WIN32_HASH_MAP_UNLIMITED_CAPACITY,              // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,             // _In_ const double                            loadFactor
                           &StaticHashMapIntKeyHash,                       // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &StaticHashMapIntKeyIsEqual,                    // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &StaticHashMapSharedPtrKeyOrValueCopy,          // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &StaticHashMapSharedPtrKeyOrValueFreeOrAbort);  // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    b->buttons.buttonTextWStrToIdHashMap =
        Win32HashMapCreate(WIN32_HASH_MAP_DEFAULT_CAPACITY,                // _In_ const size_t                            capacity
                           WIN32_HASH_MAP_UNLIMITED_CAPACITY,              // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,             // _In_ const double                            loadFactor
                           &Win32WStrHashMapKeyHash,                       // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &Win32WStrHashMapKeyIsEqual,                    // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &StaticHashMapSharedPtrKeyOrValueCopy,          // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &StaticHashMapSharedPtrKeyOrValueFreeOrAbort);  // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    b->buttons.defaultButtonId = WIN32_MESSAGE_BOX_INVALID_BUTTON_ID;
    b->buttons.escapeButtonId  = WIN32_MESSAGE_BOX_INVALID_BUTTON_ID;
    b->buttons.helpButtonId    = WIN32_MESSAGE_BOX_INVALID_BUTTON_ID;

    return b;
}

void
Win32MessageBoxBuilderAssertValid(_In_ const struct Win32MessageBoxBuilder *b)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    Win32WStrAssertValid(&b->captionWStr);  // _In_ const struct Win32WStr *wstr

    WIN32_ASSERT(0 != b->captionWStr.len);  // _In_ const bool assertResult

    WIN32_ASSERT(0 != b->richEditActionPtrArr.len);  // _In_ const bool assertResult

    Win32WStrAssertValid(&b->messageWStr);  // _In_ const struct Win32WStr *wstr

    WIN32_ASSERT(0 != b->messageWStr.len);  // _In_ const bool assertResult

    WIN32_ASSERT(0 != b->buttons.arr.len);  // _In_ const bool assertResult

    if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID != b->buttons.helpButtonId)
    {
        WIN32_ASSERTF(b->buttons.helpButtonId != b->buttons.defaultButtonId,           // _In_ const bool     assertResult
                      L"b->buttons.helpButtonId:%d != b->buttons.defaultButtonId:%d",  // _In_ const wchar_t *format
                      b->buttons.helpButtonId, b->buttons.defaultButtonId);            // _In_ ...

        WIN32_ASSERTF(b->buttons.helpButtonId != b->buttons.escapeButtonId,           // _In_ const bool     assertResult
                      L"b->buttons.helpButtonId:%d != b->buttons.escapeButtonId:%d",  // _In_ const wchar_t *format
                      b->buttons.helpButtonId, b->buttons.escapeButtonId);            // _In_ ...
    }
}

void
Win32MessageBoxBuilderSetCaption(_Inout_ struct Win32MessageBoxBuilder *b,
                                 _In_    const struct Win32WStr        *captionWStr)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult
    Win32WStrAssertValid(captionWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(0 != captionWStr->len);  // _In_ const bool assertResult

    Win32WStrCopyWStrData(&b->captionWStr,             // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          captionWStr);                // _In_    const struct Win32WStr    *srcWStr
}

void
Win32MessageBoxBuilderSetIcon(_Inout_  struct Win32MessageBoxBuilder *b,
                              // @Nullable
                              _In_opt_ const HICON                    hNullableIcon)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    b->hNullableIcon = hNullableIcon;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/about-icons
void
Win32MessageBoxBuilderSetSystemIcon(_Inout_ struct Win32MessageBoxBuilder *b,
                                    _In_    const wchar_t                 *idiValue)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-makeintresourcew
    const HICON hIcon = Win32IconLoadOrAbort(NULL,       // _In_opt_ HINSTANCE      hNullableInstance
                                             idiValue);  // _In_     const wchar_t *iconName

    Win32MessageBoxBuilderSetIcon(b,       // _Inout_  struct Win32MessageBoxBuilder *b
                                  hIcon);  // _In_opt_ const HICON                    hNullableIcon
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shgetstockiconinfo
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/shellapi/ne-shellapi-shstockiconid
void
Win32MessageBoxBuilderSetShellStockIcon(_Inout_ struct Win32MessageBoxBuilder *b,
                                        _In_    const WORD                     shellStockIconId)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    SHSTOCKICONINFO info = {0};
    info.cbSize = sizeof(info);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/shellapi/nf-shellapi-shgetstockiconinfo
    const HRESULT hResult = SHGetStockIconInfo(shellStockIconId,  // SHSTOCKICONID   siid,
                                               SHGSI_ICON,        // UINT            uFlags,
                                               &info);            // [in, out] SHSTOCKICONINFO *psii
    if (S_OK != hResult)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,                        // _In_ FILE          *stream
                                        L"S_OK:%d != %d:SHGetStockIconInfo(shellStockIconId, SHGSI_ICON:%u, &info)",  // _In_ const wchar_t *format
                                        S_OK, hResult, SHGSI_ICON);    // ...
    }

    Win32MessageBoxBuilderSetIcon(b,            // _Inout_  struct Win32MessageBoxBuilder *b
                                  info.hIcon);  // _In_opt_ const HICON                    hNullableIcon
}

void
Win32MessageBoxBuilderSetFont(_Inout_  struct Win32MessageBoxBuilder *b,
                              // @Nullable
                              _In_opt_ const LOGFONT                 *nullableLogicalFont)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    if (NULL == nullableLogicalFont)
    {
        LOGFONT lf = {0};
        b->unscaledLogicalFont = lf;
    }
    else {
        b->unscaledLogicalFont = *nullableLogicalFont;
    }
}

void
Win32MessageBoxBuilderSetMessage(_Inout_ struct Win32MessageBoxBuilder        *b,
                                 _In_    const size_t                          count,
                                 _In_    struct Win32MessageBoxRichEditAction *action,
                                 _In_    ...)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult
    WIN32_ASSERT(count > 0);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != action);  // _In_ const bool assertResult

    Win32WStrFreeDataOrAbort(&b->messageWStr);  // _Inout_ struct Win32WStr *wstr

    Win32MessageBoxRichEditActionPtrArrFreeDataOrAbort(&b->richEditActionPtrArr);  // _In_ Win32MessageBoxRichEditActionPtrArr *arr

    Win32HashMapClear(b->richEditCharRangeToUrlHashMap);  // _Inout_ struct Win32HashMap *map

    struct Win32WStrBuilder messageWStrB = WIN32_WSTR_BUILDER_EMPTY;

    Win32MessageBoxRichEditActionPtrArrAppend(&b->richEditActionPtrArr,  // _In_ Win32MessageBoxRichEditActionPtrArr *arr
                                              &action);                  // _In_ Win32MessageBoxRichEditActionPtr    *item
    if (ACTION_APPEND == action->type)
    {
        Win32WStrBuilderAppendWStr(&messageWStrB,              // _Inout_ struct Win32WStrBuilder *b
                                   &action->append.textWStr);  // _In_    const struct Win32WStr  *wstr
    }
    va_list ap;
    va_start(ap, action);

    for (size_t i = 1; i < count; ++i)
    {
        struct Win32MessageBoxRichEditAction *action2 =
            va_arg(ap, struct Win32MessageBoxRichEditAction *);

        Win32MessageBoxRichEditActionPtrArrAppend(&b->richEditActionPtrArr,  // _In_ Win32MessageBoxRichEditActionPtrArr *arr
                                                  &action2);                 // _In_ Win32MessageBoxRichEditActionPtr    *item
        if (ACTION_APPEND == action2->type)
        {
            Win32WStrBuilderAppendWStr(&messageWStrB,               // _Inout_ struct Win32WStrBuilder *b
                                       &action2->append.textWStr);  // _In_    const struct Win32WStr  *wstr
        }
    }

    va_end(ap);

    Win32WStrBuilderCopyWStrData(&b->messageWStr,  // _Inout_ struct Win32WStr              *destWStr
                                 &messageWStrB);   // _In_    const struct Win32WStrBuilder *srcWStrBuilder

    Win32WStrBuilderFreeDataOrAbort(&messageWStrB);  // _Inout_ struct Win32WStrBuilder *b
}

void
Win32MessageBoxBuilderSetMessageHasSunkenBorder(_Inout_ struct Win32MessageBoxBuilder *b,
                                                _In_    const bool                     hasSunkenBorder)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    b->richEditHasSunkenBorder = hasSunkenBorder;
}

static void
StaticCopyButton(_Inout_ struct Win32MessageBoxBuilder *b,
                 _In_    const size_t                   buttonIndex,
                 _In_    struct Win32MessageBoxButton   button)
{
    WIN32_ASSERTF(button.id > 0,                    // _In_ const bool     assertResult
                  L"button#%uz: button.id:%d > 0",  // _In_ const wchar_t *format
                  1 + buttonIndex, button.id);      // _In_ ...

    Win32WStrAssertValid(&button.labelWStr);  // _In_ const struct Win32WStr *wstr

    WIN32_ASSERTF(0 != button.labelWStr.len,                     // _In_ const bool     assertResult
                  L"button#%uz: 0 != button.labelWStr.len:%zu",  // _In_ const wchar_t *format
                  1 + buttonIndex, button.labelWStr.len);        // _In_ ...

    struct Win32MessageBoxButton buttonCopy = { .id = button.id, .labelWStr = WIN32_WSTR_EMPTY };

    Win32WStrCopyWStrData(&buttonCopy.labelWStr,       // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          &button.labelWStr);          // _In_    const struct Win32WStr    *srcWStr

    Win32MessageBoxButtonArrAppend(&b->buttons.arr,  // _Inout_ struct Win32MessageBoxButtonArr *arr
                                   &buttonCopy);     // _In_    struct Win32MessageBoxButton    *item
}

void
Win32MessageBoxBuilderSetButtons(_Inout_ struct Win32MessageBoxBuilder *b,
                                 _In_    const size_t                   count,
                                 _In_    struct Win32MessageBoxButton   button,
                                 _In_    ...)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    Win32MessageBoxButtonArrFreeDataOrAbort(&b->buttons.arr);  // _Inout_ struct Win32MessageBoxButtonArr *arr

    Win32HashMapClear(b->buttons.buttonIdToTextWStrHashMap);  // _Inout_ struct Win32HashMap *map
    Win32HashMapClear(b->buttons.buttonTextWStrToIdHashMap);  // _Inout_ struct Win32HashMap *map

    StaticCopyButton(b,        // _Inout_ struct Win32MessageBoxBuilder *b
                     0,        // _In_    const size_t                   buttonIndex
                     button);  // _In_    struct Win32MessageBoxButton   button
    va_list ap;
    va_start(ap, button);

    for (size_t i = 1; i < count; ++i)
    {
        struct Win32MessageBoxButton button2 = va_arg(ap, struct Win32MessageBoxButton);

        StaticCopyButton(b,         // _Inout_ struct Win32MessageBoxBuilder *b
                         i,         // _In_    const size_t                   buttonIndex
                         button2);  // _In_    struct Win32MessageBoxButton   button
    }

    va_end(ap);

    // Intentional: (1) Populate the dynamic array b->buttons.arr.  (2) Iterate that dynamic array
    // to populate the hash maps.  These tasks *must* be separate, not interleaved, else the
    // dynamic array can be resized and break existing hash map entries.  This was a tough bug to fix!
    for (size_t i = 0; i < b->buttons.arr.len; ++i)
    {
        struct Win32MessageBoxButton *buttonRef = b->buttons.arr.arr + i;

        struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

        if (false == Win32HashMapTryPut(b->buttons.buttonIdToTextWStrHashMap,          // _Inout_ struct Win32HashMap                       *map
                                        &buttonRef->id,                                // _In_    const void                                *key
                                        &buttonRef->labelWStr,                         // _In_    const void                                *nullableValue
                                        &StaticHashMapSharedPtrKeyOrValueCopy,         // _In_    const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                        &StaticHashMapSharedPtrKeyOrValueFreeOrAbort,  // _In_    const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                        &HASH_MAP_PUT_POLICY_FUNCTOR,                  // _In_    const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                        &errorWStr))                                   // _Out_   struct Win32WStr                          *errorWStr
        {
            WIN32_LOGWF(stderr,                               // _In_ FILE          *fp
                        L"ERROR: Duplicate button id: %d\n",  // _In_ const wchar_t *format
                        buttonRef->id);                       // _In_ ...
            abort();
        }

        if (false == Win32HashMapTryPut(b->buttons.buttonTextWStrToIdHashMap,          // _Inout_ struct Win32HashMap                       *map
                                        &buttonRef->labelWStr,                         // _In_    const void                                *key
                                        &buttonRef->id,                                // _In_    const void                                *nullableValue
                                        &StaticHashMapSharedPtrKeyOrValueCopy,         // _In_    const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                        &StaticHashMapSharedPtrKeyOrValueFreeOrAbort,  // _In_    const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                        &HASH_MAP_PUT_POLICY_FUNCTOR,                  // _In_    const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                        &errorWStr))                                   // _Out_   struct Win32WStr                          *errorWStr
        {
            WIN32_LOGWF(stderr,                                     // _In_ FILE          *fp
                        L"ERROR: Duplicate button label: [%ls]\n",  // _In_ const wchar_t *format
                        buttonRef->labelWStr.arr);                  // _In_ ...
            abort();
        }
    }
}

void
Win32MessageBoxBuilderSetDefaultButtonId(_Inout_ struct Win32MessageBoxBuilder *b,
                                         _In_    const LONG                     defaultButtonId)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID != defaultButtonId)
    {
        if (false == Win32HashMapContainsKey(b->buttons.buttonIdToTextWStrHashMap,  // _In_ const struct Win32HashMap *map
                                             &defaultButtonId))                     // _In_ const void                *key
        {
            WIN32_LOGWF(stderr,                                                                     // _In_ FILE          *fp
                        L"ERROR: Unable to set default button id: Button id does not exist: %d\n",  // _In_ const wchar_t *format
                        defaultButtonId);                                                           // _In_ ...
            abort();
        }
    }

    b->buttons.defaultButtonId = defaultButtonId;
}

void
Win32MessageBoxBuilderSetEscapeButtonId(_Inout_ struct Win32MessageBoxBuilder *b,
                                        _In_    const LONG                     escapeButtonId)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID != escapeButtonId)
    {
        if (false == Win32HashMapContainsKey(b->buttons.buttonIdToTextWStrHashMap,  // _In_ const struct Win32HashMap *map
                                             &escapeButtonId))                      // _In_ const void                *key
        {
            WIN32_LOGWF(stderr,                                                                    // _In_ FILE          *fp
                        L"ERROR: Unable to set escape button id: Button id does not exist: %d\n",  // _In_ const wchar_t *format
                        escapeButtonId);                                                           // _In_ ...
            abort();
        }
    }

    b->buttons.escapeButtonId = escapeButtonId;
}

void
Win32MessageBoxBuilderSetHelpButtonId(_Inout_ struct Win32MessageBoxBuilder *b,
                                      _In_    const LONG                     helpButtonId)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID != helpButtonId)
    {
        if (false == Win32HashMapContainsKey(b->buttons.buttonIdToTextWStrHashMap,  // _In_ const struct Win32HashMap *map
                                             &helpButtonId))                        // _In_ const void                *key
        {
            WIN32_LOGWF(stderr,                                                                  // _In_ FILE          *fp
                        L"ERROR: Unable to set help button id: Button id does not exist: %d\n",  // _In_ const wchar_t *format
                        helpButtonId);                                                           // _In_ ...
            abort();
        }
    }

    b->buttons.helpButtonId = helpButtonId;
}

size_t
Win32MessageBoxBuilderGetClickedButtonId(_In_ const struct Win32MessageBoxBuilder *b)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult

    if (NULL == b->win)
    {
        return WIN32_MESSAGE_BOX_INVALID_BUTTON_ID;
    }
    else {
        return b->win->clickedButtonId;
    }
}

HWND
Win32MessageBoxCreateWindow(// @Nullable
                            _In_opt_ const HWND                           nullableParentHWnd,
                            _In_     const struct Win32MessageBoxBuilder *b)
{
    Win32MessageBoxBuilderAssertValid(b);  // _Inout_ struct Win32MessageBoxBuilder *b

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createwindowexw
    const HWND hWndMsgBox =
        CreateWindowExW(
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles
            // "The window has a double border"
            WS_EX_DLGMODALFRAME,                    // [in]           DWORD     dwExStyle
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/static-controls
            WIN32_MESSAGE_BOX_CLASS_NAME_WSTR.arr,  // [in, optional] LPCWSTR   lpClassName
            b->captionWStr.arr,                     // [in, optional] LPCWSTR   lpWindowName,
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                               // [in]           DWORD     dwStyle
                WS_POPUP        // "The window is a pop-up window."
                | WS_BORDER     // "The window has a thin-line border"
                | WS_SYSMENU    // "The window has a window menu on its title bar."
                | WS_CAPTION    // "The window has a title bar (includes the WS_BORDER style)."
                | WS_VISIBLE),  // "The window is initially visible."
            // "If x is set to CW_USEDEFAULT, the system selects the default position for the window's upper-left corner and ignores the y parameter."
            CW_USEDEFAULT,                          // [in]           int       X
            // "If the y parameter is CW_USEDEFAULT, then the window manager calls ShowWindow with the SW_SHOW flag after the window has been created.
            //  If the y parameter is some other value, then the window manager calls ShowWindow with that value as the nCmdShow parameter."
            CW_USEDEFAULT,                          // [in]           int       Y
            // "If nWidth is CW_USEDEFAULT, the system selects a default width and height for the window"
            CW_USEDEFAULT,                          // [in]           int       nWidth
            // "If the nWidth parameter is set to CW_USEDEFAULT, the system ignores nHeight."
            0,                                      // [in]           int       nHeight
            nullableParentHWnd,                     // [in, optional] HWND      hWndParent
            NULL,                                   // [in, optional] HMENU     hMenu
            NULL,                                   // [in, optional] HINSTANCE hInstance
            (void *) b);                            // [in, optional] LPVOID    lpParam

    if (NULL == hWndMsgBox)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                             // _In_ FILE *stream
            L"hWndMsgBox: CreateWindowExW(lpClassName[%ls], ...)",  // _In_ const wchar_t *format
            WIN32_MESSAGE_BOX_CLASS_NAME_WSTR.arr);             // ...
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: hWndMsgBox: %p\n", hWndMsgBox);

    return hWndMsgBox;
}

LONG
Win32MessageBoxShow(_In_ const HWND                                    hWndMsgBox,
                    _In_ const enum EWin32MessageBoxDestroyAfterClose  destroyAfterClose)
{
    WIN32_ASSERT(NULL != hWndMsgBox);  // _In_ const bool assertResult

    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWndMsgBox,        // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,  // _In_ const int      index
                                             L"GetWindowLongPtrW(hWndMsgBox, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-msg
    MSG msg = {0};
    while (true)
    {
        const LONG clickedButtonId = Win32MessageBoxBuilderGetClickedButtonId(win->b);  // _In_ struct Win32MessageBoxBuilder *b
        if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID != clickedButtonId)
        {
            break;
        }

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

        WIN32_DEBUG_LOGWF(stdout, L"INFO: MsgBox.GetMessageW(msg{HWND hwnd[%p], UINT message[%u/0x%04X/%ls], WPARAM wParam[%llu/0x%X], LPARAM lParam[%lld], DWORD time[%u], POINT pt{LONG x[%d], LONG y[%d]}, ...)\n",
                    msg.hwnd, msg.message, msg.message, Win32MsgToTextW(msg.message), msg.wParam, msg.wParam, msg.lParam, msg.time, msg.pt.x, msg.pt.y);

        if (FALSE == bRet)
        {
            break;  // WM_QUIT received
        }

        // Ref: https://stackoverflow.com/a/3299290/257299
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-isdialogmessagew
        // "If the message has not been processed, the return value is zero."
        if (0 == IsDialogMessageW(hWndMsgBox,  // [in] HWND  hDlg
                                  &msg))       // [in] LPMSG lpMsg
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
    }

    const LONG clickedButtonId = Win32MessageBoxBuilderGetClickedButtonId(win->b);  // _In_ struct Win32MessageBoxBuilder *b

    if (WIN32_MESSAGE_BOX_DESTORY_AFTER_CLOSE_YES == destroyAfterClose)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-destroywindow
        if (0 == DestroyWindow(hWndMsgBox))  // [in] HWND hWnd
        {
            Win32LastErrorFPutWSThenAbort(stderr,                              // _In_ FILE *stream
                                          L"0 == DestroyWindow(hWndMsgBox)");  // _In_ const wchar_t *msg
        }
    }

    return clickedButtonId;
}

static void
StaticBuilderAssertValid(_In_ const struct Win32MessageBoxBuilder *b)
{
    WIN32_ASSERT(NULL != b);  // _In_ const bool assertResult
    WIN32_ASSERT(0 != b->messageWStr.len);  // _In_ const bool assertResult
    WIN32_ASSERT(0 != b->buttons.arr.len);  // _In_ const bool assertResult
}

/**
 * @return number of chars in rich edit control
 *         Minimum value: 0 (zero)
 */
static uint32_t
StaticRichEditGetTextLen(_In_ HWND hRichEdit)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/richedit/ns-richedit-gettextlengthex
    GETTEXTLENGTHEX gtl = {
        // "Returns the number of characters."
        .flags    = GTL_DEFAULT,
        // "... 1200 for Unicode."
        .codepage = 1200,
    };
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-gettextlengthex
    // "The message returns the number of TCHARs in the edit control.
    //  If incompatible flags were set in the flags member, the message returns E_INVALIDARG."
    const LRESULT textLen =
        SendMessage(
            hRichEdit,           // [in] HWND   hWnd
            EM_GETTEXTLENGTHEX,  // [in] UINT   Msg
            (WPARAM) &gtl,       // [in] WPARAM wParam
            // "This parameter is not used; it must be zero."
            0);                  // [in] LPARAM lParam

    if (E_INVALIDARG == textLen)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                             // _In_ FILE *stream
            L"E_INVALIDARG:%zd == SendMessage(hRichEdit, EM_GETTEXTLENGTHEX:%u, ...)",  // _In_ const wchar_t *format
            E_INVALIDARG, EM_GETTEXTLENGTHEX);  // ...
    }

    WIN32_ASSERTF(textLen >= 0 && textLen <= UINT32_MAX,            // _In_ const bool     assertResult
                  L"textLen:%zu >= 0 && textLen <= UINT32_MAX:%u",  // _In_ const wchar_t *format
                  textLen, UINT32_MAX);                             // _In_ ...

    const uint32_t x = textLen;
    return x;
}

// @Nullable
static const struct Url *
StaticTryGetUrlForRichTextCharIndex(_In_ struct Window  *win,
                                    _In_ const uint32_t  charIndex)
{
    struct Win32HashMapIter iter = Win32HashMapCreateIter(win->b->richEditCharRangeToUrlHashMap);  // _In_ const struct Win32HashMap *map
    CHARRANGE *cr = NULL;
    struct Url *url = NULL;

    while (true == Win32HashMapIterTryNext(&iter,                // _In_  struct Win32HashMapIterator *iter
                                           (const void **) &cr,  // _Out_ const void **key
                                           (void **) &url))      // _Out_ void **nullableValue
    {
        int64_t cpMax = cr->cpMax;
        if (-1 == cpMax)
        {
            cpMax = StaticRichEditGetTextLen(win->hWndRichEditMessage);  // _In_ HWND hRichEdit
        }

        if (charIndex >= ((uint32_t) cr->cpMin) && charIndex < cpMax)
        {
            return url;
        }
    }

    return NULL;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-contextmenu
static void
StaticRichEditSubclassProc_WM_CONTEXTMENU(_In_    const HWND     hWndRichEditMessage,
                                          __attribute__((unused))
                                          _In_    const WPARAM   wParam,
                                          _In_    const LPARAM   lParam,
                                          _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    // "lParam
    //  The low-order word specifies the horizontal position of the cursor, in screen coordinates, at the time of the mouse click.
    //  The high-order word specifies the vertical position of the cursor, in screen coordinates, at the time of the mouse click."
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windowsx/nf-windowsx-get_x_lparam
    const LONG xMouseScreenPos = GET_X_LPARAM(lParam);
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/windowsx/nf-windowsx-get_y_lparam
    const LONG yMouseScreenPos = GET_Y_LPARAM(lParam);

    POINT popupMenuScreenPoint = {0};

    // "If the context menu is generated from the keyboard for example, if the user types SHIFT+F10 then the x- and y-coordinates are -1
    //  and the application should display the context menu at the location of the current selection rather than at (xPos, yPos)."
    // TL;DR: Context menu key was pushed (instead of right mouse button)
    if (-1 == xMouseScreenPos && -1 == yMouseScreenPos)
    {
        RECT r = {0};
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getwindowrect
        if (0 == GetWindowRect(hWndRichEditMessage,  // [in]  HWND   hWnd
                               &r))               // [out] LPRECT lpRect
        {
            Win32LastErrorFPutWSThenAbort(stderr,                                                // _In_ FILE          *stream
                                          L"NULL == GetWindowRect(hWndRichEditMessage, &r)");  // _In_ const wchar_t *msg
        }
        // This offset is arbitrary, but "looks good".
        popupMenuScreenPoint.x = r.left + 20;
        popupMenuScreenPoint.y = r.top  + 20;
    }
    else {
        popupMenuScreenPoint.x = xMouseScreenPos;
        popupMenuScreenPoint.y = yMouseScreenPos;
    }

    CHARRANGE cr = {0};

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-exgetsel
    // "This message does not return a value."
    SendMessage(
        hWndRichEditMessage,  // [in] HWND   hWnd
        EM_EXGETSEL,       // [in] UINT   Msg
        // "This parameter is not used; it must be zero."
        0,                 // [in] WPARAM wParam
        // "A ure that receives the selection range."
        (LPARAM) &cr);     // [in] LPARAM lParam

    const bool hasSelection = (cr.cpMin != cr.cpMax);
    bool isUrl = false;
    win->nullableContextMenuUrl = NULL;
    const size_t urlCount = Win32HashMapGetSize(win->b->richEditCharRangeToUrlHashMap);  // _In_ const struct Win32HashMap *map

    if (false == hasSelection && urlCount > 0)
    {
        POINT mouseRichEditPoint = { .x = xMouseScreenPos, .y = yMouseScreenPos };

        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-screentoclient
        if (0 == ScreenToClient(hWndRichEditMessage,      // [in] HWND    hWnd
                                &mouseRichEditPoint))  //      LPPOINT lpPoint
        {
            Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                                   // _In_ const wchar_t *format
                                          L"0 == ScreenToClient(hWndRichEditMessage, ...)");
        }

        const POINTL mouseRichEditPointL = { .x = mouseRichEditPoint.x, .y = mouseRichEditPoint.y };

        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-charfrompos
        const LRESULT charIndex =
            SendMessage(
                hWndRichEditMessage,                // [in] HWND   hWnd
                EM_CHARFROMPOS,                  // [in] UINT   Msg
                // "This parameter is not used."
                0,                               // [in] WPARAM wParam
                // "The coordinates of a point in the control's client area.
                //  The coordinates are in screen units and are relative to the upper-left corner of the control's client area.
                //  A pointer to a POINTL structure that contains the horizontal and vertical coordinates."
                (LPARAM) &mouseRichEditPointL);  // [in] LPARAM lParam

        const uint32_t textLen = StaticRichEditGetTextLen(hWndRichEditMessage);  // _In_ HWND hRichEdit
        if (charIndex < textLen - 1)
        {
            // @Nullable
            const struct Url *nullableUrl =
                StaticTryGetUrlForRichTextCharIndex(win,         // _In_ struct Window *win
                                                    charIndex);  // _In_ const size_t   charIndex
            isUrl = (NULL != nullableUrl);
            win->nullableContextMenuUrl = isUrl ? (struct Url *) nullableUrl : NULL;
        }
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enablemenuitem
    if (-1 == EnableMenuItem(win->hMenuRichEditPopupRegular,                           // [in] HMENU hMenu
                             MB_RICHTEXT_IDM_COPY,                                     // [in] UINT  uIDEnableItem
                             MF_BYCOMMAND | (hasSelection ? MF_ENABLED : MF_GRAYED)))  // [in] UINT  uEnable
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                               // _In_ const wchar_t *format
                                      L"-1 == EnableMenuItem(win->hMenuRichEditPopupRegular, MB_RICHTEXT_IDM_COPY, ...)");
    }

    win->nullableHMenuShowing = isUrl ? win->hMenuRichEditPopupUrl : win->hMenuRichEditPopupRegular;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-trackpopupmenuex
    if (0 == TrackPopupMenuEx(win->nullableHMenuShowing,     // [in]           HMENU       hMenu
                              (UINT) (                       // [in]           UINT        uFlags
                                  TPM_LEFTALIGN        // "Positions the shortcut menu so that its left side is aligned
                                                       //  with the coordinate specified by the x parameter."
                                  | TPM_TOPALIGN       // "Positions the shortcut menu so that its top side is aligned
                                                       //  with the coordinate specified by the y parameter."
                                  | TPM_RIGHTBUTTON    // "The user can select menu items with both the left and right mouse buttons."
                                  | TPM_NOANIMATION),  // "Displays menu without animation."
                              // "The horizontal location of the shortcut menu, in screen coordinates."
                              (int) popupMenuScreenPoint.x,  // [in]           int         x
                              // "The vertical location of the shortcut menu, in screen coordinates."
                              (int) popupMenuScreenPoint.y,  // [in]           int         y
                              // "A handle to the window that owns the shortcut menu.
                              //  This window receives all messages from the menu.
                              //  The window does not receive a WM_COMMAND message from the menu until the function returns."
                              hWndRichEditMessage,           // [in]           HWND        hwnd
                              NULL))                         // [in, optional] LPTPMPARAMS lptpm
    {
        const DWORD lastError = GetLastError();
        if (0 != lastError)
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,  // _In_ FILE          *stream
                         // _In_ const wchar_t *format
                L"0 == TrackPopupMenuEx(isUrl:%d ? win->hMenuRichEditPopupUrl:%p : win->hMenuRichEditPopupRegular:%p, ...)",
                isUrl, win->hMenuRichEditPopupUrl, win->hMenuRichEditPopupRegular);  // _In_ ...
        }
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-menuselect
static bool
StaticRichEditSubclassProc_WM_MENUSELECT_Try(__attribute__((unused))
                                             _In_    const HWND     hWndRichEditMessage,
                                             // "Specifies whether the menu is a shortcut menu.
                                             //  This parameter has a value of TRUE if it is a shortcut menu, FALSE if it is not."
                                             _In_    const WPARAM   wParam,
                                             _In_    const LPARAM   lParam,
                                             _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/hiword
    const UINT flags = HIWORD(wParam);
    // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/loword
    __attribute__((unused))
    const UINT menuItem = LOWORD(wParam);
    const HMENU hMenu = (HMENU) lParam;

    // "If the high-order word of wParam contains 0xFFFF and the lParam parameter contains NULL, the system has closed the menu."
    if (flags == 0xFFFF && hMenu == NULL)
    {
        return false;
    }

    if (0 == (flags & MF_POPUP) && (flags & MF_HILITE))
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
        SetLastError(0);  // [in] DWORD dwErrCode

        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setcursor
        __attribute__((unused))
        const HCURSOR prevHCursor =
            SetCursor(win->hArrowCursor);  // [in, optional] HCURSOR hCursor

        if (0 != GetLastError())
        {
            Win32LastErrorFPutWSThenAbort(stderr,                            // _In_ FILE          *stream
                                          L"SetCursor(win->hArrowCursor)");  // _In_ const wchar_t *msg
        }

        return true;
    }

    return false;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-exitmenuloop
static bool
StaticRichEditSubclassProc_WM_EXITMENULOOP_Try(__attribute__((unused))
                                               _In_    const HWND     hWndRichEditMessage,
                                               // "Specifies whether the menu is a shortcut menu.
                                               //  This parameter has a value of TRUE if it is a shortcut menu, FALSE if it is not."
                                               _In_    const WPARAM   wParam,
                                               __attribute__((unused))
                                               _In_    const LPARAM   lParam,
                                               _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    const bool isShortcutMenu = (bool) wParam;
    if (isShortcutMenu)
    {
        win->nullableHMenuShowing = NULL;
        return true;
    }
    return false;
}

static void
StaticOpenUrl(_In_ const HWND              hWnd,
              _In_ const struct Win32WStr *urlWStr)
{
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult

    const HINSTANCE result2 =
        ShellExecuteW(
            hWnd,            // [in, optional] HWND    hwnd
            L"open",         // [in, optional] LPCWSTR lpOperation
            urlWStr->arr,    // [in]           LPCWSTR lpFile
            NULL,            // [in, optional] LPCWSTR lpParameters
            NULL,            // [in, optional] LPCWSTR lpDirectory
            SW_SHOWNORMAL);  // [in]           INT     nShowCmd

    const INT_PTR result3 = (INT_PTR) result2;
    if (result3 <= 32)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                        // _In_ FILE          *stream
                                           // _In_ const wchar_t *format
            L"ShellExecuteW(hWnd, L\"open\", L\"%ls\", NULL, NULL, SW_SHOWNORMAL:%d)",
            urlWStr->arr, SW_SHOWNORMAL);  // ...
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-command
// "Use of the wParam and lParam parameters are summarized here.
//  Message Source | wParam (high word)                | wParam (low word)              | lParam
//  Menu           | 0                                 | Menu identifier (IDM_*)        | 0
//  Accelerator    | 1                                 | Accelerator identifier (IDM_*) | 0
//  Control        | Control-defined notification code | Control identifier             | Handle to the control window"
static void
StaticRichEditSubclassProc_WM_COMMAND(_In_    const HWND     hWndRichEditMessage,
                                      _In_    const WPARAM   wParam,
                                      _In_    const LPARAM   lParam,
                                      _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/hiword
    if (0 == HIWORD(wParam) || 0 == lParam)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/loword
        const LONG menuItemId = LOWORD(wParam);

        switch (menuItemId)
        {
            case MB_RICHTEXT_IDM_COPY:
            {
                // Ref: https://learn.microsoft.com/en-us/windows/win32/dataxchg/wm-copy
                // "Always returns zero."
                SendMessage(
                    hWndRichEditMessage,  // [in] HWND   hWnd
                    WM_COPY,              // [in] UINT   Msg
                    // "This parameter is not used and must be zero."
                    0,                    // [in] WPARAM wParam
                    // "This parameter is not used and must be zero."
                    0);                   // [in] LPARAM lParam

                break;
            }
            case MB_RICHTEXT_IDM_SELECTALL:
            {
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-setsel
                // "This message does not return a value."
                SendMessage(
                    hWndRichEditMessage,  // [in] HWND   hWnd
                    EM_SETSEL,            // [in] UINT   Msg
                    // "The starting character position of the selection."
                    0,                    // [in] WPARAM wParam
                    // "The ending character position of the selection."
                    -1);                  // [in] LPARAM lParam

                break;
            }
            case MB_RICHTEXT_URL_IDM_OPEN_LINK:
            {
                WIN32_ASSERT(NULL != win->nullableContextMenuUrl);  // _In_ const bool assertResult

                StaticOpenUrl(hWndRichEditMessage,                     // _In_ const HWND              hWnd
                              &win->nullableContextMenuUrl->urlWStr);  // _In_ const struct Win32WStr *urlWStr
                break;
            }
            case MB_RICHTEXT_URL_IDM_COPY_LINK_ADDRESS:
            {
                WIN32_ASSERT(NULL != win->nullableContextMenuUrl);  // _In_ const bool assertResult

                if (false == Win32ClipboardTryWriteWStr(hWndRichEditMessage,                       // _In_    HWND                    hNullableWnd
                                                        &win->nullableContextMenuUrl->urlWStr,  // _In_    const struct Win32WStr *wstr
                                                        stderr))                                // _Inout_ FILE                   *errorStream
                {
                    WIN32_DEBUG_BREAKPOINT;
                }

                break;
            }
            case MB_RICHTEXT_URL_IDM_COPY_LINK_TEXT:
            {
                WIN32_ASSERT(NULL != win->nullableContextMenuUrl);  // _In_ const bool assertResult

                if (false == Win32ClipboardTryWriteWStr(hWndRichEditMessage,                        // _In_    HWND                    hNullableWnd
                                                        &win->nullableContextMenuUrl->textWStr,  // _In_    const struct Win32WStr *wstr
                                                        stderr))                                 // _Inout_ FILE                   *errorStream
                {
                    WIN32_DEBUG_BREAKPOINT;
                }

                break;
            }
        }
    }
}

static bool
StaticRichEditSubclassProc_WM_MEASUREITEM_Try(__attribute__((unused))
                                              _In_    const HWND     hWndRichEditMessage,
                                              __attribute__((unused))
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

    const struct Win32MenuItemData *menuItemData = (const struct Win32MenuItemData *) measureItem->itemData;

    const bool b =
        Win32MenuOwnerDrawTryMeasureItem(&win->menuOwnerDraw,       // _In_    const struct Win32MenuOwnerDraw *ownerDraw
                                         &menuItemData->wstr,       // _In_    const struct Win32WStr          *menuItemTextWStr
                                         menuItemData->isTopLevel,  // _In_    const bool                       isTopLevelMenuItem
                                         measureItem);              // _Inout_ MEASUREITEMSTRUCT               *measureItem
    return b;
}

static bool
StaticRichEditSubclassProc_WM_DRAWITEM_Try(__attribute__((unused))
                                           _In_    const HWND     hWndRichEditMessage,
                                           __attribute__((unused))
                                           _In_    const WPARAM   wParam,
                                           _In_    const LPARAM   lParam,
                                           _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    const DRAWITEMSTRUCT *drawItem = (DRAWITEMSTRUCT *) lParam;
    if (ODT_MENU != drawItem->CtlType)
    {
        return false;
    }

    const struct Win32MenuItemData *menuItemData = (const struct Win32MenuItemData *) drawItem->itemData;

    const bool b =
        Win32MenuOwnerDrawTryDrawItem(&win->menuOwnerDraw,       // _In_ const struct Win32MenuOwnerDraw *ownerDraw
                                      &menuItemData->wstr,       // _In_ const struct Win32WStr          *menuItemTextWStr
                                      menuItemData->isTopLevel,  // _In_ const bool                       isTopLevelMenuItem
                                      drawItem);                 // _In_ const DRAWITEMSTRUCT            *drawItem
    return b;
}

__attribute__((unused))
static bool
StaticRichEditSubclassProc_WM_SETCURSOR_Try(__attribute__((unused))
                                            _In_    const HWND     hWndRichEditMessage,
                                            // "A handle to the window that contains the cursor."
                                            __attribute__((unused))
                                            _In_    const WPARAM   wParam,
                                            // "The low-order word of lParam specifies the hit-test result for the cursor position.
                                            //  See the return values for WM_NCHITTEST for possible values.
                                            //  The high-order word of lParam specifies the mouse window message which triggered this event,
                                            //  such as WM_MOUSEMOVE. When the window enters menu mode, this value is zero.
                                            __attribute__((unused))
                                            _In_    const LPARAM   lParam,
                                            _Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    if (NULL == win->nullableHMenuShowing)
    {
        return false;
    }

    POINT cursorScreenPoint = {0};

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getcursorpos
    if (0 == GetCursorPos(&cursorScreenPoint))  // [out] LPPOINT lpPoint
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                     // _In_ FILE          *stream
                                      L"0 == GetCursorPos(&cursorScreenPoint)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-menuitemfrompoint
    const int menuItemIndex =
        MenuItemFromPoint(
            hWndRichEditMessage,        // [in, optional] HWND  hWnd
            win->nullableHMenuShowing,  // [in]           HMENU hMenu
            cursorScreenPoint);         // [in]           POINT ptScreen

    if (-1 == menuItemIndex)
    {
        return false;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
    SetLastError(0);  // [in] DWORD dwErrCode

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setcursor
    __attribute__((unused))
    const HCURSOR prevHCursor =
        SetCursor(win->hArrowCursor);  // [in, optional] HCURSOR hCursor

    if (0 != GetLastError())
    {
        Win32LastErrorFPutWSThenAbort(stderr,                            // _In_ FILE          *stream
                                      L"SetCursor(win->hArrowCursor)");  // _In_ const wchar_t *msg
    }

    return true;
}

// Ref: https://stackoverflow.com/a/31659946/257299
// Ref: https://devblogs.microsoft.com/oldnewthing/?p=41883
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-setwindowsubclass
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-removewindowsubclass
// Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nc-commctrl-subclassproc
static LRESULT CALLBACK
StaticRichEditSubclassProc(_In_    HWND            hWnd,
                           _In_    UINT            uMsg,
                           _In_    const WPARAM    wParam,
                           _In_    const LPARAM    lParam,
                           _In_    const UINT_PTR  uIdSubclass,
                           _Inout_ const DWORD_PTR dwRefData)
{
    struct Window *win = (struct Window *) dwRefData;
    WIN32_DEBUG_LOGWF(stdout, L"INFO: StaticRichEditSubclassProc(HWND hWnd:%p, UINT uMsg:%u[%ls], WPARAM wParam:%llu, LPARAM lParam:%lld, UINT_PTR uIdSubclass:%llu, DWORD_PTR dwRefData:%llu)\n",
                      hWnd, uMsg, Win32MsgToTextW(uMsg), wParam, lParam, uIdSubclass, dwRefData);
    switch (uMsg)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-contextmenu
        case WM_CONTEXTMENU:
        {
            StaticRichEditSubclassProc_WM_CONTEXTMENU(hWnd,    // _In_    const HWND     hWndRichEditMessage
                                                      wParam,  // _In_    const WPARAM   wParam
                                                      lParam,  // _In_    const LPARAM   lParam
                                                      win);    // _Inout_ struct Window *win
            // "No return value."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-menuselect
        case WM_MENUSELECT:
        {
            if (true == StaticRichEditSubclassProc_WM_MENUSELECT_Try(hWnd,    // _In_    const HWND     hWndRichEditMessage
                                                                     wParam,  // _In_    const WPARAM   wParam
                                                                     lParam,  // _In_    const LPARAM   lParam
                                                                     win))    // _Inout_ struct Window *win
            {
                // "If an application processes this message, it should return zero."
                return 0; 
            }
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-exitmenuloop
        case WM_EXITMENULOOP:
        {
            if (true == StaticRichEditSubclassProc_WM_EXITMENULOOP_Try(hWnd,    // _In_    const HWND     hWndRichEditMessage
                                                                       wParam,  // _In_    const WPARAM   wParam
                                                                       lParam,  // _In_    const LPARAM   lParam
                                                                       win))    // _Inout_ struct Window *win
            {
                // "An application should return zero if it processes this message."
                return 0; 
            }
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-command
        case WM_COMMAND:
        {
            StaticRichEditSubclassProc_WM_COMMAND(hWnd,    // _In_    const HWND     hWndRichEditMessage
                                                  wParam,  // _In_    const WPARAM   wParam
                                                  lParam,  // _In_    const LPARAM   lParam
                                                  win);    // _Inout_ struct Window *win
            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-measureitem
        case WM_MEASUREITEM:
        {
            if (true == StaticRichEditSubclassProc_WM_MEASUREITEM_Try(hWnd,    // _In_    const HWND     hWndRichEditMessage
                                                                      wParam,  // _In_    const WPARAM   wParam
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
            if (true == StaticRichEditSubclassProc_WM_DRAWITEM_Try(hWnd,    // _In_    const HWND     hWndRichEditMessage
                                                                   wParam,  // _In_    const WPARAM   wParam
                                                                   lParam,  // _In_    const LPARAM   lParam
                                                                   win))    // _Inout_ struct Window *win
            {
                // "If an application processes this message, it should return TRUE."
                return TRUE; 
            }
            break;
        }
/*
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-setcursor
        case WM_SETCURSOR:
        {
            if (true == StaticRichEditSubclassProc_WM_SETCURSOR_Try(hWnd,    // _In_    const HWND     hWndRichEditMessage
                                                                    wParam,  // _In_    const WPARAM   wParam
                                                                    lParam,  // _In_    const LPARAM   lParam
                                                                    win))    // _Inout_ struct Window *win
            {
                // "If an application processes this message, it should return TRUE."
                return TRUE; 
            }
            break;
        }
*/
    }
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-defsubclassproc
    const LRESULT x = DefSubclassProc(hWnd,     // [in] HWND   hWnd
                                      uMsg,     // [in] UINT   uMsg
                                      wParam,   // [in] WPARAM wParam
                                      lParam);  // [in] LPARAM lParam
    return x;
}

static HMENU
StaticCreateRichEditRegularPopupMenu()
{
    HMENU hPopupMenu = CreatePopupMenu();
    if (NULL == hPopupMenu)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                        // _In_ FILE          *stream
                                      L"NULL == CreatePopupMenu()"); // _In_ const wchar_t *msg
    }

    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW | MF_GRAYED, MB_RICHTEXT_IDM_UNDO,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_IDM_UNDO);
    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_SEPARATOR, 0, NULL);
    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW | MF_GRAYED, MB_RICHTEXT_IDM_CUT,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_IDM_CUT);
    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW | MF_GRAYED, MB_RICHTEXT_IDM_COPY,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_IDM_COPY);
    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW | MF_GRAYED, MB_RICHTEXT_IDM_PASTE,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_IDM_PASTE);
    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW | MF_GRAYED, MB_RICHTEXT_IDM_DELETE,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_IDM_DELETE);
    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_SEPARATOR, 0, NULL);
    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW | MF_ENABLED, MB_RICHTEXT_IDM_SELECTALL,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_IDM_SELECTALL);
    return hPopupMenu;
}

static HMENU
StaticCreateRichEditUrlPopupMenu()
{
    HMENU hPopupMenu = CreatePopupMenu();
    if (NULL == hPopupMenu)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                        // _In_ FILE          *stream
                                      L"NULL == CreatePopupMenu()"); // _In_ const wchar_t *msg
    }

    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW, MB_RICHTEXT_URL_IDM_OPEN_LINK,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_URL_IDM_OPEN_LINK);

    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW, MB_RICHTEXT_URL_IDM_COPY_LINK_ADDRESS,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_URL_IDM_COPY_LINK_ADDRESS);

    WIN32_API_MACRO_APPEND_MENUW(hPopupMenu, MF_OWNERDRAW, MB_RICHTEXT_URL_IDM_COPY_LINK_TEXT,
                                 (LPCWSTR) &POPUP_MENU_ITEM_RICHTEXT_URL_IDM_COPY_LINK_TEXT);
    return hPopupMenu;
}

static HWND
StaticGetParent(_In_ const struct Window *win)
{
    const HWND parentHWnd = GetParent(win->hWnd);  // [in] HWND hWnd
    if (NULL == parentHWnd)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                    // _In_ FILE          *stream
                                      L"GetParent(win->hWnd)");  // _In_ const wchar_t *msg
    }
    return parentHWnd;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-nccreate
static void
StaticWindowProc_WM_NCCREATE(_In_ const HWND   hWnd,
                             __attribute__((unused))
                             _In_ const WPARAM wParam,
                             _In_ const LPARAM lParam)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-createstructw
    CREATESTRUCTW *createStruct = (CREATESTRUCTW *) lParam;
    if (NULL == createStruct->lpCreateParams)
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                               // _In_ const wchar_t *msg
                                      L"NULL == lParam->lpCreateParams: Expected struct Win32MessageBoxBuilder *");
    }

    struct Win32MessageBoxBuilder *b = (struct Win32MessageBoxBuilder *) createStruct->lpCreateParams;

    StaticBuilderAssertValid(b);  // _In_ struct Win32MessageBoxBuilder *b

    const HMENU hMenuRichEditPopupRegular = StaticCreateRichEditRegularPopupMenu();
    const HMENU hMenuRichEditPopupUrl     = StaticCreateRichEditUrlPopupMenu();

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-loadcursorw
    // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/about-cursors
    const HCURSOR hArrowCursor =
        LoadCursorW(
            NULL,        // [in, optional] HINSTANCE hInstance,
            IDC_ARROW);  // [in]           LPCWSTR   lpCursorName

    if (NULL == hArrowCursor)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                    // _In_ FILE          *stream
                                      L"NULL == LoadCursorW(NULL, IDC_ARROW)");  // _In_ const wchar_t *msg
    }

    struct Window *win = Win32CAllocOrAbort(1,                       // _In_ const size_t numItem
                                            sizeof(struct Window));  // _In_ const size_t sizeOfEachItem
    *win = (struct Window) {
        .hWnd                      = hWnd,
        // Intentional: Value copy.  Ownership of lpCreateStruct is not passed.
        .createStruct              = *createStruct,
        .b                         = b,
        .hArrowCursor              = hArrowCursor,
//        .bIsDpiChanging = FALSE,
        .hMenuRichEditPopupRegular = hMenuRichEditPopupRegular,
        .hMenuRichEditPopupUrl     = hMenuRichEditPopupUrl,
        .clickedButtonId           = WIN32_MESSAGE_BOX_INVALID_BUTTON_ID,
    };

    Win32WindowHandleSetWindowPtr(hWnd,              // _In_ const HWND     hWnd
                                  WINDOW_PTR_INDEX,  // _In_ const int      index
                                  win,               // _In_ const void    *nullablePtr
                                  L"SetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX, win)");  // _In_ const wchar_t *description
    win->b->win = win;

    const HWND parentHWnd = StaticGetParent(win);  // _In_ const struct Window *win

    // "If the window was previously disabled, the return value is nonzero.
    //  If the window was not previously disabled, the return value is zero."
    __attribute__((unused))
    const bool result = EnableWindow(parentHWnd,  // [in] HWND hWnd
                                     FALSE);      // [in] BOOL bEnable
}

static void
StaticResizeWindow(_In_ const HWND           hWnd,
                   _In_ const struct RECTEx *r)
{
    WIN32_ASSERT(NULL != hWnd);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != r);  // _In_ const bool assertResult

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos
    if (0 == SetWindowPos(hWnd,                            // [in]           HWND hWnd
                          NULL,                            // [in, optional] HWND hWndInsertAfter
                          // "The new position of the left side of the window, in client coordinates."
                          // Note: For top-level windows (NULL == hWndParent), "client coordinates" are actually "screen coordinates".
                          r->r.left,                       // [in]           int  X
                          r->r.top,                        // [in]           int  Y
                          // "The new width of the window, in pixels."
                          r->size.cx,                      // [in]           int  cx
                          // "The new height of the window, in pixels."
                          r->size.cy,                      // [in]           int  cy
                          SWP_NOACTIVATE | SWP_NOZORDER))  // [in]           UINT uFlags
    {
        Win32LastErrorFPutWSThenAbort(stderr,                            // _In_ FILE          *stream
                                      L"0 == SetWindowPos(hWnd, ...)");  // _In_ const wchar_t *msg
    }
}

static void
StaticCalcWindowLayout(_Inout_ struct Window *win)
{
    WIN32_ASSERT(NULL != win);  // _In_ const bool assertResult

    Win32DPIGet(&win->layout.dpi,  // _Inout_ struct Win32DPI *dpi
                win->hWnd);        // _In_    const HWND       hWnd

    // Ex: 5 * 144 / 96 = 7.5 -> 8
    const LONG scaledSpacing = MulDiv(SPACING,              // [in] int nNumber
                                      win->layout.dpi.dpi,  // [in] int nNumerator
                                      WIN32_DEFAULT_DPI);   // [in] int nDenominator

    if (NULL != win->b->hNullableIcon
        && 0 == win->layout.iconSize.cx)  // Intentional: Do not repeat measurement if we are redrawing.
    {
        win->layout.iconSize = Win32IconGetDimensionsOrAbort(win->b->hNullableIcon);  // _In_ HICON hIcon
    }

    const LONG lastScaledLogicalFontHeight = win->layout.scaledLogicalFont.lfHeight;

    win->layout.scaledLogicalFont = win->b->unscaledLogicalFont;
    if (L'\0' == win->layout.scaledLogicalFont.lfFaceName[0])
    {
        NONCLIENTMETRICSW ncm = {0};
        ncm.cbSize = sizeof(NONCLIENTMETRICSW);

        // Intentional: Do *not* call SystemParametersInfoForDpi().  We want to scale ourselves below.
        if (0 == SystemParametersInfoW(SPI_GETNONCLIENTMETRICS,    // [in]      UINT  uiAction
                                       sizeof(NONCLIENTMETRICSW),  // [in]      UINT  uiParam
                                       &ncm,                       // [in, out] PVOID pvParam
                                       0))                         // [in]      UINT  fWinIni
        {
            Win32LastErrorFPutWSThenAbort(stderr,                                                        // _In_ FILE          *stream
                                          L"SystemParametersInfoForDpi(SPI_GETNONCLIENTMETRICS, ...)");  // _In_ const wchar_t *msg
        }

        win->layout.scaledLogicalFont = ncm.lfMessageFont;
    }

    win->layout.fontFaceNameWStr = WIN32_WSTR_FROM_STACK_ALLOC(win->layout.scaledLogicalFont.lfFaceName);  // _In_ const struct Win32WStr *wstr

    win->layout.unscaledFontPointSize = win->layout.scaledLogicalFont.lfHeight;

    // This is an (in)famous font size formula from Microsoft.
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-muldiv
    // Ref: https://jeffpar.github.io/kbarchive/kb/074/Q74299/
    //      "When an application calls the CreateFont() or CreateFontIndirect() functions and
    //       specifies a negative value for the height parameter, the font mapper provides
    //       the closest match for the character height rather than the cell height."
    // Ref: https://learn.microsoft.com/en-us/windows/win32/learnwin32/dpi-and-device-independent-pixels
    // Ref: http://www.winprog.org/tutorial/fonts.html
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-logfontw
    //      "lfHeight: < 0  The font mapper transforms this value into device units
    //       and matches its absolute value against the character height of the available fonts."
    //      "For the MM_TEXT mapping mode, you can use the following formula to specify a height for a font with a specified point size:
    //       lfHeight = -MulDiv(PointSize, GetDeviceCaps(hDC, LOGPIXELSY), 72);"
    // Ex: -28
    win->layout.scaledLogicalFont.lfHeight =
        -1L * MulDiv(win->layout.scaledLogicalFont.lfHeight,  // [in] int nNumber
                     win->layout.dpi.dpi,                     // [in] int nNumerator
                     WIN32_POINTS_PER_INCH);                  // [in] int nDenominator

    const bool isNewFont = (lastScaledLogicalFontHeight != win->layout.scaledLogicalFont.lfHeight);

    if (NULL != win->layout.hFont && true == isNewFont)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-deleteobject
        // "If the specified handle is not valid or is currently selected into a DC, the return value is zero."
        if (false == DeleteObject((HGDIOBJ) win->layout.hFont))  // [in] HGDIOBJ ho
        {
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror
            const DWORD lastError = GetLastError();
            if (0 != lastError)
            {
                Win32LastErrorFPutWSThenAbort(stderr,                                        // _In_ FILE          *stream
                                              L"false == DeleteObject(win->layout.hFont)");  // _In_ const wchar_t *msg
            }
        }

        win->layout.hFont = 0;
    }

    if (isNewFont)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-createfontindirectw
        win->layout.hFont = CreateFontIndirectW(&win->layout.scaledLogicalFont);  // [in] const LOGFONTW *lplf
        if (NULL == win->layout.hFont)
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,                                                                             // _In_ FILE          *stream
                L"NULL == CreateFontIndirectW(lfHeight:%d, lfFaceName[%ls])",                       // _In_ const wchar_t *format
                win->layout.scaledLogicalFont.lfHeight, win->layout.scaledLogicalFont.lfFaceName);  // ...
        }
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdc
    HDC hDC = GetDC(win->hWnd);  // [in] HWND hWnd
    if (NULL == hDC)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                // _In_ FILE          *stream
                                      L"GetDC(win->hWnd)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-selectobject
    HFONT hPrevFont = (HFONT) SelectObject(hDC,                           // [in] HDC      hdc
                                           (HGDIOBJ) win->layout.hFont);  // [in] HGDIOBJ h
    if (NULL == hPrevFont || HGDI_ERROR == hPrevFont)
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                                       // _In_ FILE          *stream
                                      L"NULL|HGDI_ERROR == SelectObject(hDC, win->layout.hFont)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-textmetricw
    TEXTMETRICW fontMetrics = {0};

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-gettextmetricsw
    if (0 == GetTextMetricsW(hDC, &fontMetrics))
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                  // _In_ FILE          *stream
                                      L"GetTextMetricsW(hDC, &fontMetrics)");  // _In_ const wchar_t *msg
    }

    const SIZE messageSize =
        Win32TextCalcSize(hDC,                   // _In_ HDC                     hDC
                          &win->b->messageWStr,  // _In_ const struct Win32WStr *wstr
                          DT_NOPREFIX);          // _In_ UINT                    drawTextFormat
/*
    static int inc = 0;
    WIN32_LOGWF(stderr, L"inc: %d\n", inc);
    messageSize.cx += inc;
//    messageSize.cy += inc;
    ++inc;*/

    // This is an empircal adjustment.
    const LONG adjMessageDimX = -1 * win->layout.scaledLogicalFont.lfHeight;
    const LONG adjMessageDimY = -1 * win->layout.scaledLogicalFont.lfHeight;

    SIZE adjMessageSize = { .cx = messageSize.cx + adjMessageDimX,
                            .cy = messageSize.cy + adjMessageDimY };

    WIN32_LOGWF(stderr, L"StaticCalcWindowLayout: messageSize{.cx=%d, .cy=%d}, adjMessageSize{.cx=%d, .cy=%d}\n",
                messageSize.cx, messageSize.cy, adjMessageSize.cx, adjMessageSize.cy);

    if (0 != win->layout.richEditMinSize.cx)
    {
        adjMessageSize.cx = max(adjMessageSize.cx, win->layout.richEditMinSize.cx + adjMessageDimX);
        adjMessageSize.cy = max(adjMessageSize.cy, win->layout.richEditMinSize.cy + adjMessageDimY);

        WIN32_LOGWF(stderr, L"StaticCalcWindowLayout: messageSize{.cx=%d, .cy=%d}, adjMessageSize{.cx=%d, .cy=%d}\n",
                    messageSize.cx, messageSize.cy, adjMessageSize.cx, adjMessageSize.cy);
    }

    struct Win32LayoutDefaultButtonSize defaultButtonSize =
        Win32LayoutCalcDefaultButtonSize(hDC,                 // _In_  HDC   hDC,
                                         win->layout.hFont);  // _In_  HFONT hFont

    SIZE *buttonSizeArr =
        Win32CAllocOrAbort(win->b->buttons.arr.len,  // _In_ const size_t numItem
                           sizeof(SIZE));            // _In_ const size_t sizeOfEachItem
    size_t allButtonsWidth = 0;

    for (size_t i = 0; i < win->b->buttons.arr.len; ++i)
    {
        struct Win32MessageBoxButton *button = win->b->buttons.arr.arr + i;
        SIZE *buttonSize = buttonSizeArr + i;

        *buttonSize = Win32LayoutCalcButtonSize(hDC,                  // _In_  HDC                                  hDC,
                                                &button->labelWStr,   // _In_  struct Win32WStr                    *buttonLabelWStr,
                                                &defaultButtonSize);  // _In_  struct Win32LayoutDefaultButtonSize *defaultButtonSize);
        if (i > 0)
        {
            allButtonsWidth += (2 * scaledSpacing);
        }
        allButtonsWidth += buttonSize->cx;
    }

    // There is tension between: (1) optional icon + message and (2) buttons.
    // Calc width of both, then select max.
    const LONG width  = scaledSpacing + win->layout.iconSize.cx + (0 == win->layout.iconSize.cx ? 0 : 2 * scaledSpacing)
                      + adjMessageSize.cx + scaledSpacing;

    const LONG width2 = scaledSpacing + allButtonsWidth + scaledSpacing;

    const LONG width3 = max(width, width2);

    const LONG height  = scaledSpacing + win->layout.iconSize.cy + (0 == win->layout.iconSize.cy ? 0 : 2 * scaledSpacing)
                       + buttonSizeArr[0].cy + scaledSpacing;

    const LONG height2 = scaledSpacing + adjMessageSize.cy + (2 * scaledSpacing)
                       + buttonSizeArr[0].cy + scaledSpacing;

    const LONG height3 = max(height, height2);

    win->layout.clientSize = (SIZE) { .cx = width3, .cy = height3 };
  
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getparent
    const HWND parentHWnd = GetParent(win->hWnd);  // [in] HWND hWnd
    if (NULL == parentHWnd)
    {
        Win32LastErrorFPutWSThenAbort(stderr,               // _In_ FILE          *stream
                                      L"GetParent(hWnd)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getwindowrect
    RECT parentRect = {0};
    if (0 == GetWindowRect(parentHWnd,    // [in]  HWND   hWnd
                           &parentRect))  // [out] LPRECT lpRect
    {
        Win32LastErrorFPutWSThenAbort(stderr,                              // _In_ FILE          *stream
                                      L"GetWindowRect(parentHWnd, ...)");  // _In_ const wchar_t *msg
    }

    const LONG parentWidth  = Win32RectGetWidth(parentRect);  // _In_ const RECT r
    const LONG parentHeight = Win32RectGetHeight(parentRect);  // _In_ const RECT r

    const LONG signedLeftOffset = (parentWidth  - width3 ) / 2;
    const LONG signedTopOffset  = (parentHeight - height3) / 2;

    const LONG left = parentRect.left + signedLeftOffset;
    const LONG top  = parentRect.top  + signedTopOffset;

    RECT adjRect = { .left   = left,
                     .top    = top,
                     .right  = left + width3,
                     .bottom = top  + height3 };
    
    if (0 == AdjustWindowRectExForDpi(
                 &adjRect,                                          // [in, out] LPRECT lpRect
                 win->createStruct.style,                           // [in]      DWORD  dwStyle
                 (NULL == win->createStruct.hMenu) ? FALSE : TRUE,  // [in]      BOOL   bMenu
                 win->createStruct.dwExStyle,                       // [in]      DWORD  dwExStyle
                 win->layout.dpi.dpi))                              // [in]      UINT   dpi
    {
        Win32LastErrorFPutWSThenAbort(stderr,                          // _In_ FILE          *stream
                                      L"AdjustWindowRectExForDpi()");  // _In_ const wchar_t *msg
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: AdjustWindowRectExForDpi(): RECT{.left = %d->%d, .top = %d->%d, .right = %d->%d, .bottom = %d->%d}\n",
                      left, adjRect.left, top, adjRect.top, left + width, adjRect.right, top + height, adjRect.bottom);

    win->layout.windowNonClientRectEx = Win32RectCreateEx(adjRect);  // _In_ const RECT r

    if (0 == win->layout.buttonRectExArr.len)
    {
        struct RECTEx r0 = {0};
        for (size_t i = 0; i < win->b->buttons.arr.len; ++i)
        {
            RECTExArrAppend(&win->layout.buttonRectExArr,  // _Inout_ struct RECTExArr *arr
                            &r0);                          // _In_    struct RECTEx    *item
        }
    }
/*
+--------------------------------------------------------+
|      10                                                |
|    +------------+        +------------------------+    |
| 10 | (optional) |   20   | message                | 10 |
|    | icon       |        |                        |    |
|    +------------+        |                        |    |
|                          |                        |    |
|                          +------------------------+    |
|                                                        |
|                                             20         |
|                                                        |
|                    +----------+        +----------+    |
|                    |   Yes    |   20   |    No    | 10 |
|                    +----------+        +----------+    |
|                                             10         |
+--------------------------------------------------------+
*/
    LONG nextButtonRight = width3 - scaledSpacing;

    // Intentional: Iterate in reverse.  This is tricky to do with an unsigned 64-bit iterator!
    for (size_t i = win->b->buttons.arr.len - 1; i < (size_t) -1; --i)
    {
        const SIZE *buttonSize = buttonSizeArr + i;

        struct RECTEx *buttonRectEx = win->layout.buttonRectExArr.arr + i;

        *buttonRectEx =
            Win32RectCreateEx((RECT) {
                .left   = nextButtonRight - buttonSize->cx,
                .top    = height3 - scaledSpacing - buttonSize->cy,
                .right  = nextButtonRight,
                .bottom = height3 - scaledSpacing,
            });

        nextButtonRight -= buttonSize->cx + (2 * scaledSpacing);
    }

    if (NULL != win->b->hNullableIcon)
    {
        win->layout.iconRectEx =
            Win32RectCreateEx((RECT) {
                .left   = scaledSpacing,
                .top    = scaledSpacing,
                .right  = scaledSpacing + win->layout.iconSize.cx,
                .bottom = scaledSpacing + win->layout.iconSize.cy,
            });
    }

    const LONG msgLeft = win->layout.iconRectEx.r.right + (0 == win->layout.iconSize.cx ? 0 : 2 * scaledSpacing);
    const LONG msgTop  = scaledSpacing;

    win->layout.messageRectEx =
        Win32RectCreateEx((RECT) {
            .left   = msgLeft,
            .top    = msgTop,
            .right  = msgLeft + adjMessageSize.cx,
            .bottom = msgTop  + adjMessageSize.cy,
        });

    Win32FreeOrAbort((void **) &buttonSizeArr);  // _Inout_ void **p

    StaticResizeWindow(win->hWnd,                            // _In_ const HWND           hWnd
                       &win->layout.windowNonClientRectEx);  // _In_ const struct RECTEx *r
}

static void
StaticRefreshWindowLayout(_Inout_ struct Window *win)
{
    StaticCalcWindowLayout(win);  // _Inout_ struct Window *win

    if (NULL != win->nullableHWndStaticIcon)
    {
        StaticResizeWindow(win->nullableHWndStaticIcon,  // _In_ const HWND           hWnd
                           &win->layout.iconRectEx);     // _In_ const struct RECTEx *r
    }

    StaticResizeWindow(win->hWndRichEditMessage,     // _In_ const HWND           hWnd
                       &win->layout.messageRectEx);  // _In_ const struct RECTEx *r

    for (size_t i = 0; i < win->b->buttons.arr.len; ++i)
    {
        const struct RECTEx *buttonRectEx = win->layout.buttonRectExArr.arr + i;
        const HWND hButton = win->hWndButtonArr.arr[i];

        StaticResizeWindow(hButton,        // _In_ const HWND           hWnd
                           buttonRectEx);  // _In_ const struct RECTEx *r
    }
}

static void
StaticRichEditAppendText(_In_ HWND                    hRichEdit,
                         _In_ const struct Win32WStr *textWStr,
                         _In_ const DWORD             textEffects,
                         _In_ const struct Win32WStr *fontFaceNameWStr,
                         _In_ const int               unscaledFontPointSize)
{
    WIN32_ASSERT(NULL != hRichEdit);  // _In_ const bool assertResult
    Win32WStrAssertValid(textWStr);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(fontFaceNameWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(unscaledFontPointSize > 0);  // _In_ const bool assertResult

    const uint32_t textLen = StaticRichEditGetTextLen(hRichEdit);  // _In_ HWND hRichEdit

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-setsel
    // "This message does not return a value."
    SendMessage(
        hRichEdit,  // [in] HWND   hWnd
        EM_SETSEL,  // [in] UINT   Msg
        // "The starting character position of the selection."
        textLen,    // [in] WPARAM wParam
        // "The ending character position of the selection."
        textLen);   // [in] LPARAM lParam

/* Ref: https://github.com/wine-mirror/wine/blob/master/include/richedit.h#L302
typedef struct _charformat2w {
    UINT       cbSize;
    DWORD      dwMask;
    DWORD      dwEffects;
    LONG       yHeight;
    LONG       yOffset;
    COLORREF   crTextColor;
    BYTE       bCharSet;
    BYTE       bPitchAndFamily;
    WCHAR      szFaceName[LF_FACESIZE];
    WORD       pad; // Not in MS's C version, but needed to ensure that wWeight is at the correct offset to match the C++ version
    WORD       wWeight;
    SHORT      sSpacing;
    COLORREF   crBackColor;
    LCID       lcid;
    DWORD      dwReserved;
    SHORT      sStyle;
    WORD       wKerning;
    BYTE       bUnderlineType;
    BYTE       bAnimation;
    BYTE       bRevAuthor;
} CHARFORMAT2W;
*/
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/richedit/ns-richedit-charformat2w_1
    CHARFORMAT2W fmt = {0};
    fmt.cbSize = sizeof(fmt);
    fmt.dwMask = CFM_BOLD | CFM_ITALIC | CFM_UNDERLINE | CFM_FACE | CFM_SIZE | CFM_LINK;// | CFM_LINKPROTECTED;
    fmt.dwEffects = textEffects;

    WIN32_ASSERT(0 == wcsncpy_s(fmt.szFaceName,                    // wchar_t *strDest
                                WIN32_ARRAY_SIZE(fmt.szFaceName),  // size_t numberOfElements
                                fontFaceNameWStr->arr,             // const wchar_t *strSource
                                fontFaceNameWStr->len));           // size_t count

    // In the Win32 API, a twip ("twentieth of a point") is a device-independent unit of measurement equal to
    // 1/1440 of an inch (or 1/20 of a typographic point).
    const LONG twipsPerPoint = 20;
    fmt.yHeight = twipsPerPoint * unscaledFontPointSize;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-setcharformat
    if (0 == SendMessage(hRichEdit,         // [in] HWND   hWnd
                         EM_SETCHARFORMAT,  // [in] UINT   Msg
                         // "Applies the formatting to the current selection.
                         //  If the selection is empty, the character formatting is applied to the insertion point,
                         //  and the new character format is in effect only until the insertion point changes."
                         SCF_SELECTION,     // [in] WPARAM wParam
                         // "The ending character position of the selection."
                         (LPARAM) &fmt))    // [in] LPARAM lParam
    {
        Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                      L"0 == SendMessage(hRichEdit, EM_SETCHARFORMAT, SCF_SELECTION, ...)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-replacesel
    // "This message does not return a value."
    SendMessage(
        hRichEdit,                // [in] HWND   hWnd
        EM_REPLACESEL,            // [in] UINT   Msg
        // "Specifies whether the replacement operation can be undone.
        //  If this is TRUE, the operation can be undone. If this is FALSE, the operation cannot be undone."
        FALSE,                    // [in] WPARAM wParam
        // "A pointer to a null-terminated string containing the replacement text."
        (LPARAM) textWStr->arr);  // [in] LPARAM lParam
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-create
static void
StaticWindowProc_WM_CREATE(_In_ const HWND   hWnd,
                           __attribute__((unused))
                           _In_ const WPARAM wParam,
                           __attribute__((unused))
                           _In_ const LPARAM lParam)
{
    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,              // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,  // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    StaticCalcWindowLayout(win);  // _Inout_ struct Window *win

    if (NULL != win->b->hNullableIcon)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createwindowexw
        win->nullableHWndStaticIcon =
            CreateWindowExW(
                0,                              // [in]           DWORD     dwExStyle
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/static-controls
                WC_STATICW,                     // [in, optional] LPCWSTR   lpClassName
                NULL,                           // [in, optional] LPCWSTR   lpWindowName,
                // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
                (DWORD) (                       // [in]           DWORD     dwStyle
                    WS_CHILD  // The window is a child window. A window with this style cannot have a menu bar. This style cannot be used with the WS_POPUP style.
                    | WS_VISIBLE  // The window is initially visible.
                    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/static-control-styles
                    | SS_ICON),  // "An icon to be displayed in the dialog box."
                win->layout.iconRectEx.r.left,  // [in]           int       X
                win->layout.iconRectEx.r.top,   // [in]           int       Y
                win->layout.iconRectEx.width,   // [in]           int       nWidth
                win->layout.iconRectEx.height,  // [in]           int       nHeight
                hWnd,                           // [in, optional] HWND      hWndParent
                (HMENU) MB_IDC_ICON,            // [in, optional] HMENU     hMenu
                win->createStruct.hInstance,    // [in, optional] HINSTANCE hInstance
                NULL);                          // [in, optional] LPVOID    lpParam

        if (NULL == win->nullableHWndStaticIcon)
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,       // _In_ FILE *stream
                L"nullableHWndStaticIcon: CreateWindowExW(lpClassName[%ls], ...)",  // _In_ const wchar_t *format
                WC_STATICW);  // ...
        }

        WIN32_DEBUG_LOGWF(stdout, L"INFO: nullableHWndStaticIcon: %p\n", win->nullableHWndStaticIcon);

        // Below, the Win32 message STM_SETICON return value is ambiguous.
        // Zero can indicate (a) error, or (b) no previous icon.
        // The trick: Clean the last error, send message, then check if last error is non-zero (error).

        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
        SetLastError(0);  // [in] DWORD dwErrCode

        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/stm-seticon
        // "The return value is a handle to the icon previously associated with the icon control, or zero if an error occurs."
        const LRESULT prevHIcon =
            SendMessage(
                win->nullableHWndStaticIcon,        // [in] HWND   hWnd
                STM_SETICON,                     // [in] UINT   Msg
                // "Handle to the icon to associate with the icon control."
                (WPARAM) win->b->hNullableIcon,  // [in] WPARAM wParam
                // "This parameter is not used."
                0);                              // [in] LPARAM lParam

        if (0 == prevHIcon)
        {
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror
            const DWORD lastError = GetLastError();
            if (0 != lastError)
            {
                Win32LastErrorFPutWSThenAbort(stderr,  // _In_ FILE          *stream
                                                       // _In_ const wchar_t *msg
                                              L"0 == SendMessage(win->nullableHWndStaticIcon, STM_SETICON, win->b->hNullableIcon, 0)");
            }
        }
    }

    win->hWndRichEditMessage =
        CreateWindowExW(
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/list-box-styles
                                                // [in]           DWORD     dwExStyle
            (win->b->richEditHasSunkenBorder ? WS_EX_CLIENTEDGE : 0),  // "The window has a border with a sunken edge."
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
            // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/list-boxes
            MSFTEDIT_CLASS,                     // [in, optional] LPCWSTR   lpClassName
            L"",                                // [in, optional] LPCWSTR   lpWindowName,
            // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
            (DWORD) (                           // [in]           DWORD     dwStyle
                WS_CHILD         // "The window is a child window. A window with this style cannot have a menu bar.
                                 //  This style cannot be used with the WS_POPUP style."
                | WS_VISIBLE     // "The window is initially visible."
                | WS_TABSTOP     // "The window is a control that can receive the keyboard focus when the user presses the TAB key.
                                 //  Pressing the TAB key changes the keyboard focus to the next control with the WS_TABSTOP style."
//                | WS_HSCROLL     // "The window has a horizontal scroll bar."
//                | WS_VSCROLL     // "The window has a vertical scroll bar."
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/rich-edit-control-styles
//                | ES_AUTOVSCROLL | ES_AUTOHSCROLL
                | ES_SAVESEL     // "Preserves the selection when the control loses the focus.
                                 //  By default, the entire contents of the control are selected when it regains the focus."
                | ES_LEFT        // "Left aligns text."
                | ES_MULTILINE   // "Designates a multiline edit control."
                | ES_READONLY    // "Prevents the user from typing or editing text in the edit control."
                | ES_NOHIDESEL), // "Prevents the user from typing or editing text in the edit control."
            win->layout.messageRectEx.r.left,   // [in]           int       X
            win->layout.messageRectEx.r.top,    // [in]           int       Y
            win->layout.messageRectEx.width,    // [in]           int       nWidth
            win->layout.messageRectEx.height,   // [in]           int       nHeight
            hWnd,                               // [in, optional] HWND      hWndParent
            (HMENU) MB_IDC_RICHEDIT,            // [in, optional] HMENU     hMenu
                                                // "For a child window, hMenu specifies the child-window identifier, an integer value used by a dialog box control to notify its parent about events.
                                                //  The application determines the child-window identifier; it must be unique for all child windows with the same parent window."
            win->createStruct.hInstance,        // [in, optional] HINSTANCE hInstance
            NULL);                              // [in, optional] LPVOID    lpParam

    if (NULL == win->hWndRichEditMessage)
    {
        Win32LastErrorFPrintFWThenAbort(
            stderr,                                           // _In_ FILE *stream
            L"hWndRichEditMessage: CreateWindowExW(lpClassName[%ls])",  // _In_ const wchar_t *format
            MSFTEDIT_CLASS);                                  // ...
    }

    WIN32_DEBUG_LOGWF(stdout, L"INFO: hWndRichEditMessage: %p\n", win->hWndRichEditMessage);

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor
    const COLORREF winSysColor = GetSysColor(COLOR_BTNFACE);  // [in] int nIndex

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-setbkgndcolor
    // "This message returns the original background color."
    SendMessage(
        win->hWndRichEditMessage,  // [in] HWND   hWnd
        EM_SETBKGNDCOLOR,       // [in] UINT   Msg
        // "Specifies whether to use the system color.
        //  If this parameter is a nonzero value, the background is set to the window background system color.
        //  Otherwise (zero), the background is set to the specified color."
        0,                      // [in] WPARAM wParam
        // "A COLORREF structure specifying the color if wParam is zero."
        (LPARAM) winSysColor);  // [in] LPARAM lParam

    for (size_t i = 0; i < win->b->richEditActionPtrArr.len; ++i)
    {
        const struct Win32MessageBoxRichEditAction *action = win->b->richEditActionPtrArr.arr[i];
        if (ACTION_APPEND == action->type)
        {
            CHARRANGE cr = {0};
            if (CFE_LINK & action->append.textEffects)
            {
                const uint32_t textLen = StaticRichEditGetTextLen(win->hWndRichEditMessage);  // _In_ HWND hRichEdit
                cr.cpMin = textLen;
            }
                
            StaticRichEditAppendText(win->hWndRichEditMessage,               // _In_ HWND                    hRichEdit
                                     &action->append.textWStr,            // _In_ const struct Win32WStr *textWStr
                                     action->append.textEffects,          // _In_ const DWORD             textEffects
                                     &win->layout.fontFaceNameWStr,       // _In_ const struct Win32WStr *fontFaceNameWStr
                                     win->layout.unscaledFontPointSize);  // _In_ const int               unscaledFontPointSize

            if (CFE_LINK & action->append.textEffects)
            {
                const uint32_t textLen = StaticRichEditGetTextLen(win->hWndRichEditMessage);  // _In_ HWND hRichEdit
                cr.cpMax = textLen;

                const struct Url url = {
                    .textWStr = action->append.textWStr,
                    .urlWStr  = action->append.urlWStr,
                };

                struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

                if (false ==
                        Win32HashMapTryPut(
                            win->b->richEditCharRangeToUrlHashMap,  // _Inout_ struct Win32HashMap                       *map
                            &cr,                                    // _In_    const void                                *key
                            &url,                                   // _In_    const void                                *nullableValue
                            &StaticHashMapUrlCopy,                  // _In_    const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                            &StaticHashMapUrlFreeOrAbort,           // _In_    const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                            &HASH_MAP_PUT_POLICY_FUNCTOR,           // _In_    const struct Win32HashMapPutPolicyFunctor *policyFunctor
                            &errorWStr))                            // _Out_   struct Win32WStr                          *errorWStr
                {
                    WIN32_LOGWF(stderr,                                        // _In_ FILE          *fp
                                L"ERROR: Duplicate URL CHARRANGE {%d, %d}\n",  // _In_ const wchar_t *format
                                cr.cpMin, cr.cpMax);                           // _In_ ...
                    abort();
                }
            }
        }
        else {
            (action->custom)(win->hWndRichEditMessage);  // HWND hRichEdit
        }
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/commctrl/nf-commctrl-setwindowsubclass
    if (FALSE == SetWindowSubclass(win->hWndRichEditMessage,       // [in] HWND         hWnd
                                   StaticRichEditSubclassProc,  // [in] SUBCLASSPROC pfnSubclass
                                   MB_IDC_RICHEDIT,             // [in] UINT_PTR     uIdSubclass
                                   (DWORD_PTR) win))            // [in] DWORD_PTR    dwRefData
    {
        Win32LastErrorFPutWSThenAbort(stderr,                                             // _In_ FILE          *stream
                                      L"SetWindowSubclass(win->hWndRichEditMessage, ...)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-geteventmask
    // "This message returns the event mask for the rich edit control."
    const LRESULT currRichEditEventMask =
        SendMessage(
            win->hWndRichEditMessage,  // [in] HWND   hWnd
            EM_GETEVENTMASK,        // [in] UINT   Msg
            // "This parameter is not used; it must be zero."
            0,                      // [in] WPARAM wParam
            // "New event mask for the rich edit control."
            0);                     // [in] LPARAM lParam

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-seteventmask
    // "This message returns the previous event mask."
    __attribute__((unused))
    const LRESULT prevRichEditEventMask =
        SendMessage(
            win->hWndRichEditMessage,  // [in] HWND   hWnd
            EM_SETEVENTMASK,        // [in] UINT   Msg
            // "This parameter is not used; it must be zero."
            0,                      // [in] WPARAM wParam
            // "New event mask for the rich edit control."
            (LPARAM) (              // [in] LPARAM lParam
                currRichEditEventMask
                | ENM_LINK              // "Sends EN_LINK notifications when the mouse pointer is over text that has the CFE_LINK..."
                | ENM_REQUESTRESIZE));  // "Sends EN_REQUESTRESIZE notifications."

    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/em-seteditstyle
    __attribute__((unused))
    const LRESULT richEditEditStyle =
        SendMessage(
            win->hWndRichEditMessage,   // [in] HWND   hWnd
            EM_SETEDITSTYLE,         // [in] UINT   Msg
            // "Specifies one or more edit style flags."
            SES_NOFOCUSLINKNOTIFY,   // [in] WPARAM wParam
            // "A mask consisting of one or more of the wParam values."
            SES_NOFOCUSLINKNOTIFY);  // [in] LPARAM lParam

    Win32MenuOwnerDrawInit(win->hWndRichEditMessage,  // _In_  const HWND                 hWnd
                           &win->layout.dpi,          // _In_  const struct Win32DPI     *dpi
                           win->layout.hFont,         // _In_  HFONT                      hFont
                           &win->menuOwnerDraw);      // _Out_ struct Win32MenuOwnerDraw *ownerDraw

    for (size_t i = 0; i < win->b->buttons.arr.len; ++i)
    {
        const struct RECTEx *buttonRectEx = win->layout.buttonRectExArr.arr + i;
        const struct Win32MessageBoxButton *button = win->b->buttons.arr.arr + i;

        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/button-styles
        // (default push button) Creates a push button that behaves like a BS_PUSHBUTTON style button, but has a distinct appearance.
        // If the button is in a dialog box, the user can select the button by pressing the ENTER key,
        // even when the button does not have the input focus.
        // This style is useful for enabling the user to quickly select the most likely (default) option.
        const DWORD DEFPUSHBUTTON = (win->b->buttons.defaultButtonId == button->id) ? BS_DEFPUSHBUTTON : 0;

        HWND hButton =
            CreateWindowExW(
                0,                            // [in]           DWORD     dwExStyle
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/common-control-window-classes
                // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/buttons
                WC_BUTTONW,                   // [in, optional] LPCWSTR   lpClassName
                button->labelWStr.arr,        // [in, optional] LPCWSTR   lpWindowName
                // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-styles
                (DWORD) (                     // [in]           DWORD     dwStyle
                    WS_CHILD            // The window is a child window. A window with this style cannot have a menu bar.
                                        // This style cannot be used with the WS_POPUP style.
                    | WS_VISIBLE        // The window is initially visible.
                    | WS_TABSTOP        // The window is a control that can receive the keyboard focus when the user presses the TAB key.
                                        // Pressing the TAB key changes the keyboard focus to the next control with the WS_TABSTOP style.
                    // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/button-styles
                    | BS_CENTER         // Centers text horizontally in the button rectangle.
                    | BS_VCENTER        // Places text in the middle (vertically) of the button rectangle.
                    | DEFPUSHBUTTON
                    | BS_PUSHBUTTON     // Creates a push button that posts a WM_COMMAND message to the owner window when the user selects the button.
                    | BS_TEXT),         // Specifies that the button displays text.
                buttonRectEx->r.left,         // [in]           int       X
                buttonRectEx->r.top,          // [in]           int       Y
                buttonRectEx->width,          // [in]           int       nWidth
                buttonRectEx->height,         // [in]           int       nHeight
                hWnd,                         // [in, optional] HWND      hWndParent
                // "For a child window, hMenu specifies the child-window identifier, an integer value used by a dialog box control to notify its parent about events.
                //  The application determines the child-window identifier; it must be unique for all child windows with the same parent window."
                (HMENU) (size_t) button->id,  // [in, optional] HMENU     hMenu
                win->createStruct.hInstance,  // [in, optional] HINSTANCE hInstance
                NULL);                        // [in, optional] LPVOID    lpParam

        if (NULL == hButton)
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,                                                // _In_ FILE          *stream
                L"hButton/%d/%ls: CreateWindowExW(lpClassName[%ls])",  // _In_ const wchar_t *format
                button->id, button->labelWStr.arr, WC_BUTTONW);        // ...
        }

        WIN32_DEBUG_LOGWF(stdout, L"INFO: hButton/%d/%ls: %p\n", button->id, button->labelWStr.arr, hButton);

        HWNDArrAppend(&win->hWndButtonArr,  // _Inout_ struct HWNDArr *arr
                      &hButton);            // _In_    HWND           *item

        // "This message does not return a value."
        SendMessage(
            hButton,                     // [in] HWND   hWnd
            WM_SETFONT,                  // [in] UINT   Msg
            (WPARAM) win->layout.hFont,  // [in] WPARAM wParam
            // "The low-order word of lParam specifies whether the control should be redrawn immediately upon setting the font.
            //  If this parameter is TRUE, the control redraws itself."
            MAKELPARAM(                    // [in] LPARAM lParam
                FALSE,  // [in] WORD loword
                0));    // [in] WORD hiword
    }

    if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID != win->b->buttons.defaultButtonId)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createacceleratortablew
        win->nullableEnterHAccel =
            CreateAcceleratorTableW(
                (ACCEL *) RETURN_ACCEL_ARR,           // [in] LPACCEL paccel
                WIN32_ARRAY_SIZE(RETURN_ACCEL_ARR));  // [in] int     cAccel

        if (NULL == win->nullableEnterHAccel)
        {
            Win32LastErrorFPutWSThenAbort(stderr,                                                      // _In_ FILE          *stream
                                          L"NULL == CreateAcceleratorTableW(RETURN_ACCEL_ARR, ...)");  // _In_ const wchar_t *msg
        }
    }

    if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID != win->b->buttons.escapeButtonId)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-createacceleratortablew
        win->nullableEscapeHAccel =
            CreateAcceleratorTableW(
                (ACCEL *) ESCAPE_ACCEL_ARR,           // [in] LPACCEL paccel
                WIN32_ARRAY_SIZE(ESCAPE_ACCEL_ARR));  // [in] int     cAccel

        if (NULL == win->nullableEscapeHAccel)
        {
            Win32LastErrorFPutWSThenAbort(stderr,                                                      // _In_ FILE          *stream
                                          L"NULL == CreateAcceleratorTableW(ESCAPE_ACCEL_ARR, ...)");  // _In_ const wchar_t *msg
        }
    }

// TODO: Add tooltip dialog, icon, message to "Ctrl+C to copy message"
// TODO: Add system menu entry to Copy message\tCtrl+C
// TODO: Fix bad error message when fail to parse JSON
}

static void
StaticHideMainWindow(_In_ struct Window *win)
{
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-showwindow
    // "If the window was previously visible, the return value is nonzero.
    //  If the window was previously hidden, the return value is zero."
    ShowWindow(win->hWnd,  // [in] HWND hWnd,
               SW_HIDE);   // [in] int  nCmdShow

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getparent
    const HWND parentHWnd = GetParent(win->hWnd);  // [in] HWND hWnd
    if (NULL == parentHWnd)
    {
        Win32LastErrorFPutWSThenAbort(stderr,               // _In_ FILE          *stream
                                      L"GetParent(hWnd)");  // _In_ const wchar_t *msg
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-enablewindow
    // "If the window was previously disabled, the return value is nonzero.
    //  If the window was not previously disabled, the return value is zero."
    __attribute__((unused))
    const bool result = EnableWindow(parentHWnd,  // [in] HWND hWnd
                                     TRUE);       // [in] BOOL bEnable

    // Below, the Win32 API SetActiveWindow() return value is ambiguous.
    // NULL can indicate (a) error, or (b) previously active window (or NULL if none).
    // The trick: Clean the last error, send message, then check if last error is non-zero (error).

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-setlasterror
    SetLastError(0);  // [in] DWORD dwErrCode

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setactivewindow
    const HWND prevHWnd = SetActiveWindow(parentHWnd);  // [in] HWND hWnd
    if (NULL == prevHWnd)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/errhandlingapi/nf-errhandlingapi-getlasterror
        const DWORD lastError = GetLastError();
        if (0 != lastError)
        {
            Win32LastErrorFPutWSThenAbort(stderr,                                  // _In_ FILE          *stream
                                          L"NULL == SetActiveWindow(parentHWnd)"); // _In_ const wchar_t *msg
        }
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged
static void
StaticWindowProc_WM_DPICHANGED(_In_ const HWND   hWnd,
                               // "The HIWORD of the wParam contains the Y-axis value of the new dpi of the window.
                               //  The LOWORD of the wParam contains the X-axis value of the new DPI of the window.
                               //  For example, 96, 120, 144, or 192. The values of the X-axis and the Y-axis are identical for Windows apps."
                               __attribute__((unused))
                               _In_ const WPARAM wParam,
                               // "A pointer to a RECT structure that provides a suggested size and position
                               //  of the current window scaled for the new DPI.
                               //  The expectation is that apps will reposition and resize windows based on the suggestions
                               //  provided by lParam when handling this message."
                               _In_ const LPARAM lParam)
{
    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,              // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,  // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    // The strategy here: Only use top left point from the suggested window non-client rect.
    // Preserve the width and height from StaticRefreshWindowLayout().
    RECT *windowNonClientRect = (RECT *) lParam;

    // This will update win->layout.windowNonClientRectEx.
    StaticRefreshWindowLayout(win);  // _Inout_ struct Window *win

    // If negative, we need to shift the window left, else right.
    const LONG leftDiff = windowNonClientRect->left - win->layout.windowNonClientRectEx.r.left;
    // If negative, we need to shift the window up, else down.
    const LONG topDiff = windowNonClientRect->top - win->layout.windowNonClientRectEx.r.top;

    if (0 != leftDiff || 0 != topDiff)
    {
        // Intentional: It is safe to only operate on RECTEx.r because we *only* shift left/right/up/down.
        // We do not touch width or height.
        RECT *r = &win->layout.windowNonClientRectEx.r;
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-offsetrect
        if (0 == OffsetRect(r,         // [in, out] LPRECT lprc
                            leftDiff,  // [in]      int    dx
                            topDiff))  // [in]      int    dy
        {
            Win32LastErrorFPrintFWThenAbort(
                stderr,                                                    // _In_ FILE          *stream
                                                                           // _In_ const wchar_t *format
                L"0 == OffsetRect(&win->layout.windowNonClientRectEx.r{left=%d, top=%d, right=%d, bottom=%d}, leftDiff:%d, topDiff:%d)",
                r->left, r->top, r->right, r->bottom, leftDiff, topDiff);  // ...
        }

        StaticResizeWindow(win->hWnd,                            // _In_ const HWND           hWnd
                           &win->layout.windowNonClientRectEx);  // _In_ const struct RECTEx *r
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-command
// "Use of the wParam and lParam parameters are summarized here.
//  Message Source | wParam (high word)                | wParam (low word)              | lParam
//  Menu           | 0                                 | Menu identifier (IDM_*)        | 0
//  Accelerator    | 1                                 | Accelerator identifier (IDM_*) | 0
//  Control        | Control-defined notification code | Control identifier             | Handle to the control window"
static void
StaticWindowProc_WM_COMMAND(_In_ const HWND   hWnd,
                            _In_ const WPARAM wParam,
                            __attribute__((unused))
                            _In_ const LPARAM lParam)
{
    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,              // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,  // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description
    bool mustHideMainWindow = false;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/hiword
    const DWORD notifCode = HIWORD(wParam);
    if (BN_CLICKED == notifCode)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/loword
        const LONG buttonId = LOWORD(wParam);

        if (buttonId == win->b->buttons.helpButtonId)
        {
            const HWND parentHWnd = StaticGetParent(win);  // _In_ const struct Window *win

            const HELPINFO hi = {
                .cbSize       = sizeof(HELPINFO),
                .iContextType = HELPINFO_WINDOW,
                .iCtrlId      = 0,
                .hItemHandle  = win->hWnd,
                .dwContextId  = 0,
                .MousePos     = (POINT) { .x = 0, .y = 0 },
            };

            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessage
            // Ref: https://learn.microsoft.com/en-us/windows/win32/shell/wm-help
            // "Returns TRUE."
            SendMessage(
                parentHWnd,     // [in] HWND   hWnd
                WM_HELP,        // [in] UINT   Msg
                // "Must be zero."
                0,              // [in] WPARAM wParam
                // "The address of a HELPINFO structure that contains information about the menu item, control, dialog box, or window
                //  for which Help is requested."
                (LPARAM) &hi);  // [in] LPARAM lParam
        }
        else {
            for (size_t i = 0; i < win->b->buttons.arr.len; ++i)
            {
                const struct Win32MessageBoxButton *button = win->b->buttons.arr.arr + i;
                if (buttonId == button->id)
                {
                    win->clickedButtonId = buttonId;
                    mustHideMainWindow = true;
                    break;
                }
            }
        }
    }
    else if (1 == HIWORD(wParam) && MB_IDM_ACCEL_RETURN == LOWORD(wParam))
    {
        win->clickedButtonId = win->b->buttons.defaultButtonId;
        mustHideMainWindow = true;
    }
    else if (1 == HIWORD(wParam) && MB_IDM_ACCEL_ESCAPE == LOWORD(wParam))
    {
        win->clickedButtonId = win->b->buttons.escapeButtonId;
        mustHideMainWindow = true;
    }

    if (mustHideMainWindow)
    {
        StaticHideMainWindow(win);  // _In_ struct Window *win
    }
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-notify
static bool
StaticWindowProc_WM_NOTIFY_Try(_In_  const HWND    hWnd,
                               // "The identifier of the common control sending the message.
                               //  This identifier is not guaranteed to be unique.
                               //  An application should use the hwndFrom or idFrom member of the NMHDR structure
                               //  (passed as the lParam parameter) to identify the control."
                               __attribute__((unused))
                               _In_  const WPARAM  wParam,
                               // "A pointer to an NMHDR structure that contains the notification code and additional information.
                               //  For some notification messages, this parameter points to a larger structure
                               //  that has the NMHDR structure as its first member."
                               _In_  const LPARAM  lParam,
                               _Out_ LRESULT      *result)
{
    WIN32_ASSERT(NULL != result);  // _In_ const bool assertResult

    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,              // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,  // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    const NMHDR *notifyMsgHeader = (const NMHDR *) lParam;
    if (win->hWndRichEditMessage == notifyMsgHeader->hwndFrom)
    {
        if (EN_LINK == notifyMsgHeader->code)
        {
            const ENLINK *link = (const ENLINK *) lParam;
            if (WM_LBUTTONUP == link->msg)
            {
                // @Nullable
                const void* nullableUrl =
                    Win32HashMapTryGetValueByKey(win->b->richEditCharRangeToUrlHashMap,  // _In_ const struct Win32HashMap *map
                                                 &link->chrg);                           // _In_ const void                *key
                if (NULL == nullableUrl)
                {
                    Win32LogWF(stderr,
                               L"Internal error: Failed to find key: struct CHARRANGE { LONG cpMin:%d, LONG cpMax:%d }",
                               link->chrg.cpMin, link->chrg.cpMax);
                    abort();
                }

                const struct Url *url = nullableUrl;

                StaticOpenUrl(win->hWndRichEditMessage,  // _In_ const HWND              hWnd
                              &url->urlWStr);         // _In_ const struct Win32WStr *urlWStr

                // "Return zero to allow the control to proceed with its normal handling of the message.
                //  Return a nonzero value to prevent the control from handling the message."
                *result = 1;
                return true;
            }
        }
        else if (EN_REQUESTRESIZE == notifyMsgHeader->code)
        {
            const REQRESIZE *reqResize = (const REQRESIZE *) lParam;
            const struct RECTEx r = Win32RectCreateEx(reqResize->rc);
            win->layout.richEditMinSize = r.size;
            StaticRefreshWindowLayout(win);  // _Inout_ struct Window *win
        }
    }
    return false;
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close
/**
 * @return {@code true} caller should call {@see DefWindowProcW()}
 *         In short, return {@code true} to accept the close request.  To reject, return {@code false}.
 */
static void
StaticWindowProc_WM_CLOSE(_In_ const HWND   hWnd,
                          __attribute__((unused))
                          _In_ const WPARAM wParam,
                          __attribute__((unused))
                          _In_ const LPARAM lParam)
{
    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,              // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,  // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    if (WIN32_MESSAGE_BOX_INVALID_BUTTON_ID == win->b->buttons.escapeButtonId)
    {
        // If there is no escape button ID, then do not allow WM_CLOSE (do not hide main window).
        return;
    }
    
    win->clickedButtonId = win->b->buttons.escapeButtonId;
    StaticHideMainWindow(win);  // _In_ struct Window *win
}

// Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-destroy
static void
StaticWindowProc_WM_DESTROY(_In_ const HWND   hWnd,
                            __attribute__((unused))
                            _In_ const WPARAM wParam,
                            __attribute__((unused))
                            _In_ const LPARAM lParam)
{
    struct Window *win =
        Win32WindowHandleGetWindowPtrOrAbort(hWnd,              // _In_ const HWND     hWnd
                                             WINDOW_PTR_INDEX,  // _In_ const int      index
                                             L"GetWindowLongPtrW(hWnd, WINDOW_PTR_INDEX)");  // _In_ const wchar_t *description

    StaticWindowFreeOrAbort(&win);  // _Inout_ struct Window **win
}

// Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/nc-winuser-wndproc
static LRESULT CALLBACK
StaticWindowProc(_In_ const HWND   hWnd,
                 _In_ const UINT   uMsg,
                 _In_ const WPARAM wParam,
                 _In_ const LPARAM lParam)
{   
    WIN32_DEBUG_LOGWF(stdout, L"INFO: StaticWindowProc(HWND hWnd:%p, UINT uMsg:%u[%ls], WPARAM wParam:%llu, LPARAM lParam:%lld)\n",
                      hWnd, uMsg, Win32MsgToTextW(uMsg), wParam, lParam);
    switch (uMsg)
    {
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-nccreate
        case WM_NCCREATE:
        {   
            StaticWindowProc_WM_NCCREATE(hWnd,     // _In_  const HWND    hWnd
                                         wParam,   // _In_  const WPARAM  wParam
                                         lParam);  // _In_  const LPARAM  lParam

            // "If an application processes this message, it should return TRUE to continue creation of the window."
//            return TRUE;
            // Intentional: Allow DefWindowProcW() to run below.  This will ensure window caption is set correctly.
            break;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-create
        case WM_CREATE:
        {
            StaticWindowProc_WM_CREATE(hWnd,     // _In_  const HWND    hWnd
                                       wParam,   // _In_  const WPARAM  wParam
                                       lParam);  // _In_  const LPARAM  lParam

            // "If an application processes this message, it should return zero to continue creation of the window."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/hidpi/wm-dpichanged
        case WM_DPICHANGED:
        {
            StaticWindowProc_WM_DPICHANGED(hWnd,     // _In_  const HWND    hWnd
                                           wParam,   // _In_  const WPARAM  wParam
                                           lParam);  // _In_  const LPARAM  lParam

            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/menurc/wm-command
        case WM_COMMAND:
        {
            StaticWindowProc_WM_COMMAND(hWnd,     // _In_ const HWND   hWnd
                                        wParam,   // _In_ const WPARAM wParam
                                        lParam);  // _In_ const LPARAM lParam

            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/controls/wm-notify
        case WM_NOTIFY:
        {
            LRESULT lResult = LLONG_MIN;
            if (true == StaticWindowProc_WM_NOTIFY_Try(hWnd,       // _In_  const HWND    hWnd
                                                       wParam,     // _In_  const WPARAM  wParam
                                                       lParam,     // _In_  const LPARAM  lParam
                                                       &lResult))  // _Out_ LRESULT      *result
            {
                return lResult;
            }
            // Else: Return result from: DefWindowProcW(...)
            break;
        }
        // There are two triggers for this event: (1) system menu -> exit, (2) non-client area (top left) close button ('X').
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-close
        case WM_CLOSE:
        {
            // Note the chain here: If result is false, do not close.  Thus, do not return result from: DefWindowProcW(...)
            StaticWindowProc_WM_CLOSE(hWnd,     // _In_ const HWND   hWnd
                                      wParam,   // _In_ const WPARAM wParam
                                      lParam);  // _In_ const LPARAM lParam

            // "If an application processes this message, it should return zero."
            return 0;
        }
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/wm-destroy
        case WM_DESTROY:
        {
            StaticWindowProc_WM_DESTROY(hWnd,     // _In_ const HWND   hWnd
                                        wParam,   // _In_ const WPARAM wParam
                                        lParam);  // _In_ const LPARAM lParam

            // "If an application processes this message, it should return zero."
            return 0;
        }
    }
//    DEBUG_LOGW(stdout, L"Win32SizeGripControlWindowProc: DefWindowProc(...)\r\n");
    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-defwindowprocw
    const LRESULT x = DefWindowProcW(hWnd,     // [in] HWND   hWnd
                                     uMsg,     // [in] UINT   Msg
                                     wParam,   // [in] WPARAM wParam
                                     lParam);  // [in] LPARAM lParam
    return x;
}

void
Win32MessageBoxInit(// @Nullable
                    _In_ const HINSTANCE nullableHInstance)
{
    if (0 != global.registerClassExAtom)
    {
        return;
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-wndclassexw
    global.wndClassExW = (WNDCLASSEXW) {
        // "The size, in bytes, of this structure. Set this member to sizeof(WNDCLASSEX).
        //  Be sure to set this member before calling the GetClassInfoEx function."
        .cbSize = (UINT) sizeof(WNDCLASSEXW),
        // "The class style(s). This member can be any combination of the Class Styles."
        // Ref: https://learn.microsoft.com/en-us/windows/win32/winmsg/window-class-styles
        .style = (UINT) 0,
        // "A pointer to the window procedure. You must use the CallWindowProc function to call the window procedure."
        .lpfnWndProc = (WNDPROC) StaticWindowProc,
        // "The number of extra bytes to allocate following the window-class structure. The system initializes the bytes to zero."
        .cbClsExtra = (int) 0,
        // "The number of extra bytes to allocate following the window instance. The system initializes the bytes to zero."
        // Ref: https://stackoverflow.com/a/65876605/257299
        .cbWndExtra = (int) sizeof(void *),
        // "A handle to the instance that contains the window procedure for the class."
        // Ref: https://stackoverflow.com/questions/20140117/why-does-createwindow-take-a-hinstance-as-an-argument-if-was-already-provided
        // Ref: https://devblogs.microsoft.com/oldnewthing/20050418-59/?p=35873
        .hInstance = nullableHInstance,
        // "A handle to the class icon. This member must be a handle to an icon resource. If this member is NULL, the system provides a default icon."
        .hIcon = (HICON) 0,
        // "A handle to the class cursor. This member must be a handle to a cursor resource.
        //  If this member is NULL, an application must explicitly set the cursor shape whenever the mouse moves into the application's window.
        .hCursor = (HCURSOR) NULL,
        // "A handle to the class background brush.
        //  This member can be a handle to the physical brush to be used for painting the background, or it can be a color value.
        //  A color value must be one of the following standard system colors (the value 1 must be added to the chosen color)."
        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getsyscolor
        // "COLOR_BTNFACE: Windows 10 or greater: This value is not supported."
        .hbrBackground = (HBRUSH) (1 + COLOR_BTNFACE),  // COLOR_BTNHIGHLIGHT, COLOR_BTNSHADOW
        // "Pointer to a null-terminated character string that specifies the resource name of the class menu, as the name appears in the resource file.
        //  If you use an integer to identify the menu, use the MAKEINTRESOURCE macro.
        //  If this member is NULL, windows belonging to this class have no default menu."
        .lpszMenuName = (LPCWSTR) 0,
        // "A pointer to a null-terminated string or is an atom. If this parameter is an atom,
        //  it must be a class atom created by a previous call to the RegisterClass or RegisterClassEx function.
        //  The atom must be in the low-order word of lpszClassName; the high-order word must be zero.
        //  If lpszClassName is a string, it specifies the window class name.
        //  The class name can be any name registered with RegisterClass or RegisterClassEx,
        //  or any of the predefined control-class names.
        //  The maximum length for lpszClassName is 256.
        //  If lpszClassName is greater than the maximum length, the RegisterClassEx function will fail."
        .lpszClassName = (LPCWSTR) WIN32_MESSAGE_BOX_CLASS_NAME_WSTR.arr,
        // "A handle to a small icon that is associated with the window class.
        //  If this member is NULL, the system searches the icon resource specified by the hIcon member
        //  for an icon of the appropriate size to use as the small icon."
        .hIconSm = (HICON) NULL,
    };

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-registerclassexw
    global.registerClassExAtom = RegisterClassExW(&global.wndClassExW);
    if (0 == global.registerClassExAtom)
    {
        Win32LastErrorFPrintFWThenAbort(stderr,                                   // _In_ FILE          *stream
                                        L"RegisterClassExW(lpszClassName[%ls])",  // _In_ const wchar_t *format
                                        global.wndClassExW.lpszClassName);        // ...
    }

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/libloaderapi/nf-libloaderapi-loadlibraryw
    global.hModuleRichEdit = LoadLibraryW(L"msftedit.dll");  // Ref: [in] LPCWSTR lpLibFileName
    if (NULL == global.hModuleRichEdit)
    {                    
        Win32LastErrorFPutWSThenAbort(stderr,                               // _In_ FILE          *stream
                                      L"LoadLibraryW(L\"msftedit.dll\")");  // _In_ const wchar_t *msg
    }
}

LONG
Win32MessageBoxCreate(// @Nullable
                      _In_opt_ const HWND              nullableParentHWnd,
                      // @Nullable
                      _In_opt_ const LOGFONTW         *nullableLogicalFont,
                      _In_     const struct Win32WStr *textWStr,
                      _In_     const struct Win32WStr *captionWStr,
                      _In_     const UINT              type)
{
    Win32WStrAssertValid(textWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(0 != textWStr->len);  // _In_ const bool assertResult
    Win32WStrAssertValid(captionWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(0 != captionWStr->len);  // _In_ const bool assertResult

    Win32FlagAssertNoneOrExactlyOne(type,                  // _In_ const size_t   value
                                              // _In_ const wchar_t *errMsg
                       L"Has exactly one flag: MB_ABORTRETRYIGNORE, MB_CANCELTRYCONTINUE, MB_HELP, MB_OK, MB_OKCANCEL, MB_RETRYCANCEL, MB_YESNO, MB_YESNOCANCEL",
                       6,                     // _In_ const size_t   flagCount
                       (size_t) MB_ABORTRETRYIGNORE,   // _In_ const size_t   flag
                       (size_t) MB_CANCELTRYCONTINUE,  // _In_ ...
                       // MB_OK,  // 0x00000000L
                       (size_t) MB_OKCANCEL,
                       (size_t) MB_RETRYCANCEL,
                       (size_t) MB_YESNO,
                       (size_t) MB_YESNOCANCEL);
/*
    Win32FlagAssertNoneOrExactlyOne(type,                  // _In_ const size_t   value
                                              // _In_ const wchar_t *errMsg
                       L"Has zero or exactly one flag: MB_ICONEXCLAMATION, MB_ICONWARNING, MB_ICONINFORMATION, MB_ICONASTERISK, MB_ICONQUESTION, MB_ICONSTOP, MB_ICONERROR, MB_ICONHAND",
                       4,                     // _In_ const size_t   flagCount
                                              // _In_ ...
                       (size_t) MB_ICONEXCLAMATION,  // 0x00000030L
                       (size_t) MB_ICONINFORMATION,  // 0x00000040L
                       (size_t) MB_ICONQUESTION,     // 0x00000020L
                       (size_t) MB_ICONSTOP);        // 0x00000010L
*/
    Win32FlagAssertNoneOrExactlyOne(type,                  // _In_ const size_t   value
                                              // _In_ const wchar_t *errMsg
                       L"Has zero or exactly one flag: MB_DEFBUTTON1, MB_DEFBUTTON2, MB_DEFBUTTON3, MB_DEFBUTTON4",
                       3,                     // _In_ const size_t   flagCount
                       // MB_DEFBUTTON1,  // 0x00000000L
                       (size_t) MB_DEFBUTTON2,   // _In_ const size_t   flag
                       (size_t) MB_DEFBUTTON3,    // _In_ ...
                       (size_t) MB_DEFBUTTON4);

    Win32FlagAssertNone(type,  // _In_ const size_t   value,
                        // _In_ const wchar_t *errMsg,
                        L"Has none of these flags: MB_SYSTEMMODAL, MB_TASKMODAL, MB_DEFAULT_DESKTOP_ONLY, MB_RIGHT, MB_RTLREADING, MB_SETFOREGROUND, MB_TOPMOST, MB_SERVICE_NOTIFICATION",
                        8,  // _In_ const size_t   flagCount,
                        // MB_APPLMODAL,  // 0x00000000L
                        (size_t) MB_SYSTEMMODAL,  // _In_ const size_t   flag
                        (size_t) MB_TASKMODAL,  // _In_ ...
                        (size_t) MB_DEFAULT_DESKTOP_ONLY,
                        (size_t) MB_RIGHT,
                        (size_t) MB_RTLREADING,
                        (size_t) MB_SETFOREGROUND,
                        (size_t) MB_TOPMOST,
                        (size_t) MB_SERVICE_NOTIFICATION);

    struct Win32MessageBoxBuilder *b = Win32MessageBoxBuilderCreate();

    Win32MessageBoxBuilderSetCaption(b,             // _Inout_ struct Win32MessageBoxBuilder *b
                                     captionWStr);  // _In_    const struct Win32WStr        *captionWStr

    if (NULL != nullableLogicalFont)
    {
        Win32MessageBoxBuilderSetFont(b,                     // _Inout_  struct Win32MessageBoxBuilder *b
                                      nullableLogicalFont);  // _In_opt_ const LOGFONT                 *nullableLogicalFont
    }

    if (Win32FlagHas(type,                // _In_ const size_t value
                     MB_ICONEXCLAMATION)  // _In_ const size_t flag
    ||  Win32FlagHas(type,                // _In_ const size_t value
                     MB_ICONWARNING))     // _In_ const size_t flag
    {
        Win32MessageBoxBuilderSetSystemIcon(b,             // _Inout_ struct Win32MessageBoxBuilder *b
                                            IDI_WARNING);  // _In_    const wchar_t                 *idiValue
    }
    else if (Win32FlagHas(type,              // _In_ const size_t value
                          MB_ICONQUESTION))  // _In_ const size_t flag
    {
        Win32MessageBoxBuilderSetSystemIcon(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                            IDI_QUESTION);  // _In_    const wchar_t                 *idiValue
    }
    else if (Win32FlagHas(type,                // _In_ const size_t value
                          MB_ICONINFORMATION)  // _In_ const size_t flag
    ||  Win32FlagHas(type,                     // _In_ const size_t value
                     MB_ICONASTERISK))         // _In_ const size_t flag
    {
        Win32MessageBoxBuilderSetSystemIcon(b,                 // _Inout_ struct Win32MessageBoxBuilder *b
                                            IDI_INFORMATION);  // _In_    const wchar_t                 *idiValue
    }
    else if (Win32FlagHas(type,         // _In_ const size_t value
                          MB_ICONSTOP)  // _In_ const size_t flag
    ||  Win32FlagHas(type,              // _In_ const size_t value
                     MB_ICONERROR)      // _In_ const size_t flag
    ||  Win32FlagHas(type,              // _In_ const size_t value
                     MB_ICONHAND))      // _In_ const size_t flag
    {
        Win32MessageBoxBuilderSetSystemIcon(b,           // _Inout_ struct Win32MessageBoxBuilder *b
                                            IDI_ERROR);  // _In_    const wchar_t                 *idiValue
    }

    Win32MessageBoxBuilderSetMessage(b,                                          // _Inout_ struct Win32MessageBoxBuilder        *b
                                     1,                                          // _In_    const size_t                          count
                                     Win32MessageBoxRichEditActionCreateAppend(  // _In_    struct Win32MessageBoxRichEditAction *action
                                         textWStr,  // _In_ const struct Win32WStr *textWStr
                                         0));       // _In_ const DWORD             textEffects

    const bool hasSunkenBorder =
        Win32FlagHas(type,                                          // _In_ const size_t value
                     WIN32_MESSAGE_BOX_MESSAGE_HAS_SUNKEN_BORDER);  // _In_ const size_t flag

    Win32MessageBoxBuilderSetMessageHasSunkenBorder(b,                 // _Inout_ struct Win32MessageBoxBuilder *b
                                                    hasSunkenBorder);  // _In_    const bool                     hasSunkenBorder

    const bool hasHelpButton = Win32FlagHas(type,      // _In_ const size_t value
                                            MB_HELP);  // _In_ const size_t flag

    if (Win32FlagHas(type,                  // _In_ const size_t value
                     MB_ABORTRETRYIGNORE))  // _In_ const size_t flag
    {
        if (hasHelpButton)
        {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             3,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDABORT,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Abort"),   // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDRETRY,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Retry"),   // struct Win32WStr labelWStr
                                             },  // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDIGNORE,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Ignore"),  // struct Win32WStr labelWStr
                                             },
                                             (struct Win32MessageBoxButton) {
                                                 IDHELP,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),  // struct Win32WStr labelWStr
                                             });
        }
        else {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             3,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDABORT,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Abort"),   // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDRETRY,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Retry"),   // struct Win32WStr labelWStr
                                             },  // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDIGNORE,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Ignore"),  // struct Win32WStr labelWStr
                                             });
        }

        if (Win32FlagHas(type,            // _In_ const size_t value,
                         MB_DEFBUTTON2))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,         // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDRETRY);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON3))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDIGNORE);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON4))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_ABORTRETRYIGNORE | MB_HELP | MB_DEFBUTTON4: Help button is not allowed to be the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_ABORTRETRYIGNORE | MB_DEFBUTTON4: Message box only has three buttons, but button #4 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON1))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,         // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDABORT);  // _In_    const LONG                     defaultButtonId
        }

        // Intentional: Do not set escape button.
    }
    else if (Win32FlagHas(type,                   // _In_ const size_t value
                          MB_CANCELTRYCONTINUE))  // _In_ const size_t flag
    {
        if (hasHelpButton)
        {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             3,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                      // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),     // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDTRYAGAIN,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Try Again"),  // struct Win32WStr labelWStr
                                             },  // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDCONTINUE,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Continue"),   // struct Win32WStr labelWStr
                                             },
                                             (struct Win32MessageBoxButton) {
                                                 IDHELP,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),  // struct Win32WStr labelWStr
                                             });
        }
        else {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             3,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                      // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),     // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDTRYAGAIN,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Try Again"),  // struct Win32WStr labelWStr
                                             },  // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDCONTINUE,                                    // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Continue"),   // struct Win32WStr labelWStr
                                             });
        }

        if (Win32FlagHas(type,            // _In_ const size_t value,
                         MB_DEFBUTTON2))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,            // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDTRYAGAIN);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON3))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,            // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDCONTINUE);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON4))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_CANCELTRYCONTINUE | MB_HELP | MB_DEFBUTTON4: Help button is not allowed to be the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_CANCELTRYCONTINUE | MB_DEFBUTTON4: Message box only has three buttons, but button #4 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON1))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDCANCEL);  // _In_    const LONG                     defaultButtonId
        }

        Win32MessageBoxBuilderSetEscapeButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                IDCANCEL);  // _In_    const LONG                     escapeButtonId
    }
    else if (Win32FlagHas(type,                   // _In_ const size_t value
                          MB_OKCANCEL))  // _In_ const size_t flag
    {
        if (hasHelpButton)
        {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDOK,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&OK"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),  // struct Win32WStr labelWStr
                                             },  // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDHELP,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),  // struct Win32WStr labelWStr
                                             });
        }
        else {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDOK,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&OK"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),  // struct Win32WStr labelWStr
                                             });  // _In_    ...
        }

        if (Win32FlagHas(type,            // _In_ const size_t value,
                         MB_DEFBUTTON2))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDCANCEL);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON3))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_OKCANCEL | MB_HELP | MB_DEFBUTTON3: Help button is not allowed to be the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_OKCANCEL | MB_DEFBUTTON3: Message box only has two buttons, but button #3 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON4))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_OKCANCEL | MB_HELP | MB_DEFBUTTON4: Message box only has three buttons, but button #4 is the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_OKCANCEL | MB_DEFBUTTON4: Message box only has two buttons, but button #4 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON1))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDOK);  // _In_    const LONG                     defaultButtonId
        }

        Win32MessageBoxBuilderSetEscapeButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                IDCANCEL);  // _In_    const LONG                     escapeButtonId
    }
    else if (Win32FlagHas(type,                   // _In_ const size_t value
                          MB_RETRYCANCEL))  // _In_ const size_t flag
    {
        if (hasHelpButton)
        {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDRETRY,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Retry"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),  // struct Win32WStr labelWStr
                                             },  // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDHELP,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),  // struct Win32WStr labelWStr
                                             });
        }
        else {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDRETRY,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Retry"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),  // struct Win32WStr labelWStr
                                             });  // _In_    ...
        }

        if (Win32FlagHas(type,            // _In_ const size_t value,
                         MB_DEFBUTTON2))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDCANCEL);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON3))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_RETRYCANCEL | MB_HELP | MB_DEFBUTTON3: Help button is not allowed to be the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_RETRYCANCEL | MB_DEFBUTTON3: Message box only has two buttons, but button #3 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON4))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_RETRYCANCEL | MB_HELP | MB_DEFBUTTON4: Message box only has three buttons, but button #4 is the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_RETRYCANCEL | MB_DEFBUTTON4: Message box only has two buttons, but button #4 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON1))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,         // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDRETRY);  // _In_    const LONG                     defaultButtonId
        }

        Win32MessageBoxBuilderSetEscapeButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                IDCANCEL);  // _In_    const LONG                     escapeButtonId
    }
    else if (Win32FlagHas(type,       // _In_ const size_t value
                          MB_YESNO))  // _In_ const size_t flag
    {
        if (hasHelpButton)
        {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDYES,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Yes"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDNO,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&No"),  // struct Win32WStr labelWStr
                                             },  // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDHELP,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),  // struct Win32WStr labelWStr
                                             });
        }
        else {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDYES,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Yes"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDNO,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&No"),  // struct Win32WStr labelWStr
                                             });  // _In_    ...
        }

        if (Win32FlagHas(type,            // _In_ const size_t value,
                         MB_DEFBUTTON2))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDNO);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON3))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_YESNO | MB_HELP | MB_DEFBUTTON3: Help button is not allowed to be the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_YESNO | MB_DEFBUTTON3: Message box only has two buttons, but button #3 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON4))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_YESNO | MB_HELP | MB_DEFBUTTON4: Message box only has three buttons, but button #4 is the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_YESNO | MB_DEFBUTTON4: Message box only has two buttons, but button #4 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON1))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,       // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDYES);  // _In_    const LONG                     defaultButtonId
        }

        // Intentional: Do not set escape button.
    }
    else if (Win32FlagHas(type,             // _In_ const size_t value
                          MB_YESNOCANCEL))  // _In_ const size_t flag
    {
        if (hasHelpButton)
        {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDYES,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Yes"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDNO,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&No"),  // struct Win32WStr labelWStr
                                             },   // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),  // struct Win32WStr labelWStr
                                             },
                                             (struct Win32MessageBoxButton) {
                                                 IDHELP,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),  // struct Win32WStr labelWStr
                                             });
        }
        else {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             2,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDYES,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Yes"),  // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button,
                                             (struct Win32MessageBoxButton) {
                                                 IDNO,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&No"),  // struct Win32WStr labelWStr
                                             },   // _In_    ...
                                             (struct Win32MessageBoxButton) {
                                                 IDCANCEL,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Cancel"),  // struct Win32WStr labelWStr
                                             });
        }

        if (Win32FlagHas(type,            // _In_ const size_t value,
                         MB_DEFBUTTON2))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDNO);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON3))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDCANCEL);  // _In_    const LONG                     defaultButtonId
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON4))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_YESNOCANCEL | MB_HELP | MB_DEFBUTTON4: Help button is not allowed to be the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_YESNOCANCEL | MB_DEFBUTTON4: Message box only has three buttons, but button #4 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON1))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,       // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDYES);  // _In_    const LONG                     defaultButtonId
        }

        Win32MessageBoxBuilderSetEscapeButtonId(b,          // _Inout_ struct Win32MessageBoxBuilder *b
                                                IDCANCEL);  // _In_    const LONG                     escapeButtonId
    }
    else if (Win32FlagHas(type,                   // _In_ const size_t value
                          MB_OK))  // _In_ const size_t flag
    {
        if (hasHelpButton)
        {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             1,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDOK,                                      // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&OK"),     // struct Win32WStr labelWStr
                                             },  // _In_    struct Win32MessageBoxButton   button
                                             (struct Win32MessageBoxButton) {
                                                 IDHELP,                                   // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&Help"),  // struct Win32WStr labelWStr
                                             });
        }
        else {
            Win32MessageBoxBuilderSetButtons(b,              // _Inout_ struct Win32MessageBoxBuilder *b
                                             1,              // _In_    const size_t                   count
                                             (struct Win32MessageBoxButton) {
                                                 IDOK,                                      // LONG             id
                                                 WIN32_WSTR_FROM_CONST_LITERAL(L"&OK"),     // struct Win32WStr labelWStr
                                             });  // _In_    struct Win32MessageBoxButton   button
        }

        if (Win32FlagHas(type,            // _In_ const size_t value,
                         MB_DEFBUTTON2))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_OK | MB_HELP | MB_DEFBUTTON2: Help button is not allowed to be the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_OK | MB_DEFBUTTON2: Message box only has one button, but button #2 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON3))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_OK | MB_HELP | MB_DEFBUTTON3: Message box only has two buttons, but button #3 is the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_OK | MB_DEFBUTTON3: Message box only has one button, but button #3 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON4))  // _In_ const size_t flag);
        {
            if (hasHelpButton)
            {
                WIN32_LOGW(stderr, L"ERROR: MB_OK | MB_HELP | MB_DEFBUTTON4: Message box only has two buttons, but button #4 is the default");
            }
            else {
                WIN32_LOGW(stderr, L"ERROR: MB_OK | MB_DEFBUTTON4: Message box only has one button, but button #4 is the default");
            }
            abort();
        }
        else if (Win32FlagHas(type,            // _In_ const size_t value,
                              MB_DEFBUTTON1))  // _In_ const size_t flag);
        {
            Win32MessageBoxBuilderSetDefaultButtonId(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                                     IDOK);  // _In_    const LONG                     defaultButtonId
        }

        Win32MessageBoxBuilderSetEscapeButtonId(b,      // _Inout_ struct Win32MessageBoxBuilder *b
                                                IDOK);  // _In_    const LONG                     escapeButtonId
    }

    const HWND hWndMsgBox =
        Win32MessageBoxCreateWindow(
            nullableParentHWnd,  // _In_opt_ const HWND                           nullableParentHWnd
            b);                  // _In_     const struct Win32MessageBoxBuilder *b

    const LONG clickedButtonId =
        Win32MessageBoxShow(
            hWndMsgBox,                                  // _In_ const HWND                                    hWndMsgBox
            WIN32_MESSAGE_BOX_DESTORY_AFTER_CLOSE_YES);  // _In_ const enum EWin32MessageBoxDestroyAfterClose  destroyAfterClose

    return clickedButtonId;
}

