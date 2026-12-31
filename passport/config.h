/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Passport.
 * NuWin32/Passport is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_PASSPORT_CONFIG
#define H_PASSPORT_CONFIG

#include "win32_wstr.h"
#include "win32_shortcut_key_arr.h"
#include "config_entry_arr.h"

/*
{
    # One or more shortcut keys
    "shortcut_keys": [ "Ctrl+Shift+Alt+P", "Ctrl+Shift+Alt+Q", ... ],

    "entries": [
        {
            "username": "username",
            "password": "password",
            "comment":  "comment"
        },
        {
            "username": "username2",
            "password": "password2",
            "comment":  "comment2"
        },
        ...
    ]
}
*/

/*
LAST: 2024-11-26
1) Write the struct dyn arr library (macros + functions).
2) Write/test JSON parser
3) Remember that config can be edited at runtime using notepad.exe!
   Use a background thread that waits for notepad.exe to exit.
   Then send WM_APP+x message to our window for "instant" reload.
*/

struct Config
{
    struct Win32ShortcutKeyArr shortcutKeyArr;
    struct ConfigEntryArr      configEntryArr;
};

extern const struct Config CONFIG_EMPTY;  /* =
    {
        .shortcutKeyArr = WIN32_SHORTCUT_KEY_ARR_EMPTY,
        .configEntryArr = CONFIG_ENTRY_ARR_EMPTY,
    }; */

void
ConfigFreeDataOrAbort(_Inout_ struct Config *config);

bool
ConfigTryParseFile(_In_  const struct Win32WStr *filePathWStr,
                   _Out_ struct Config          *config,
                   _Out_ struct Win32WStr       *errorWStr);

void
ConfigParseFileOrAbort(_In_  const struct Win32WStr *filePathWStr,
                       _Out_ struct Config          *config);

#endif  // #ifndef H_PASSPORT_CONFIG

