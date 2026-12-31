/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Passport.
 * NuWin32/Passport is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_PASSPORT_CONFIG_ENTRY
#define H_PASSPORT_CONFIG_ENTRY

#include "win32_wstr.h"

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

struct ConfigEntry
{
    struct Win32WStr usernameWStr;
    struct Win32WStr passwordWStr;
    struct Win32WStr commentWStr;
};

extern const struct ConfigEntry CONFIG_ENTRY_EMPTY;  /* =
    {
        .usernameWStr = WIN32_WSTR_FROM_CONST_LITERAL(L""),
        .passwordWStr = WIN32_WSTR_FROM_CONST_LITERAL(L""),
        .commentWStr  = WIN32_WSTR_FROM_CONST_LITERAL(L""),
    }; */

void
ConfigEntryFreeDataOrAbort(_In_ struct ConfigEntry *ce);

#endif  // H_PASSPORT_CONFIG_ENTRY

