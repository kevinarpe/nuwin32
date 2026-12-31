/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_RICH_TEXT
#define H_WIN32_COMMON_RICH_TEXT

#include "win32_wstr.h"
#include "win32_hash_map.h"
#include "win32_rich_text_dom_node_arr.h"

// Why do we "need" this HTML parser?
// We want to make a custom MessageBox that can have customised text, like a hyperlink.

// <html>Passport: Passport Helper
// <br>
// <br>GitHub: <a href="https://...">My Project here</a>
// <br>
// <br>Author: ...
// </html>

struct Win32RichTextError
{
    // Human-readable error message
    struct Win32WStr wstr;
    // Valid range: Zero to {@code wstr->len} (inclusive).
    // If end-of-input is unexpectedly encountered, this value will be {@code wstr->len}.
    size_t           charIndex;
    size_t           lineNum;
    size_t           columnNum;
};

extern const struct Win32RichTextError WIN32_RICH_TEXT_ERROR_EMPTY;  /* =
    {
        .wstr      = WIN32_WSTR_EMPTY,
        .charIndex = 0,
        .lineNum   = 0,
        .columnNum = 0,
    }; */

void
Win32RichTextErrorFreeDataOrAbort(_Inout_ struct Win32RichTextError *error);

struct Win32RichTextElementNode
{
    /** HTML tag, e.g., {@code "html", "br", "a"} */
    struct Win32WStr                tagWStr;
    // @Nullable
    struct Win32HashMap            *nullableAttrHashMap;
    // @EmptyContainerAllowed
    struct Win32RichTextDomNodeArr  childDomNodeArr;
};

void
Win32RichTextElementNodeFreeDataOrAbort(_Inout_ struct Win32RichTextElementNode *elementNode);

bool
Win32RichTextTryParseText(// @EmptyStringAllowed
                          _In_  const struct Win32WStr         *richTextWStr,
                          _Out_ struct Win32RichTextDomNodeArr *rootDomNodeArr,
                          _Out_ struct Win32RichTextError      *error);

/**
 * Translate an array of DOM nodes into a human-readable string.
 * This can be called directly from a debugger, e.g., GDB,
 * but will leak the returned memory.
 */
wchar_t *
Win32RichTextDebugToWCharArr(_In_ const struct Win32RichTextDomNodeArr *rootDomNodeArr);

#endif  // H_WIN32_COMMON_RICH_TEXT

