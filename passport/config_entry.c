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

