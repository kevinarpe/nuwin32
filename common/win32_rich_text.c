/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_rich_text.h"
#include "win32_assert.h"
#include "win32_impl.h"
#include "win32_wstr_builder.h"
#include "win32_malloc.h"

// TODO: Should this be called win32_rich_text.c instead?
// Our inspiration: Qt6 Rich Text: https://doc.qt.io/qt-6/richtext-html-subset.html

// extern
const struct Win32RichTextError WIN32_RICH_TEXT_ERROR_EMPTY =
    {
        // Intentional: It is not possible to use extern const WIN32_WSTR_EMPTY here.
        // Why?  It is not possible to use *another* extern value when initialising this extern value.
        .wstr      = WIN32_WSTR_FROM_CONST_LITERAL(L""),
        .charIndex = 0,
        .lineNum   = 0,
        .columnNum = 0,
    };

void
Win32RichTextErrorFreeDataOrAbort(_Inout_ struct Win32RichTextError *error)
{
    WIN32_ASSERT(NULL != error);  // _In_ const bool assertResult

    Win32WStrFreeDataOrAbort(&error->wstr);  // const struct Win32WStr *wstr
}

void
Win32RichTextElementNodeFreeDataOrAbort(_Inout_ struct Win32RichTextElementNode *elementNode)
{
    WIN32_ASSERT(NULL != elementNode);  // _In_ const bool assertResult

    Win32WStrFreeDataOrAbort(&elementNode->tagWStr);  // const struct Win32WStr *wstr

    if (NULL != elementNode->nullableAttrHashMap)
    {
        Win32HashMapFreeOrAbort(&elementNode->nullableAttrHashMap);  // const struct Win32HashMap **map
    }

    Win32RichTextDomNodeArrFreeDataOrAbort(&elementNode->childDomNodeArr);  // _Inout_ struct Win32RichTextDomNodeArr *arr
}

struct Context
{
    // @EmptyStringAllowed
    const struct Win32WStr    *richTextWStr;
    struct Win32RichTextError *error;
    /** zero-based index into {@code richTextWStr->arr} */
    size_t                     charIndex;
    /** one-based line number */
    size_t                     lineNum;
    /** one-based column number for current line */
    size_t                     columnNum;
    /** use to build large strings, char by char */
    struct Win32WStrBuilder    wstrBuilder;
};

static void
StaticHandlePrevCharNewLine(_Inout_ struct Context *cx)
{
    if (cx->charIndex > 0)
    {
        const wchar_t c = cx->richTextWStr->arr[cx->charIndex - 1];
        if (L'\n' == c)
        {
            ++cx->lineNum;
            cx->columnNum = 1;
        }
    }
}

static void
StaticCharIndexInc(_Inout_ struct Context   *cx,
                   _In_    const signed int  delta)
{
    cx->charIndex += delta;
    cx->columnNum += delta;
}

static void
StaticSetError(_Inout_ struct Context *cx,
               // @EmptyStringAllowed
               _In_    const wchar_t  *format,
               _In_    ...)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != format);  // _In_ const bool assertResult
    WIN32_ASSERT(L'\0' != format[0]);  // _In_ const bool assertResult

    va_list ap;
    va_start(ap, format);

    Win32WStrSprintfV(&cx->error->wstr,  // _Inout_ struct WStr   *destWStr
                      format,            // _In_    const wchar_t *format
                      ap);               // _In_    va_list        ap
    va_end(ap);

    cx->error->charIndex = cx->charIndex;
    cx->error->lineNum   = cx->lineNum;
    cx->error->columnNum = cx->columnNum;
}

static void
StaticConsumeWhitespace(_Inout_ struct Context *cx)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult

    __attribute__((unused))
    const size_t index0 = cx->charIndex;

    for (;
         cx->charIndex < cx->richTextWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        StaticHandlePrevCharNewLine(cx);  // _Inout_ struct Context *cx

        const wchar_t c = cx->richTextWStr->arr[cx->charIndex];

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/isspace-iswspace-isspace-l-iswspace-l?view=msvc-170
        if (false == iswspace(c))  // wint_t c
        {
            break;
        }
    }
}

static const struct Win32RichTextDomNode STATIC_DOM_NODE_INVALID =
    {
        .type  = 0,     // invalid value
        .value = NULL,  // invalid value
    };

enum ElementNodePart
{
    ELM_1_TAG_OPEN = 1,
    ELM_2_OPT_ATTR_KEY,
    ELM_3_OPT_ATTR_EQUAL,
    ELM_4_OPT_ATTR_VALUE,
    ELM_5_TAG_CLOSE,
    ELM_6_OPT_CHILD_DOM_NODES,
};

static void *
StaticHashMapKeyCopy(_In_ const void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    const struct Win32WStr *srcWStr = keyOrValue;

    WIN32_ASSERTF(srcWStr->flags == (WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_HEAP_ALLOC)
                  || srcWStr == &WIN32_WSTR_EMPTY,                                               // _In_ const bool     assertResult
                                                                                                 // _In_ const wchar_t *format
                  L"srcWStr->flags:%d == (WIN32_WSTR_DATA_HEAP_ALLOC:%d | WIN32_WSTR_STRUCT_HEAP_ALLOC:%d) || srcWStr == &WIN32_WSTR_EMPTY",
                  srcWStr->flags, WIN32_WSTR_DATA_HEAP_ALLOC, WIN32_WSTR_STRUCT_HEAP_ALLOC);     // _In_ ...

    // Intentional: If both data and struct is heap allocated, then "steal" the pointer.
    // There is no need to copy (data and struct).
    return (void *) srcWStr;
}

