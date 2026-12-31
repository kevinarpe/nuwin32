/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WIN32_HTML_DOM_NODE_ARR
#define H_WIN32_COMMON_WIN32_HTML_DOM_NODE_ARR

// Ex: struct Win32HtmlDomNode         = struct Win32WStr
// Ex: Win32HtmlDomNode         = Win32WStr
// Ex: WIN32_HTML_DOM_NODE        = WIN32_WSTR
// Ex: win32_html_dom_node.h      = win32_wstr.h
// Ex: ${include(arr(type))} = win32_wstr_arr.h
// Ex: Win32HtmlDomNodeFreeDataOrAbort    = Win32WStrFreeData

// Ex: struct Win32HtmlDomNode         = struct Win32WStr *
// Ex: Win32HtmlDomNode         = Win32WStrPtr
// Ex: WIN32_HTML_DOM_NODE        = WIN32_WSTR_PTR
// Ex: win32_html_dom_node.h      = win32_wstr.h
// Ex: ${include(arr(type))} = win32_wstr_ptr_arr.h
// Ex: Win32HtmlDomNodeFreeDataOrAbort    = Win32WStrPtrFreeData

#include "win32_html_dom_node.h"

struct Win32HtmlDomNodeArr
{
    /**
     * When {@code len} is zero, this field is {@code NULL}.
     */
    // @Nullable @EmptyStringAllowed
    struct Win32HtmlDomNode *arr;

    /**
     * Number of elements in {@link #arr}.
     * Always less than or equal to {@link #capacity}.
     */
    size_t len;

    /**
     * Maximum number of elements that can be stored in {@link #arr}.
     * Always greater than or equal to {@link #len}.
     */
    size_t capacity;
};

extern const struct Win32HtmlDomNodeArr WIN32_HTML_DOM_NODE_ARR_EMPTY;  /* =
    {
        .arr      = NULL,
        .len      = 0,
        .capacity = 0,
    }; */

void
Win32HtmlDomNodeArrAssertValid(// @EmptyContainerAllowed
    _In_ const struct Win32HtmlDomNodeArr *arr);

/**
 * @param arr
 *        if necessary, free {@code arr->arr}, then set to {@link #WIN32_HTML_DOM_NODE_ARR_EMPTY()}
 */
void
Win32HtmlDomNodeArrFreeDataOrAbort(
    // @EmptyContainerAllowed
    _Inout_ struct Win32HtmlDomNodeArr *arr);

/**
 * Ensure sufficient capacity (alloc, copy, free {@code arr->code}), then append one element.
 *
 * @param arr
 *        array to modify
 *
 * @param value
 *        element to add
 */
void
Win32HtmlDomNodeArrAppend(// @EmptyContainerAllowed
    _Inout_ struct Win32HtmlDomNodeArr *arr,
    _In_    /*const*/ struct Win32HtmlDomNode     *value);

#endif  // H_WIN32_COMMON_WIN32_HTML_DOM_NODE_ARR

