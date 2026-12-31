/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_shortcut_key.h"
#include "win32_assert.h"
#include "win32_wstr_split.h"
#include "win32_impl.h"
#include <stddef.h>
#include <wchar.h>

const struct Win32WStr WIN32_KM_SHIFT_ANY_WSTR   = WIN32_WSTR_FROM_CONST_LITERAL(L"Shift");
const struct Win32WStr WIN32_KM_SHIFT_LEFT_WSTR  = WIN32_WSTR_FROM_CONST_LITERAL(L"LShift");
const struct Win32WStr WIN32_KM_SHIFT_RIGHT_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(L"RShift");
const struct Win32WStr WIN32_KM_CTRL_ANY_WSTR    = WIN32_WSTR_FROM_CONST_LITERAL(L"Ctrl");
const struct Win32WStr WIN32_KM_CTRL_LEFT_WSTR   = WIN32_WSTR_FROM_CONST_LITERAL(L"LCtrl");
const struct Win32WStr WIN32_KM_CTRL_RIGHT_WSTR  = WIN32_WSTR_FROM_CONST_LITERAL(L"RCtrl");
const struct Win32WStr WIN32_KM_ALT_ANY_WSTR     = WIN32_WSTR_FROM_CONST_LITERAL(L"Alt");
const struct Win32WStr WIN32_KM_ALT_LEFT_WSTR    = WIN32_WSTR_FROM_CONST_LITERAL(L"LAlt");
const struct Win32WStr WIN32_KM_ALT_RIGHT_WSTR   = WIN32_WSTR_FROM_CONST_LITERAL(L"RAlt");
const struct Win32WStr WIN32_KM_WIN_ANY_WSTR     = WIN32_WSTR_FROM_CONST_LITERAL(L"Win");
const struct Win32WStr WIN32_KM_WIN_LEFT_WSTR    = WIN32_WSTR_FROM_CONST_LITERAL(L"LWin");
const struct Win32WStr WIN32_KM_WIN_RIGHT_WSTR   = WIN32_WSTR_FROM_CONST_LITERAL(L"RWin");

// Ref: https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
// extern
const struct Win32KeyModifier
WIN32_VIRTUAL_KEY_CODE_MAP[256] =
{
    [VK_SHIFT]    = { .keyModifierFlags = WIN32_KM_SHIFT_LEFT | WIN32_KM_SHIFT_RIGHT, .keyModifierWStr = WIN32_KM_SHIFT_ANY_WSTR },
    [VK_LSHIFT]   = { .keyModifierFlags = WIN32_KM_SHIFT_LEFT,                        .keyModifierWStr = WIN32_KM_SHIFT_LEFT_WSTR },
    [VK_RSHIFT]   = { .keyModifierFlags = WIN32_KM_SHIFT_RIGHT,                       .keyModifierWStr = WIN32_KM_SHIFT_RIGHT_WSTR },

    [VK_CONTROL]  = { .keyModifierFlags = WIN32_KM_CTRL_LEFT | WIN32_KM_CTRL_RIGHT,   .keyModifierWStr = WIN32_KM_CTRL_ANY_WSTR },
    [VK_LCONTROL] = { .keyModifierFlags = WIN32_KM_CTRL_LEFT,                         .keyModifierWStr = WIN32_KM_CTRL_LEFT_WSTR },
    [VK_RCONTROL] = { .keyModifierFlags = WIN32_KM_CTRL_RIGHT,                        .keyModifierWStr = WIN32_KM_CTRL_RIGHT_WSTR },

    // Alt
    [VK_MENU]     = { .keyModifierFlags = WIN32_KM_ALT_LEFT | WIN32_KM_ALT_RIGHT,     .keyModifierWStr = WIN32_KM_ALT_ANY_WSTR },
    [VK_LMENU]    = { .keyModifierFlags = WIN32_KM_ALT_LEFT,                          .keyModifierWStr = WIN32_KM_ALT_LEFT_WSTR },
    [VK_RMENU]    = { .keyModifierFlags = WIN32_KM_ALT_RIGHT,                         .keyModifierWStr = WIN32_KM_ALT_RIGHT_WSTR },

    // Note: VK_WIN does not exist!
    [VK_LWIN]     = { .keyModifierFlags = WIN32_KM_WIN_LEFT,                          .keyModifierWStr = WIN32_KM_WIN_LEFT_WSTR },
    [VK_RWIN]     = { .keyModifierFlags = WIN32_KM_WIN_RIGHT,                         .keyModifierWStr = WIN32_KM_WIN_RIGHT_WSTR },
};
/*
// extern
const enum EWin32KeyModifier
WIN32_VIRTUAL_KEY_CODE_TO_KEY_MODIFIER_ARR[256] =
{
    [VK_SHIFT]    = WIN32_KM_SHIFT_ANY,
    [VK_LSHIFT]   = WIN32_KM_SHIFT_LEFT,
    [VK_RSHIFT]   = WIN32_KM_SHIFT_RIGHT,

    [VK_CONTROL]  = WIN32_KM_CTRL_ANY,
    [VK_LCONTROL] = WIN32_KM_CTRL_LEFT,
    [VK_RCONTROL] = WIN32_KM_CTRL_RIGHT,

    // Alt
    [VK_MENU]     = WIN32_KM_ALT_ANY,
    [VK_LMENU]    = WIN32_KM_ALT_LEFT,
    [VK_RMENU]    = WIN32_KM_ALT_RIGHT,

    // Note: VK_WIN does not exist!
    [VK_LWIN]     = WIN32_KM_WIN_LEFT,
    [VK_RWIN]     = WIN32_KM_WIN_RIGHT,
};
*/
// extern
const struct Win32WStr
WIN32_VIRTUAL_KEY_CODE_TO_WSTR[256] =
{
    [VK_SHIFT]    = WIN32_KM_SHIFT_ANY_WSTR,
    [VK_LSHIFT]   = WIN32_KM_SHIFT_LEFT_WSTR,
    [VK_RSHIFT]   = WIN32_KM_SHIFT_RIGHT_WSTR,

    [VK_CONTROL]  = WIN32_KM_CTRL_ANY_WSTR,
    [VK_LCONTROL] = WIN32_KM_CTRL_LEFT_WSTR,
    [VK_RCONTROL] = WIN32_KM_CTRL_RIGHT_WSTR,

    // Alt
    [VK_MENU]     = WIN32_KM_ALT_ANY_WSTR,
    [VK_LMENU]    = WIN32_KM_ALT_LEFT_WSTR,
    [VK_RMENU]    = WIN32_KM_ALT_RIGHT_WSTR,

    // Note: VK_WIN does not exist!
    [VK_LWIN]     = WIN32_KM_WIN_LEFT_WSTR,
    [VK_RWIN]     = WIN32_KM_WIN_RIGHT_WSTR,
};