static const struct Win32HashMapPutPolicyFunctor HASH_MAP_PUT_POLICY_FUNCTOR =
    {
        .policyFunc   = &Win32HashMapPutPolicyNewOnly,
        .nullableData = NULL,
    };

static const struct Win32WStr ALLOWED_SELF_CLOSE_TAG_WSTR_ARR[] = {
    WIN32_WSTR_FROM_CONST_LITERAL(L"br"),
};

static const struct Win32WStr ALLOWED_CLOSE_TAG_WSTR_ARR[] = {
    WIN32_WSTR_FROM_CONST_LITERAL(L"a"),
};

static const struct Win32WStr VOID_TAG_WSTR_ARR[] = {
    WIN32_WSTR_FROM_CONST_LITERAL(L"br"),
//    WIN32_WSTR_FROM_CONST_LITERAL(L"hr"),
};

static bool
StaticContainsTag(_In_ const struct Win32WStr *arr,
                  _In_ const size_t            arrLen,
                  _In_ const struct Win32WStr *tagWStr)
{
    for (size_t i = 0; i < arrLen; ++i)
    {
        const struct Win32WStr *wstr = arr + i;

        if (0 == Win32WStrCmpCaseInsensitive(wstr,      // _In_ const struct Win32WStr *wstr1
                                             tagWStr))  // _In_ const struct Win32WStr *wstr2
        {
            return true;
        }
    }
    return false;
}

static bool
StaticIsSelfCloseTagAllowed(_In_ const struct Win32WStr *tagWStr)
{
    const bool b = StaticContainsTag(ALLOWED_SELF_CLOSE_TAG_WSTR_ARR,                    // _In_ const struct Win32WStr *arr
                                     WIN32_ARRAY_SIZE(ALLOWED_SELF_CLOSE_TAG_WSTR_ARR),  // _In_ const size_t            arrLen
                                     tagWStr);                                           // _In_ const struct Win32WStr *tagWStr
    return b;
}

static bool
StaticIsCloseTagAllowed(_In_ const struct Win32WStr *tagWStr)
{
    const bool b = StaticContainsTag(ALLOWED_CLOSE_TAG_WSTR_ARR,                    // _In_ const struct Win32WStr *arr
                                     WIN32_ARRAY_SIZE(ALLOWED_CLOSE_TAG_WSTR_ARR),  // _In_ const size_t            arrLen
                                     tagWStr);                                      // _In_ const struct Win32WStr *tagWStr
    return b;
}

static bool
StaticIsVoidTag(_In_ const struct Win32WStr *tagWStr)
{
    const bool b = StaticContainsTag(VOID_TAG_WSTR_ARR,                    // _In_ const struct Win32WStr *arr
                                     WIN32_ARRAY_SIZE(VOID_TAG_WSTR_ARR),  // _In_ const size_t            arrLen
                                     tagWStr);                             // _In_ const struct Win32WStr *tagWStr
    return b;
}

