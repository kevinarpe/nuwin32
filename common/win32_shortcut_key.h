/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_SHORTCUT_KEY
#define H_WIN32_COMMON_SHORTCUT_KEY

#include "win32_wstr.h"

// Captain Obvious says: These are all bitwise flags (power of two).
enum EWin32KeyModifierFlag
{
    WIN32_KM_SHIFT_LEFT  = 1,
    WIN32_KM_SHIFT_RIGHT = 2,

    WIN32_KM_CTRL_LEFT   = 4,
    WIN32_KM_CTRL_RIGHT  = 8,

    WIN32_KM_ALT_LEFT    = 16,
    WIN32_KM_ALT_RIGHT   = 32,

    WIN32_KM_WIN_LEFT    = 64,
    WIN32_KM_WIN_RIGHT   = 128,
};

extern const struct Win32WStr WIN32_KM_SHIFT_ANY_WSTR  ;  // = WIN32_WSTR_FROM_LITERAL(L"Shift");
extern const struct Win32WStr WIN32_KM_SHIFT_LEFT_WSTR ;  // = WIN32_WSTR_FROM_LITERAL(L"LShift");
extern const struct Win32WStr WIN32_KM_SHIFT_RIGHT_WSTR;  // = WIN32_WSTR_FROM_LITERAL(L"RShift");
extern const struct Win32WStr WIN32_KM_CTRL_ANY_WSTR   ;  // = WIN32_WSTR_FROM_LITERAL(L"Ctrl");
extern const struct Win32WStr WIN32_KM_CTRL_LEFT_WSTR  ;  // = WIN32_WSTR_FROM_LITERAL(L"LCtrl");
extern const struct Win32WStr WIN32_KM_CTRL_RIGHT_WSTR ;  // = WIN32_WSTR_FROM_LITERAL(L"RCtrl");
extern const struct Win32WStr WIN32_KM_ALT_ANY_WSTR    ;  // = WIN32_WSTR_FROM_LITERAL(L"Alt");
extern const struct Win32WStr WIN32_KM_ALT_LEFT_WSTR   ;  // = WIN32_WSTR_FROM_LITERAL(L"LAlt");
extern const struct Win32WStr WIN32_KM_ALT_RIGHT_WSTR  ;  // = WIN32_WSTR_FROM_LITERAL(L"RAlt");
extern const struct Win32WStr WIN32_KM_WIN_ANY_WSTR    ;  // = WIN32_WSTR_FROM_LITERAL(L"Win");
extern const struct Win32WStr WIN32_KM_WIN_LEFT_WSTR   ;  // = WIN32_WSTR_FROM_LITERAL(L"LWin");
extern const struct Win32WStr WIN32_KM_WIN_RIGHT_WSTR  ;  // = WIN32_WSTR_FROM_LITERAL(L"RWin");

struct Win32KeyModifier
{
    enum EWin32KeyModifierFlag keyModifierFlags;
    struct Win32WStr           keyModifierWStr;
};

// Ref: https://learn.microsoft.com/en-us/windows/win32/inputdev/virtual-key-codes
// Win32 virtual key code -> struct w/ enum EWin32KeyModifierFlag + wide C-string
extern const struct Win32KeyModifier WIN32_VIRTUAL_KEY_CODE_MAP[256];      // = { [VK_SHIFT] = ... }

// Win32 virtual key code -> enum EWin32KeyModifierFlag
//extern const enum EWin32KeyModifier  WIN32_VIRTUAL_KEY_CODE_TO_KEY_MODIFIER_ARR[256];  // = { [VK_LSHIFT] = WIN32_KM_SHIFT_LEFT, ... }

// Win32 virtual key code -> wide C-string
extern const struct Win32WStr        WIN32_VIRTUAL_KEY_CODE_TO_WSTR[256];  // = { [VK_LSHIFT] = WIN32_KM_SHIFT_LEFT_WSTR, ... }

