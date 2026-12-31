/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_HTML_DOM_NODE
#define H_WIN32_COMMON_HTML_DOM_NODE

#include "win32.h"

enum Win32HtmlDomNodeType
{
    /* {@code #value} has type */
    /** {@code struct Win32HtmlDomNode -> value} will point to an instance of {@code struct Win32HtmlElementNode} */
    WIN32_HTML_DOM_NODE_TYPE_ELEMENT_NODE = 1,
    /** {@code struct Win32HtmlDomNode -> value} will point to an instance of {@code struct Win32WStr} */
    WIN32_HTML_DOM_NODE_TYPE_TEXT_NODE,
};

struct Win32HtmlDomNode
{
    enum Win32HtmlDomNodeType  type;
    void                      *value;
};

void
Win32HtmlDomNodeFreeDataOrAbort(_Inout_ struct Win32HtmlDomNode *domNode);

#endif  // H_WIN32_COMMON_HTML_DOM_NODE