static bool
StaticTryParseElementNodeAttrs(_Inout_ struct Context          *cx,
                               _In_    const struct Win32WStr  *tagWStr,
                               _Out_   struct Win32HashMap    **outputAttrHashMap,
                               _Out_   bool                    *outputIsSelfCloseTag)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != tagWStr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputAttrHashMap);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputIsSelfCloseTag);  // _In_ const bool assertResult

    struct Win32HashMap *attrHashMap =
        Win32HashMapCreate(WIN32_HASH_MAP_DEFAULT_CAPACITY,          // _In_ const size_t                            capacity
                           WIN32_HASH_MAP_UNLIMITED_CAPACITY,        // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,       // _In_ const double                            loadFactor
                           &Win32WStrHashMapKeyHash,                 // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &Win32WStrHashMapKeyIsEqual,              // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &StaticHashMapKeyCopy,                    // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &Win32WStrHashMapKeyOrValueFreeOrAbort);  // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    bool isSelfCloseTag = false;

    enum ElementNodePart part = ELM_2_OPT_ATTR_KEY;

    struct Win32WStr *attrKeyWStr = NULL;

    while (cx->charIndex < cx->richTextWStr->len)
    {
        if (ELM_2_OPT_ATTR_KEY == part)
        {
            Win32WStrBuilderSetLength(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                      0);                // _In_    const size_t             len
            for (;
                 cx->charIndex < cx->richTextWStr->len;
                 StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                    +1))  // _In_    const signed int  delta
            {
                const wchar_t c = cx->richTextWStr->arr[cx->charIndex];
                // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/toupper-toupper-towupper-toupper-l-towupper-l?view=msvc-170
                const wchar_t cu = towupper(c);  // wint_t c

                // Our supported HTML attribute keys only have these chars: a-zA-Z
                if (cu >= L'A' && cu <= L'Z')
                {
                    Win32WStrBuilderAppendWChar(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                                c);                // _In_    const wchar_t            ch
                }
                // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/isspace-iswspace-isspace-l-iswspace-l?view=msvc-170
                else if (iswspace(c))  // wint_t c
                {
                    StaticConsumeWhitespace(cx);  // _Inout_ struct Context *cx
                    break;
                }
                else if (L'/' == c || L'>' == c || L'=' == c)
                {
                    break;
                }
                else {
                    StaticSetError(cx,                                            // _Inout_ struct Context *cx
                                                                                  // _In_    const wchar_t  *format
                                   L"HTML element node tag [%ls]: Char #%zu[%lc][0x%x]: Failed to parse attribute key: Expected char a-z or A-Z or digit 1-6",
                                   tagWStr->arr, 1 + cx->charIndex, c, (int) c);  // _In_    ...
                    goto label_fail;
                }
            }

            if (cx->charIndex == cx->richTextWStr->len)
            {
                StaticSetError(cx,                                  // _Inout_ struct Context *cx
                                                                    // _In_    const wchar_t  *format
                               L"HTML element node tag [%ls]: Attribute key [%ls]: No remaining chars when reading attribute key",
                               tagWStr->arr, cx->wstrBuilder.arr);  // _In_    ...
                goto label_fail;
            }

            if (0 == cx->wstrBuilder.len)
            {
                StaticSetError(cx,             // _Inout_ struct Context *cx
                                               // _In_    const wchar_t  *format
                               L"Internal error: HTML element node tag [%ls]: Found zero length attribute key: This should be impossible!",
                               tagWStr->arr);  // _In_    ...
                goto label_fail;
            }

            attrKeyWStr = Win32WStrBuilderCopyWStr(&cx->wstrBuilder);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder

            const wchar_t c2 = cx->richTextWStr->arr[cx->charIndex];

            if (L'=' == c2)
            {
                part = ELM_3_OPT_ATTR_EQUAL;
            }
            else if (L'/' == c2 || L'>' == c2)
            {
                part = ELM_4_OPT_ATTR_VALUE;
            }
            else {
                StaticSetError(cx,                                                                // _Inout_ struct Context *cx
                                                                                                  // _In_    const wchar_t  *format
                               L"HTML element node tag [%ls]: Attribute key [%ls]: Char #%zu[%lc][0x%x]: Unexpected char",
                               tagWStr->arr, attrKeyWStr->arr, 1 + cx->charIndex, c2, (int) c2);  // _In_    ...
                goto label_fail;
            }
        }
        else if (ELM_3_OPT_ATTR_EQUAL == part)
        {
            const wchar_t c = cx->richTextWStr->arr[cx->charIndex];
            if (L'=' != c)
            {
                StaticSetError(cx,                                                     // _Inout_ struct Context *cx
                                                                                       // _In_    const wchar_t  *format
                               L"Internal error: HTML element node tag [%ls]: Attribute key [%ls]: Expected equal char (=), but found: [%ls][0x%x]",
                               tagWStr->arr, attrKeyWStr->arr, c, (int) c);  // _In_    ...
                goto label_fail;
            }

            StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                               +1);  // _In_    const signed int  delta

            StaticConsumeWhitespace(cx);  // _Inout_ struct Context *cx

            if (cx->charIndex == cx->richTextWStr->len)
            {
                StaticSetError(cx,                               // _Inout_ struct Context *cx
                                                                 // _In_    const wchar_t  *format
                               L"HTML element node tag [%ls]: Attribute key [%ls]: No remaining chars when reading attribute value",
                               tagWStr->arr, attrKeyWStr->arr);  // _In_    ...
                goto label_fail;
            }

            const wchar_t c2 = cx->richTextWStr->arr[cx->charIndex];
            if (L'/' == c2 || L'>' == c2)
            {
                StaticSetError(cx,                               // _Inout_ struct Context *cx
                                                                 // _In_    const wchar_t  *format
                               L"HTML element node tag [%ls]: Attribute key [%ls]: Failed to find attribute value after equal char (=)",
                               tagWStr->arr, attrKeyWStr->arr);  // _In_    ...
                goto label_fail;
            }

            part = ELM_4_OPT_ATTR_VALUE;
        }
        else if (ELM_4_OPT_ATTR_VALUE == part)
        {
            struct Win32WStr *attrValueWStr = NULL;

            const wchar_t c0 = cx->richTextWStr->arr[cx->charIndex];
            if (L'/' == c0 || L'>' == c0)
            {
                attrValueWStr = (struct Win32WStr *) &WIN32_WSTR_EMPTY;
            }
            else {
                Win32WStrBuilderSetLength(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                          0);                // _In_    const size_t             len

                const bool isQuoted = (L'\'' == c0 || L'"' == c0);
                if (isQuoted)
                {
                     StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                        +1);  // _In_    const signed int  delta
                }

                for (;
                     cx->charIndex < cx->richTextWStr->len;
                     StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                        +1))  // _In_    const signed int  delta
                {
                    const wchar_t c = cx->richTextWStr->arr[cx->charIndex];

                    if (false == isQuoted && iswspace(c))  // wint_t c
                    {
                        StaticConsumeWhitespace(cx);  // _Inout_ struct Context *cx
                        break;
                    }
                    else if (false == isQuoted && (L'/' == c || L'>' == c))
                    {
                        break;
                    }
                    else if (isQuoted && c0 == c)
                    {
                        StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                           +1);  // _In_    const signed int  delta
                        break;
                    }
                    else {
                        Win32WStrBuilderAppendWChar(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                                    c);                // _In_    const wchar_t            ch
                    }
                }

                if (cx->charIndex == cx->richTextWStr->len)
                {
                    StaticSetError(cx,                               // _Inout_ struct Context *cx
                                                                     // _In_    const wchar_t  *format
                                   L"HTML element node tag [%ls]: Attribute key [%ls]: No remaining chars when reading attribute value",
                                   tagWStr->arr, attrKeyWStr->arr);  // _In_    ...
                    goto label_fail;
                }

                if (false == isQuoted && 0 == cx->wstrBuilder.len)
                {
                    StaticSetError(cx,                               // _Inout_ struct Context *cx
                                                                     // _In_    const wchar_t  *format
                                   L"Internal error: HTML element node tag [%ls]: Attribute key [%ls]: Found zero length attribute value: This should be impossible!",
                                   tagWStr->arr, attrKeyWStr->arr);  // _In_    ...
                    goto label_fail;
                }

                if (isQuoted && 0 == cx->wstrBuilder.len)
                {
                    attrValueWStr = (struct Win32WStr *) &WIN32_WSTR_EMPTY;
                }
                else {
                    attrValueWStr = Win32WStrBuilderCopyWStr(&cx->wstrBuilder);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder
                }
            }

            struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

            if (false == Win32HashMapTryPut(attrHashMap,                             // _In_  struct Win32HashMap                       *map
                                            attrKeyWStr,                             // _In_  const void                                *key
                                            attrValueWStr,                           // _In_  const void                                *nullableValue
                                            &StaticHashMapKeyCopy,                   // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                            &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                            &HASH_MAP_PUT_POLICY_FUNCTOR,            // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                            &errorWStr))                             // _Out_ struct Win32WStr                          *errorWStr
            {
                StaticSetError(cx,                                                                               // _Inout_ struct Context *cx
                               L"HTML element node tag [%ls]: Attribute key [%ls]: Attribute value [%ls]: %ls",  // _In_    const wchar_t  *format
                               tagWStr->arr, attrKeyWStr->arr, attrValueWStr->arr, errorWStr.arr);               // _In_    ...

                Win32WStrFreeDataOrAbort(&errorWStr);  // _Inout_ struct Win32WStr *wstr

                goto label_fail;
            }

            attrKeyWStr = NULL;

            const wchar_t c2 = cx->richTextWStr->arr[cx->charIndex];
            if (L'/' == c2 || L'>' == c2)
            {
                part = ELM_5_TAG_CLOSE;
            }
            else {
                part = ELM_2_OPT_ATTR_KEY;
            }
        }
        else if (ELM_5_TAG_CLOSE == part)
        {
            const wchar_t c = cx->richTextWStr->arr[cx->charIndex];
            if (L'/' == c)
            {
                StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                   +1);  // _In_    const signed int  delta

                if (cx->charIndex == cx->richTextWStr->len)
                {
                    StaticSetError(cx,                               // _Inout_ struct Context *cx
                                                                     // _In_    const wchar_t  *format
                                   L"HTML element node tag [%ls]: No remaining chars when reading end of tag (>)",
                                   tagWStr->arr, attrKeyWStr->arr);  // _In_    ...
                    goto label_fail;
                }

                const wchar_t c2 = cx->richTextWStr->arr[cx->charIndex];
                if (L'>' == c2)
                {
                    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                       +1);  // _In_    const signed int  delta

                    if (false == StaticIsSelfCloseTagAllowed(tagWStr))  // _In_ const struct Win32WStr *tagWStr
                    {
                        StaticSetError(cx,             // _Inout_ struct Context *cx
                                                       // _In_    const wchar_t  *format
                                       L"HTML element node tag [%ls]: Self-close (/>) is not allowed",
                                       tagWStr->arr);  // _In_    ...
                        goto label_fail;
                    }

                    isSelfCloseTag = true;
                    break;
                }
                else {
                    StaticSetError(cx,                                              // _Inout_ struct Context *cx
                                                                                    // _In_    const wchar_t  *format
                                   L"HTML element node tag [%ls]: Char #%zu[%lc][0x%x]: Failed to find end of tag (>)",
                                   tagWStr->arr, 1 + cx->charIndex, c2, (int) c2);  // _In_    ...
                    goto label_fail;
                }
            }
            else if (L'>' == c)
            {
                StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                   +1);  // _In_    const signed int  delta
                break;
            }
            else {
                StaticSetError(cx,                                            // _Inout_ struct Context *cx
                                                                              // _In_    const wchar_t  *format
                               L"HTML element node tag [%ls]: Char #%zu[%lc][0x%x]: Failed to find end of tag (>)",
                               tagWStr->arr, 1 + cx->charIndex, c, (int) c);  // _In_    ...
                goto label_fail;
            }
        }
        else {
            StaticSetError(cx,                                                                // _Inout_ struct Context *cx
                           L"Internal error: HTML element node tag [%ls]: Unknown part: %d",  // _In_    const wchar_t  *format
                           tagWStr->arr, part);                                               // _In_    ...
            goto label_fail;
        }
    }

    *outputAttrHashMap    = attrHashMap;
    *outputIsSelfCloseTag = isSelfCloseTag;

    return true;

