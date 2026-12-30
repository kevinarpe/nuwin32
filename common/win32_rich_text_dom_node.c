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

