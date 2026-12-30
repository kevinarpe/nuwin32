#include "win32_shortcut_key.h"
#include "win32_assert.h"
#include "test_assert.inc"
#include <stdio.h>

static void
TestWin32ShortcutKeyTryParseWStr()
{
    puts("TestWin32ShortcutKeyTryParseWStr");

    struct Win32ShortcutKey shortcutKey = WIN32_SHORTCUT_KEY_EMPTY;
    struct Win32WStr        errorWStr   = WIN32_WSTR_EMPTY;

    assert(true ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"Shift+Ctrl+Alt+P"),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                         // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                         // _Out_ struct Win32WStr        *errorWStr

    assert(shortcutKey.keyModifiersShift == (WIN32_KM_SHIFT_LEFT | WIN32_KM_SHIFT_RIGHT));
    assert(shortcutKey.keyModifiersCtrl == (WIN32_KM_CTRL_LEFT | WIN32_KM_CTRL_RIGHT));
    assert(shortcutKey.keyModifiersAlt == (WIN32_KM_ALT_LEFT | WIN32_KM_ALT_RIGHT));
    assert(shortcutKey.keyModifiersWin == 0);
    assert(shortcutKey.vkCode == 'P');

    assert(true ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"sHIFT+cTRL+aLT+p"),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                         // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                         // _Out_ struct Win32WStr        *errorWStr

    assert(shortcutKey.keyModifiersShift == (WIN32_KM_SHIFT_LEFT | WIN32_KM_SHIFT_RIGHT));
    assert(shortcutKey.keyModifiersCtrl == (WIN32_KM_CTRL_LEFT | WIN32_KM_CTRL_RIGHT));
    assert(shortcutKey.keyModifiersAlt == (WIN32_KM_ALT_LEFT | WIN32_KM_ALT_RIGHT));
    assert(shortcutKey.keyModifiersWin == 0);
    assert(shortcutKey.vkCode == 'P');

    assert(true ==
        Win32ShortcutKeyTryParseWStr(               // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &WIN32_WSTR_FROM_CONST_LITERAL(L"  LShift  +  LCtrl  +  LAlt  +  Q  +  LWin  "),
                                     &shortcutKey,  // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));  // _Out_ struct Win32WStr        *errorWStr

    assert(shortcutKey.keyModifiersShift == WIN32_KM_SHIFT_LEFT);
    assert(shortcutKey.keyModifiersCtrl == WIN32_KM_CTRL_LEFT);
    assert(shortcutKey.keyModifiersAlt == WIN32_KM_ALT_LEFT);
    assert(shortcutKey.keyModifiersWin == WIN32_KM_WIN_LEFT);
    assert(shortcutKey.vkCode == 'Q');

    assert(true ==
        Win32ShortcutKeyTryParseWStr(               // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &WIN32_WSTR_FROM_CONST_LITERAL(L"  RShift  +  RCtrl  +  0x50  +  Win  "),
                                     &shortcutKey,  // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));  // _Out_ struct Win32WStr        *errorWStr

    assert(shortcutKey.keyModifiersShift == WIN32_KM_SHIFT_RIGHT);
    assert(shortcutKey.keyModifiersCtrl == WIN32_KM_CTRL_RIGHT);
    assert(shortcutKey.keyModifiersAlt == 0);
    assert(shortcutKey.keyModifiersWin == (WIN32_KM_WIN_LEFT | WIN32_KM_WIN_RIGHT));
    assert(shortcutKey.vkCode == 'P');

    assert(true ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"  C  "),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                       // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                       // _Out_ struct Win32WStr        *errorWStr

    assert(shortcutKey.keyModifiersShift == 0);
    assert(shortcutKey.keyModifiersCtrl == 0);
    assert(shortcutKey.keyModifiersAlt == 0);
    assert(shortcutKey.keyModifiersWin == 0);
    assert(shortcutKey.vkCode == 'C');

    assert(false ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"  "),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                       // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                       // _Out_ struct Win32WStr        *errorWStr
    assert(false ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L""),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                       // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                       // _Out_ struct Win32WStr        *errorWStr
    assert(false ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"  XYZ  "),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                       // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                       // _Out_ struct Win32WStr        *errorWStr
    assert(false ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"LShift+RShift"),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                       // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                       // _Out_ struct Win32WStr        *errorWStr
    assert(false ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"LShift+RShift"),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                       // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                       // _Out_ struct Win32WStr        *errorWStr
    assert(false ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"Shift+Ctrl+Alt+P+P"),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                         // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                         // _Out_ struct Win32WStr        *errorWStr
    assert(false ==
        Win32ShortcutKeyTryParseWStr(&WIN32_WSTR_FROM_CONST_LITERAL(L"Shift+Ctrl+Alt+P+0x51"),  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                     &shortcutKey,                                         // _Out_ struct Win32ShortcutKey *shortcutKey
                                     &errorWStr));                                         // _Out_ struct Win32WStr        *errorWStr
}

// Ref: https://stackoverflow.com/a/13872211/257299
// Ref: https://docs.microsoft.com/en-us/windows/win32/learnwin32/winmain--the-application-entry-point
int WINAPI
wWinMain(__attribute__((unused)) HINSTANCE hInstance,      // The operating system uses this value to identify the executable (EXE) when it is loaded in memory.
         __attribute__((unused)) HINSTANCE hPrevInstance,  // ... has no meaning. It was used in 16-bit Windows, but is now always zero.
         __attribute__((unused)) PWSTR     lpCmdLine,      // ... contains the command-line arguments as a Unicode string.
         __attribute__((unused)) int       nCmdShow)       // ... is a flag that says whether the main application window will be minimized, maximized, or shown normally.
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/set-error-mode?view=msvc-170
    _set_error_mode(_OUT_TO_STDERR);  // assert to STDERR

    TestWin32ShortcutKeyTryParseWStr();

    return 0;
}