label_fail:
    true;  // empty statement after a label

    if (NULL != attrKeyWStr)
    {
        Win32WStrFreeOrAbort(&attrKeyWStr);  // _Inout_ struct Win32WStr **wstr
    }

    Win32HashMapFreeOrAbort(&attrHashMap);  // _Inout_ struct Win32HashMap **map

    return false;
}

static bool
StaticTryParseElementNodeTag(_Inout_ struct Context   *cx,
                             _Out_   struct Win32WStr *outputTagWStr,
                             _Out_   bool             *outputIsCloseTag)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputTagWStr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputIsCloseTag);  // _In_ const bool assertResult

    const wchar_t c0 = cx->richTextWStr->arr[cx->charIndex];
    WIN32_ASSERT(L'<' == c0);  // _In_ const bool assertResult

    // Skip past leading char: L'<'
    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                       +1);  // _In_    const signed int  delta

    if (cx->charIndex == cx->richTextWStr->len)
    {
        StaticSetError(cx,                                                             // _Inout_ struct Context *cx
                       L"Failed to parse HTML element node tag: No remaining chars");  // _In_    const wchar_t  *format
        return false;
    }

    const wchar_t c1 = cx->richTextWStr->arr[cx->charIndex];

    const bool isCloseTag = (L'/' == c1);
    if (isCloseTag)
    {
        // Skip past leading char: L'/'
        StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                           +1);  // _In_    const signed int  delta
    }

    StaticConsumeWhitespace(cx);  // _Inout_ struct Context *cx

    Win32WStrBuilderSetLength(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                              0);                // _In_    const size_t             len
    for (;
         cx->charIndex < cx->richTextWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        const wchar_t c = cx->richTextWStr->arr[cx->charIndex];

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/toupper-toupper-towupper-toupper-l-towupper-l?view=msvc-170
        const wchar_t cu = towupper(c);  // wint_t c

        // Our supported HTML tags only have these chars: a-zA-Z1-6
        if ((cu >= L'A' && cu <= L'Z') || (cu >= '1' && cu <= '6'))
        {
            Win32WStrBuilderAppendWChar(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                        c);                // _In_    const wchar_t            ch
        }
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/isspace-iswspace-isspace-l-iswspace-l?view=msvc-170
        else if (iswspace(c))  // wint_t c
        {
            StaticConsumeWhitespace(cx);  // _Inout_ struct Context *cx
            break;
        }
        else if (L'>' == c)
        {
            break;
        }
        else {
            StaticSetError(cx,                              // _Inout_ struct Context *cx
                                                            // _In_    const wchar_t  *format
                           L"Char #%zu[%lc][0x%x]: Failed to parse HTML element node tag: Expected char a-z or A-Z or digit 1-6",
                           1 + cx->charIndex, c, (int) c);  // _In_    ...
            return false;
        }
    }

    if (cx->charIndex == cx->richTextWStr->len)
    {
        StaticSetError(cx,                    // _Inout_ struct Context *cx
                       L"HTML element node tag [%ls]: Failed to parse HTML element node tag: No remaining chars",  // _In_    const wchar_t  *format
                       cx->wstrBuilder.arr);  // _In_    ...
        return false;
    }

    if (0 == cx->wstrBuilder.len)
    {
        StaticSetError(cx,             // _Inout_ struct Context *cx
                                       // _In_    const wchar_t  *format
                       L"Internal error: Failed to parse HTML element node tag: Found zero length tag: This should be impossible!");
        return false;
    }

    StaticConsumeWhitespace(cx);  // _Inout_ struct Context *cx

    if (isCloseTag)
    {
        if (cx->charIndex == cx->richTextWStr->len)
        {
            StaticSetError(cx,                    // _Inout_ struct Context *cx
                                                  // _In_    const wchar_t  *format
                           L"HTML element node tag [%ls]: Failed to parse HTML element node close tag: No remaining chars",
                           cx->wstrBuilder.arr);  // _In_    ...
            return false;
        }

        const wchar_t c = cx->richTextWStr->arr[cx->charIndex];
        if (L'>' != c)
        {
            StaticSetError(cx,                                                   // _Inout_ struct Context *cx
                                                                                 // _In_    const wchar_t  *format
                           L"HTML element node tag [%ls]: Failed to parse HTML element node close tag: Char #%zu[%lc][0x%x]: Failed to find end of tag (>)",
                           cx->wstrBuilder.arr, 1 + cx->charIndex, c, (int) c);  // _In_    ...
            return false;
        }
    }

    Win32WStrBuilderCopyWStrData(outputTagWStr,      // _Inout_ struct Win32WStr              *destWStr
                                 &cx->wstrBuilder);  // _In_    const struct Win32WStrBuilder *srcWStrBuilder

    if (isCloseTag
        && false == StaticIsCloseTagAllowed(outputTagWStr))  // _In_ const struct Win32WStr *tagWStr
    {
        Win32WStrFreeDataOrAbort(outputTagWStr);  // _Inout_ struct Win32WStr *wstr

        StaticSetError(cx,                    // _Inout_ struct Context *cx
                                              // _In_    const wchar_t  *format
                       L"HTML element node tag [%ls]: Close (</) is not allowed",
                       cx->wstrBuilder.arr);  // _In_    ...
        return false;
    }

    *outputIsCloseTag = isCloseTag;

    return true;
}

