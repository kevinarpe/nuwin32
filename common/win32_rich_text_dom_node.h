/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_RICH_TEXT_DOM_NODE
#define H_WIN32_COMMON_RICH_TEXT_DOM_NODE

#include "win32.h"

enum Win32RichTextDomNodeType
{
    /* {@code #value} has type */
    /** {@code struct Win32RichTextDomNode -> value} will point to an instance of {@code struct Win32RichTextElementNode} */
    WIN32_RICH_TEXT_DOM_NODE_TYPE_ELEMENT_NODE = 1,
    /** {@code struct Win32RichTextDomNode -> value} will point to an instance of {@code struct Win32WStr} */
    WIN32_RICH_TEXT_DOM_NODE_TYPE_TEXT_NODE,
};

struct Win32RichTextDomNode
{
    enum Win32RichTextDomNodeType  type;
    void                          *value;
};

void
Win32RichTextDomNodeFreeDataOrAbort(_Inout_ struct Win32RichTextDomNode *domNode);

#endif  // H_WIN32_COMMON_RICH_TEXT_DOM_NODE

