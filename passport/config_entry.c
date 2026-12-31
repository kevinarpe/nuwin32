/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Passport.
 * NuWin32/Passport is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "config_entry.h"
#include "win32_assert.h"

// extern
const struct ConfigEntry CONFIG_ENTRY_EMPTY =
    {
        .usernameWStr = WIN32_WSTR_FROM_CONST_LITERAL(L""),
        .passwordWStr = WIN32_WSTR_FROM_CONST_LITERAL(L""),
        .commentWStr  = WIN32_WSTR_FROM_CONST_LITERAL(L""),
    };

void
ConfigEntryFreeDataOrAbort(_In_ struct ConfigEntry *ce)
{
    WIN32_ASSERT(NULL != ce);

    Win32WStrFreeDataOrAbort(&ce->usernameWStr);  // struct Win32WStr *wstr
    Win32WStrFreeDataOrAbort(&ce->passwordWStr);  // struct Win32WStr *wstr
    Win32WStrFreeDataOrAbort(&ce->commentWStr);  // struct Win32WStr *wstr
}