static bool
StaticTryParseDomNodeArr(_Inout_  struct Context                 *cx,
                         _In_opt_ const struct Win32WStr         *nullableTagWStr,
                         _Out_    struct Win32RichTextDomNodeArr *outputDomNodeArr);

static bool
StaticTryParseElementNode(_Inout_ struct Context              *cx,
                          _Out_   struct Win32RichTextDomNode *outputDomNode,
                          _Out_   bool                        *outputIsSelfCloseTag,
                          _Out_   bool                        *outputIsCloseTag)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputDomNode);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputIsSelfCloseTag);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputIsCloseTag);  // _In_ const bool assertResult

    const wchar_t c0 = cx->richTextWStr->arr[cx->charIndex];
    WIN32_ASSERT(L'<' == c0);  // _In_ const bool assertResult

    enum ElementNodePart part = ELM_1_TAG_OPEN;

    struct Win32WStr                tagWStr             = WIN32_WSTR_EMPTY;
    struct Win32HashMap            *nullableAttrHashMap = NULL;
    struct Win32RichTextDomNodeArr  childDomNodeArr     = WIN32_RICH_TEXT_DOM_NODE_ARR_EMPTY;

    bool isSelfCloseTag = false;
    bool isCloseTag     = false;

    while (cx->charIndex < cx->richTextWStr->len)
    {
        if (ELM_1_TAG_OPEN == part)
        {
            if (false == StaticTryParseElementNodeTag(cx,            // _Inout_ struct Context   *cx
                                                      &tagWStr,      // _Out_   struct Win32WStr *outputTagWStr
                                                      &isCloseTag))  // _Out_   bool             *outputIsCloseTag
            {
                goto label_fail;
            }

            const wchar_t c = cx->richTextWStr->arr[cx->charIndex];
            if (L'>' == c)
            {
                StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                   +1);  // _In_    const signed int  delta
                if (isCloseTag
                    || StaticIsVoidTag(&tagWStr))  // _In_ const struct Win32WStr *tagWStr
                {
                    break;
                }

                part = ELM_6_OPT_CHILD_DOM_NODES;
            }
            else {
                part = ELM_2_OPT_ATTR_KEY;
            }
        }
        else if (ELM_2_OPT_ATTR_KEY == part)
        {
            if (false == StaticTryParseElementNodeAttrs(cx,                    // _Inout_ struct Context          *cx
                                                        &tagWStr,              // _In_    const struct Win32WStr  *tagWStr
                                                        &nullableAttrHashMap,  // _Out_   struct Win32HashMap    **outputAttrHashMap
                                                        &isSelfCloseTag))      // _Out_   bool                    *outputIsSelfCloseTag
            {
                goto label_fail;
            }

            if (isSelfCloseTag)
            {
                break;
            }
            else {
                part = ELM_6_OPT_CHILD_DOM_NODES;
            }
        }
        else if (ELM_6_OPT_CHILD_DOM_NODES == part)
        {
            if (false == StaticTryParseDomNodeArr(cx,                 // _Inout_  struct Context                 *cx
                                                  &tagWStr,           // _In_opt_ const struct Win32WStr         *nullableTagWStr
                                                  &childDomNodeArr))  // _Out_    struct Win32RichTextDomNodeArr *outputDomNodeArr
            {
                goto label_fail;
            }
            break;
        }
    }

    struct Win32RichTextElementNode *elementNode =
        Win32CAllocOrAbort(1,                                         // _In_ const size_t numItem
                           sizeof(struct Win32RichTextElementNode));  // _In_ const size_t sizeOfEachItem

    elementNode->tagWStr             = tagWStr;
    elementNode->nullableAttrHashMap = nullableAttrHashMap;
    elementNode->childDomNodeArr     = childDomNodeArr;

    outputDomNode->type  = WIN32_RICH_TEXT_DOM_NODE_TYPE_ELEMENT_NODE;
    outputDomNode->value = elementNode;

    *outputIsSelfCloseTag = isSelfCloseTag;
    *outputIsCloseTag     = isCloseTag;

    return true;