// extern
const struct Win32ShortcutKey WIN32_SHORTCUT_KEY_EMPTY =
    {
        .keyModifiersShift = 0,
        .keyModifiersCtrl  = 0,
        .keyModifiersAlt   = 0,
        .keyModifiersWin   = 0,
        .vkCode            = 0,
    };

void
Win32ShortcutKeyFreeDataOrAbort(__attribute__((unused))
                                _In_ struct Win32ShortcutKey *key)
{
    // Intentional: Do nothing
}

struct KeyMod
{
    struct Win32KeyModifier mod;
    size_t offset;
};

const struct KeyMod KEY_MOD_ARR[] =
{
    // Ref(offsetof): https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/offsetof-macro?view=msvc-170
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_SHIFT],    .offset = offsetof(struct Win32ShortcutKey, keyModifiersShift) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_LSHIFT],   .offset = offsetof(struct Win32ShortcutKey, keyModifiersShift) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_RSHIFT],   .offset = offsetof(struct Win32ShortcutKey, keyModifiersShift) },

    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_CONTROL],  .offset = offsetof(struct Win32ShortcutKey, keyModifiersCtrl) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_LCONTROL], .offset = offsetof(struct Win32ShortcutKey, keyModifiersCtrl) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_RCONTROL], .offset = offsetof(struct Win32ShortcutKey, keyModifiersCtrl) },

    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_MENU],     .offset = offsetof(struct Win32ShortcutKey, keyModifiersAlt) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_LMENU],    .offset = offsetof(struct Win32ShortcutKey, keyModifiersAlt) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_RMENU],    .offset = offsetof(struct Win32ShortcutKey, keyModifiersAlt) },

    // Note: VK_WIN does not exist!
    { .mod = { .keyModifierFlags = WIN32_KM_WIN_LEFT | WIN32_KM_WIN_RIGHT, .keyModifierWStr = WIN32_KM_WIN_ANY_WSTR },
                                                      .offset = offsetof(struct Win32ShortcutKey, keyModifiersWin) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_LWIN],     .offset = offsetof(struct Win32ShortcutKey, keyModifiersWin) },
    { .mod = WIN32_VIRTUAL_KEY_CODE_MAP[VK_RWIN],     .offset = offsetof(struct Win32ShortcutKey, keyModifiersWin) },
};

