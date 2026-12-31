/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_assert.h"
#include "win32_rich_text.h"

void
Win32RichTextDomNodeFreeDataOrAbort(_Inout_ struct Win32RichTextDomNode *domNode)
{
    WIN32_ASSERT(NULL != domNode);  // _In_ const bool assertResult

    if (WIN32_RICH_TEXT_DOM_NODE_TYPE_ELEMENT_NODE == domNode->type)
    {
        struct Win32RichTextElementNode *elementNode = domNode->value;
        Win32RichTextElementNodeFreeDataOrAbort(elementNode);  // _Inout_ struct Win32RichTextElementNode *elementNode
    }
    else if (WIN32_RICH_TEXT_DOM_NODE_TYPE_TEXT_NODE == domNode->type)
    {
        struct Win32WStr *wstr = domNode->value;
        Win32WStrFreeOrAbort(&wstr);  // _Inout_ struct Win32WStr **wstr
    }
}