label_fail:
    true;  // empty statement after a label

    Win32WStrFreeDataOrAbort(&tagWStr);  // _Inout_ struct Win32WStr *wstr

    if (NULL != nullableAttrHashMap)
    {
        Win32HashMapFreeOrAbort(&nullableAttrHashMap);  // const struct Win32HashMap **map
    }

    Win32RichTextDomNodeArrFreeDataOrAbort(&childDomNodeArr);  // _Inout_ struct Win32RichTextDomNodeArr *arr
    return false;
}

static bool
StaticTryParseTextNode(_Inout_ struct Context              *cx,
                       _Out_   struct Win32RichTextDomNode *outputDomNode)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputDomNode);  // _In_ const bool assertResult

    Win32WStrBuilderSetLength(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                              0);                // _In_    const size_t             len
    for (;
         cx->charIndex < cx->richTextWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        const wchar_t c = cx->richTextWStr->arr[cx->charIndex];

        if (L'<' == c)
        {
            break;
        }
        else {
            StaticHandlePrevCharNewLine(cx);  // _Inout_ struct Context *cx

            Win32WStrBuilderAppendWChar(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                        c);                // _In_    const wchar_t            ch
        }
    }

    struct Win32WStr *wstr = Win32WStrBuilderCopyWStr(&cx->wstrBuilder);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder

    outputDomNode->type  = WIN32_RICH_TEXT_DOM_NODE_TYPE_TEXT_NODE;
    outputDomNode->value = wstr;

    return true;
}