static bool
StaticShortcutKeyTryParseModifier(_In_    const size_t             tokenIndex,
                                  // @EmptyStringAllowed
                                  _In_    const struct Win32WStr  *tokenWStr,        // Ex: L"LShift"
                                  _In_    const struct Win32WStr  *shortcutKeyWStr,  // Ex: L"LCtrl+LShift+LAlt+0x70"
                                  _Inout_ struct Win32ShortcutKey *shortcutKey,
                                  _Out_   struct Win32WStr        *errorWStr)
{
    Win32WStrAssertValid(tokenWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != shortcutKeyWStr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != shortcutKey);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != errorWStr);  // _In_ const bool assertResult

    if (0 == tokenWStr->len)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse shortcut key [%ls]: Token #%zu[%ls] is empty",
                         shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr);  // _In_    ...
        return false;
    }

    // Step 1: Try to parse 'tokenWStr' as a modifier, e.g., Shift, LAlt, etc.
    const size_t len = WIN32_ARRAY_SIZE(KEY_MOD_ARR);
    for (size_t i = 0; i < len; ++i)
    {
        const struct KeyMod keyMod = KEY_MOD_ARR[i];

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/stricmp-wcsicmp-mbsicmp-stricmp-l-wcsicmp-l-mbsicmp-l?view=msvc-170
        // Intentional: Case-insensitive wide C-string comparison
        if (0 == _wcsicmp(keyMod.mod.keyModifierWStr.arr,  // const wchar_t *string1
                          tokenWStr->arr))                 // const wchar_t *string2
        {
            // Any one or: struct Win32ShortcutKey.keyModifiersShift/Ctrl/Alt/Win
            enum EWin32KeyModifierFlag *km = (enum EWin32KeyModifierFlag *) (((char *) shortcutKey) + keyMod.offset);

            // If not equal to zero, then the current modifier has already been parsed, e.g., Alt+Alt+..., then reject.
            if (0 != *km)
            {
                Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                             // _In_    const wchar_t    *format
                                 L"Failed to parse shortcut key [%ls]: Token #%zu[%ls]: Duplicate modifiers are not allowed, e.g., LShift+RShift+0x50",
                                 shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr);  // _In_    ...
                return false;
            }

            *km = keyMod.mod.keyModifierFlags;
            return true;
        }
    }

    if (1 == tokenWStr->len)
    {
        const wchar_t c  = tokenWStr->arr[0];
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/toupper-toupper-towupper-toupper-l-towupper-l?view=msvc-170
        const wchar_t cu = towupper(c);  // wint_t c

        if ((cu >= L'0' && cu <= L'9') || (cu >= L'A' && cu <= L'Z'))
        {
            if (0 != shortcutKey->vkCode)
            {
                Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                             // _In_    const wchar_t    *format
                                 L"Failed to parse shortcut key [%ls]: Token #%zu[%ls]: Multiple non-modifier keys are not allowed",
                                 shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr);  // _In_    ...
                return false;
            }

            shortcutKey->vkCode = cu;
            return true;
        }

        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse shortcut key [%ls]: Token #%zu[%ls]: Unknown value or format: Supported single chars: 0-9, A-Z, a-z",
                         shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr);  // _In_    ...
        return false;
    }

    if (false == (tokenWStr->len > 2
                  && L'0' == tokenWStr->arr[0]
                  && (L'x' == tokenWStr->arr[1] || L'X' == tokenWStr->arr[1])))
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse shortcut key [%ls]: Token #%zu[%ls]: Unknown value or format",
                         shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr);  // _In_    ...
        return false;
    }

    // Step 2: Try to parse 'tokenWStr' as a Win32 virtual keycode, e.g., "0x50" -> (signed int) 0x50.
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/sscanf-sscanf-l-swscanf-swscanf-l?view=msvc-170
    const int fieldCount = 1;
    // Intentional: Virtual key code has type DWORD which is an unsigned integer value.
    DWORD vkCode = 0;
    // Note: Prefixes '0x' and '0X' are automatically ignored.  Also, hex chars may be upper or lowercase.
    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/sscanf-sscanf-l-swscanf-swscanf-l?view=msvc-170
    // "Return Value: Each of these functions returns the number of fields successfully converted and assigned"
    if (fieldCount != swscanf(tokenWStr->arr,  // const wchar_t *buffer
                              L"%x",           // const wchar_t *format
                              &vkCode))        // ...
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse shortcut key [%ls]: Token #%zu[%ls]: Failed to parse token as virtual key code: Expected hexidecimal integer, e.g., 0x50",
                         shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr);  // _In_    ...
        return false;
    }

    // Ref: https://docs.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
    if (vkCode < 0x01 || vkCode > 0xFE)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse shortcut key [%ls]: Token #%zu[%ls]: Invalid virtual key code: 0x%X: Min: 0x01, Max: 0xFE",
                         shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr, vkCode);  // _In_    ...
        return false;
    }

    if (0 != shortcutKey->vkCode)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse shortcut key [%ls]: Token #%zu[%ls]: Multiple non-modifier keys are not allowed",
                         shortcutKeyWStr->arr, 1 + tokenIndex, tokenWStr->arr);  // _In_    ...
        return false;
    }

    shortcutKey->vkCode = vkCode;
    return true;
}

