#include "win32_html_dom_node.h"
#include "win32_assert.h"
#include "win32_html.h"

void
Win32HtmlDomNodeFreeDataOrAbort(_Inout_ struct Win32HtmlDomNode *domNode)
{
    WIN32_ASSERT(NULL != domNode);  // _In_ const bool assertResult

    if (WIN32_HTML_DOM_NODE_TYPE_ELEMENT_NODE == domNode->type)
    {
        struct Win32HtmlElementNode *elementNode = domNode->value;
        Win32HtmlElementNodeFreeDataOrAbort(elementNode);  // _Inout_ struct Win32HtmlElementNode *elementNode
    }
    else if (WIN32_HTML_DOM_NODE_TYPE_TEXT_NODE == domNode->type)
    {
        struct Win32WStr *wstr = domNode->value;
        Win32WStrFreeOrAbort(&wstr);  // _Inout_ struct Win32WStr **wstr
    }
}