static bool
StaticTryParseDomNodeArr(_Inout_  struct Context                 *cx,
                         // @Nullable
                         _In_opt_ const struct Win32WStr         *nullableTagWStr,
                         _Out_    struct Win32RichTextDomNodeArr *outputDomNodeArr)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputDomNodeArr);  // _In_ const bool assertResult

    bool result = true;

    while (cx->charIndex < cx->richTextWStr->len)
    {
        const wchar_t c = cx->richTextWStr->arr[cx->charIndex];

        if (L'<' == c)
        {
            struct Win32RichTextDomNode domNode = STATIC_DOM_NODE_INVALID;
            bool isSelfCloseTag = false;
            bool isCloseTag = false;

            if (false == StaticTryParseElementNode(cx,               // _Inout_ struct Context              *cx
                                                   &domNode,         // _Out_   struct Win32RichTextDomNode *outputDomNode
                                                   &isSelfCloseTag,  // _Out_   bool                        *outputIsSelfCloseTag
                                                   &isCloseTag))     // _Out_   bool                        *outputIsCloseTag
            {
                result = false;
                goto label_done;
            }

            if (isCloseTag && NULL != nullableTagWStr)
            {
                const struct Win32RichTextElementNode *elementNode = domNode.value;

                if (0 == Win32WStrCmpCaseInsensitive(&elementNode->tagWStr,  // _In_ const struct Win32WStr *wstr1
                                                     nullableTagWStr))       // _In_ const struct Win32WStr *wstr2
                {
                    result = true;  // explicit
                    goto label_done;
                }
// TODO(FIXME): What happens if this doesn't match?
            }

            if (false == isCloseTag)
            {
                Win32RichTextDomNodeArrAppend(outputDomNodeArr,  // _Inout_ struct Win32RichTextDomNodeArr *arr
                                          &domNode);             // _In_    struct Win32RichTextDomNode    *item
            }
        }
        else {
            struct Win32RichTextDomNode domNode = STATIC_DOM_NODE_INVALID;

            if (false == StaticTryParseTextNode(cx,         // _Inout_ struct Context                      *cx
                                                &domNode))  // _Out_   struct Win32RichTextDomNode domNode *outputDomNode
            {
                result = false;
                goto label_done;
            }

            Win32RichTextDomNodeArrAppend(outputDomNodeArr,  // _Inout_ struct Win32RichTextDomNodeArr *arr
                                          &domNode);         // _In_    struct Win32RichTextDomNode    *item
        }
    }

label_done:
    true;  // empty statement after a label

    Win32WStrBuilderFreeDataOrAbort(&cx->wstrBuilder);  // _Inout_ struct Win32WStrBuilder *b

    return result;
}

bool
Win32RichTextTryParseText(// @EmptyStringAllowed
                      _In_  const struct Win32WStr         *richTextWStr,
                      _Out_ struct Win32RichTextDomNodeArr *rootDomNodeArr,
                      _Out_ struct Win32RichTextError      *error)
{
    Win32WStrAssertValid(richTextWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != rootDomNodeArr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != error);  // _In_ const bool assertResult

    *rootDomNodeArr = WIN32_RICH_TEXT_DOM_NODE_ARR_EMPTY;

    if (0 == richTextWStr->len)
    {
        return true;
    }

    struct Context cx = {
        .richTextWStr = richTextWStr,
        .error        = error,
        .charIndex    = 0,
        .lineNum      = 1,
        .columnNum    = 1,
        .wstrBuilder  = WIN32_WSTR_BUILDER_EMPTY,
    };

// <html>Passport: Passport Helper
// <br>
// <br>GitHub: <a href="https://...">My Project here</a>
// <br>
// <br>Author: ...
// </html>

    const bool result = StaticTryParseDomNodeArr(&cx,              // _Inout_  struct Context                 *cx
                                                 NULL,             // _In_opt_ const struct Win32WStr         *nullableTagWStr
                                                 rootDomNodeArr);  // _Out_    struct Win32RichTextDomNodeArr *outputDomNodeArr
    return result;
}