/**
 * @see WIN32_SHORTCUT_KEY_EMPTY
 */
struct Win32ShortcutKey
{
//    enum EWin32KeyModifierFlag keyModifiers;
    enum EWin32KeyModifierFlag keyModifiersShift;
    enum EWin32KeyModifierFlag keyModifiersCtrl;
    enum EWin32KeyModifierFlag keyModifiersAlt;
    enum EWin32KeyModifierFlag keyModifiersWin;
    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-kbdllhookstruct
    // See: KBDLLHOOKSTRUCT->vkCode
    DWORD                      vkCode;
};

extern const struct Win32ShortcutKey WIN32_SHORTCUT_KEY_EMPTY;  /* =
    {
        keyModifiersShift = 0,
        keyModifiersCtrl  = 0,
        keyModifiersAlt   = 0,
        keyModifiersWin   = 0,
        vkCode            = 0,
    }; */

/**
 * This is a dummy function required by the Win32ShortcutKeyArr API.
 * There is no data members allocated on the heap.  Thus, there is not 'data' memory to free!
 */
void
Win32ShortcutKeyFreeDataOrAbort(_In_ struct Win32ShortcutKey *key);

/**
 * Parses a C wide-string that represents an accelerator key combination.
 * This is normally one or more modifiers (ctrl/shift/alt/win) and a single non-modifier key, e.g. 0-9 or A-Z.
 * The single non-modifier key is not case sensitive, e.g., P or p.
 * It also may be specified as a hex code, e.g., P -> 0x50 or 0X50.
 *
 * @param shortcutKeyWStr
 *        Ex: L"LCtrl+LShift+LAlt+P"    -- 3x modifiers (left control, left shift, left alt) and letter P
 *        Ex: L"Ctrl+Shift+Alt+P"       -- 3x modifiers (left-or-right control, left-or-right shift, left-or-right alt) and letter P
 *        Ex: L"LCtrl+LShift+LAlt+0x50" -- 3x modifiers (left control, left shift, left alt) and letter P
 *        Ex: L"Ctrl+Shift+Alt+0x50"    -- 3x modifiers (left-or-right control, left-or-right shift, left-or-right alt) and letter P
 *        The following single char keys are supported: 0-9, A-Z, a-z.  Other keys must be specified 
 *        Whitespace before and after tokens is ignored.
 *
 * @param shortcutKey
 *        only set if return result is {@code true}
 *        Ex: (struct ShortcutKey) { .keyModifiersShift = KM_SHIFT_LEFT | KM_SHIFT_RIGHT,
 *                                   .keyModifiersCtrl  = KM_CTRL_LEFT,
 *                                   .keyModifiersAlt   = KM_ALT_LEFT,
 *                                   .keyModifiersWin   = 0,
 *                                   .vkCode            = 0x50 }
 *
 * @param errorWStr
 *        free before use; result is always heap-allocated.  Only set if return result is {@code false}.
 *        Ex: L"Failed to parse shortcut key [Ctrl+Shift+Alt+0x70]: Shortcut key modifier [Shift] is not supported: Please use [LShift] or [RShift]"
 *
 * @return {@code true} on success, else {@code false} on failure and {@code errorWStr} is set.
 *         The following shortcut keys are valid:
 *         (a) one or more modifier keys without a single non-modifier key.
 *         (b) zero        modifier keys with    a single non-modifier key.
 *         (c) one or more modifier keys with    a single non-modifier key.
 *         An empty shortcut key is not valid -- zero modifier keys without a single non-modifier key.
 */
// TODO: How to handle result when there are zero modifiers!?  That is probably a mistake.
bool
Win32ShortcutKeyTryParseWStr(_In_  const struct Win32WStr  *shortcutKeyWStr,
                             _Out_ struct Win32ShortcutKey *shortcutKey,
                             _Out_ struct Win32WStr        *errorWStr);

#endif  // H_WIN32_COMMON_SHORTCUT_KEY