bool
Win32ShortcutKeyTryParseWStr(_In_  const struct Win32WStr  *shortcutKeyWStr,
                             _Out_ struct Win32ShortcutKey *shortcutKey,
                             _Out_ struct Win32WStr        *errorWStr)
{
    Win32WStrAssertValid(shortcutKeyWStr);  // _In_ const struct Win32WStr *wstr
    Win32WStrAssertValid(errorWStr);  // _In_ const struct Win32WStr *wstr

    if (0 == shortcutKeyWStr->len)
    {
        Win32WStrSprintf(errorWStr,                                    // _Inout_ struct Win32WStr *destWStr
                         L"Failed to parse empty shortcut key [%ls]",  // _In_    const wchar_t    *format
                         shortcutKeyWStr->arr);                        // _In_    ...
        return false;
    }

    const struct Win32WStr delimWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"+");

    const struct Win32WStrSplitOptions splitOptions = {
        .minTokenCount           = WIN32_WSTR_SPLIT_MIN_TOKEN_COUNT,
        .maxTokenCount           = WIN32_WSTR_SPLIT_UNLIMITED_MAX_TOKEN_COUNT,
        .nullableWStrConsumeFunc = &Win32WStrTrimSpace,
        .discardEmptyTokens      = false,
    };

    // Ex: "0x50" -> ["0x50"]
    // Ex: "Ctrl+Shift+Alt+0x50" -> ["Ctrl", "Shift", "Alt", "0x50"]
    // Ex: "Ctrl + Shift + Alt + 0x50" -> ["Ctrl", "Shift", "Alt", "0x50"]
    // Ex: "0x50+Ctrl+Shift+Alt" -> ["Ctrl", "Shift", "Alt", "0x50"]
    struct Win32WStrArr tokenWStrArr = WIN32_WSTR_ARR_EMPTY;
    if (false == Win32WStrSplitTry(shortcutKeyWStr,  // _In_    const struct Win32WStr             *wstrText
                                   &delimWStr,       // _In_    const struct Win32WStr             *wstrDelim
                                   &splitOptions,    // _In_    const struct Win32WStrSplitOptions *options
                                   &tokenWStrArr,    // _Inout_ struct Win32WStrArr                *tokenWStrArr
                                   errorWStr))       // _Out_   struct Win32WStr                   *errorWStr
    {
        return false;
    }

    // Return value
    struct Win32ShortcutKey shortcutKey2 = WIN32_SHORTCUT_KEY_EMPTY;

    for (size_t i = 0; i < tokenWStrArr.len; ++i)
    {
        // Ex: "LCtrl"
        // @EmptyStringAllowed
        const struct Win32WStr *tokenWStr = tokenWStrArr.arr + i;
        if (false == StaticShortcutKeyTryParseModifier(i,                // _In_   const size_t             tokenIndex
                                                       tokenWStr,        // _In_   const struct WStr       *tokenWStr
                                                       shortcutKeyWStr,  // _In_   const struct WStr       *shortcutKeyWStr
                                                       &shortcutKey2,    // _Inout struct Win32ShortcutKey *shortcutKey
                                                       errorWStr))       // _Out_  struct WStr             *errorWStr
        {
            return false;
        }
    }

    Win32WStrArrFreeDataOrAbort(&tokenWStrArr);  // _Inout_ struct Win32WStrArr *wstrArr

    if (0 == shortcutKey2.keyModifiersShift
        && 0 == shortcutKey2.keyModifiersCtrl
        && 0 == shortcutKey2.keyModifiersAlt
        && 0 == shortcutKey2.keyModifiersWin
        && 0 == shortcutKey2.vkCode)
    {
        Win32WStrSprintf(errorWStr,              // _Inout_ struct Win32WStr *destWStr
                                                 // _In_    const wchar_t    *format
                         L"Failed to parse shortcut key [%ls]: Found zero modifier keys and missing single non-modifier key",
                         shortcutKeyWStr->arr);  // _In_    ...
        return false;
    }

    *shortcutKey = shortcutKey2;
    return true;
}