static void
StaticDebugDomNodeArrToWCharArr(_In_    const struct Win32RichTextDomNodeArr *domNodeArr,
                                _In_    const struct Win32WStr               *indentStepWStr,
                                _Inout_ struct Win32WStrBuilder              *indentB,
                                _Inout_ struct Win32WStrBuilder              *resultB)
{
    WIN32_ASSERT(NULL != domNodeArr);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != indentB);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != resultB);  // _In_ const bool assertResult

    for (size_t i = 0; i < domNodeArr->len; ++i)
    {
        const struct Win32RichTextDomNode *domNode = domNodeArr->arr + i;

        Win32WStrBuilderAppendSprintfOrAbort(resultB,                                // _Inout_ struct Win32WStrBuilder *b
                                             L"%ls%zu/%zu: ",                        // _In_    const wchar_t           *format
                                             indentB->arr, 1 + i, domNodeArr->len);  // _In_    ...

        if (WIN32_RICH_TEXT_DOM_NODE_TYPE_ELEMENT_NODE == domNode->type)
        {
            struct Win32RichTextElementNode *elementNode = domNode->value;
            Win32WStrBuilderAppendSprintfOrAbort(resultB,                     // _Inout_ struct Win32WStrBuilder *b
                                                 L"ELEMENT: Tag: \"%ls\"\n",  // _In_    const wchar_t           *format
                                                 elementNode->tagWStr.arr);   // _In_    ...

            const size_t origIndentLen = indentB->len;

            Win32WStrBuilderAppendWStr(indentB,          // _Inout_ struct Win32WStrBuilder *b
                                       indentStepWStr);  // _In_    const struct Win32WStr  *wstr

            if (NULL == elementNode->nullableAttrHashMap)
            {
                Win32WStrBuilderAppendSprintfOrAbort(resultB,                // _Inout_ struct Win32WStrBuilder *b
                                                     L"%lsAttrs: <none>\n",  // _In_    const wchar_t           *format
                                                     indentB->arr);          // _In_    ...
            }
            else {
                const size_t attrCount = Win32HashMapGetSize(elementNode->nullableAttrHashMap);  // _In_ struct Win32HashMap *map

                Win32WStrBuilderAppendSprintfOrAbort(resultB,                   // _Inout_ struct Win32WStrBuilder *b
                                                     L"%lsAttrs(%zu): ",        // _In_    const wchar_t           *format
                                                     indentB->arr, attrCount);  // _In_    ...

                struct Win32HashMapIter iter = Win32HashMapCreateIter(elementNode->nullableAttrHashMap);  // _In_ const struct Win32HashMap *map
                const struct Win32WStr *key = NULL;
                struct Win32WStr *value = NULL;
                size_t attrIndex = -1;
                wchar_t *attrDelim = L"";

                while (true == Win32HashMapIterTryNext(&iter,                 // _In_  struct Win32HashMapIterator  *iter
                                                       (const void **) &key,  // _Out_ const void                  **key
                                                       (void **) &value))     // _Out_ void                        **nullableValue
                {
                    ++attrIndex;

                    Win32WStrBuilderAppendSprintfOrAbort(resultB,                                          // _Inout_ struct Win32WStrBuilder *b
                                                         L"%ls%zu: [%ls]: [%ls]",                          // _In_    const wchar_t           *format
                                                         attrDelim, 1 + attrIndex, key->arr, value->arr);  // _In_    ...
                    attrDelim = L", ";
                }

                Win32WStrBuilderAppendWChar(resultB,  // _Inout_ struct Win32WStrBuilder *b
                                            L'\n');   // _In_    const wchar_t            ch
            }

            if (0 == elementNode->childDomNodeArr.len)
            {
                Win32WStrBuilderAppendSprintfOrAbort(resultB,                   // _Inout_ struct Win32WStrBuilder *b
                                                     L"%lsChildren: <none>\n",  // _In_    const wchar_t           *format
                                                     indentB->arr);             // _In_    ...
            }
            else {
                Win32WStrBuilderAppendSprintfOrAbort(resultB,                                          // _Inout_ struct Win32WStrBuilder *b
                                                     L"%lsChildren(%zu):\n",                           // _In_    const wchar_t           *format
                                                     indentB->arr, elementNode->childDomNodeArr.len);  // _In_    ...

                Win32WStrBuilderAppendWStr(indentB,          // _Inout_ struct Win32WStrBuilder *b
                                           indentStepWStr);  // _In_    const struct Win32WStr  *wstr

                StaticDebugDomNodeArrToWCharArr(&elementNode->childDomNodeArr,  // _In_    const struct Win32RichTextDomNodeArr *domNodeArr
                                                indentStepWStr,                 // _In_    const struct Win32WStr               *indentStepWStr
                                                indentB,                        // _Inout_ struct Win32WStrBuilder              *indentB
                                                resultB);                       // _Inout_ struct Win32WStrBuilder              *resultB
            }

            Win32WStrBuilderSetLength(indentB,         // _Inout_ struct Win32WStrBuilder *b
                                      origIndentLen);  // _In_    const size_t             len
        }
        else if (WIN32_RICH_TEXT_DOM_NODE_TYPE_TEXT_NODE == domNode->type)
        {
            struct Win32WStr *wstr = domNode->value;
            Win32WStrBuilderAppendSprintfOrAbort(resultB,             // _Inout_ struct Win32WStrBuilder *b
                                                 L"TEXT: \"%ls\"\n",  // _In_    const wchar_t           *format
                                                 wstr->arr);          // _In_    ...
        }
    }
}

wchar_t *
Win32RichTextDebugToWCharArr(_In_ const struct Win32RichTextDomNodeArr *rootDomNodeArr)
{
    WIN32_ASSERT(NULL != rootDomNodeArr);  // _In_ const bool assertResult

    struct Win32WStrBuilder indentB = WIN32_WSTR_BUILDER_EMPTY;
    struct Win32WStrBuilder resultB = WIN32_WSTR_BUILDER_EMPTY;

    StaticDebugDomNodeArrToWCharArr(rootDomNodeArr,                           // _In_    const struct Win32RichTextDomNodeArr *domNodeArr
                                    &WIN32_WSTR_FROM_CONST_LITERAL(L"    "),  // _In_    const struct Win32WStr               *indentStepWStr
                                    &indentB,                                 // _Inout_ struct Win32WStrBuilder              *indentB
                                    &resultB);                                // _Inout_ struct Win32WStrBuilder              *resultB

    Win32WStrBuilderFreeDataOrAbort(&indentB);  // _Inout_ struct Win32WStrBuilder *b

    return resultB.arr;
}

