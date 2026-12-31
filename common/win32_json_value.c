/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_json_value.h"
#include "win32_assert.h"
#include "win32_hash_map.h"
#include "win32_json_value_arr.h"
#include "win32_wstr.h"
#include "win32_malloc.h"

// extern
const bool WIN32_JSON_VALUE_BOOL_TRUE  = true;
// extern
const bool WIN32_JSON_VALUE_BOOL_FALSE = false;

// extern
const struct Win32JsonValue WIN32_JSON_VALUE_NULL =
    {
        .valueType     = WIN32_JSON_VALUE_TYPE_NULL,
        .nullableValue = NULL,
    };

static const struct Win32WStr ENUM_TO_WSTR_ARR[] = {
    WIN32_WSTR_FROM_CONST_LITERAL(L"invalid value as index zero"),
    WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_JSON_VALUE_TYPE_OBJECT"),
    WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_JSON_VALUE_TYPE_ARRAY"),
    WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_JSON_VALUE_TYPE_NULL"),
    WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_JSON_VALUE_TYPE_BOOL"),
    WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_JSON_VALUE_TYPE_STRING"),
    WIN32_WSTR_FROM_CONST_LITERAL(L"WIN32_JSON_VALUE_TYPE_NUMBER"),
};

const struct Win32WStr *
Win32JsonValueTypeToWStr(const enum Win32JsonValueType e)
{
    const struct Win32WStr *x = ENUM_TO_WSTR_ARR + e;
    return x;
}

void
Win32JsonValueFreeDataOrAbort(_Inout_ struct Win32JsonValue *value)
{
    WIN32_ASSERT(NULL != value);

    switch (value->valueType)
    {
        case WIN32_JSON_VALUE_TYPE_OBJECT:
        {
            WIN32_ASSERT(NULL != value->nullableValue);

            struct Win32HashMap *map = value->nullableValue;

            Win32HashMapFreeOrAbort(&map);  // _In_ struct Win32HashMap **map

            break;
        }
        case WIN32_JSON_VALUE_TYPE_ARRAY:
        {
            WIN32_ASSERT(NULL != value->nullableValue);

            struct Win32JsonValueArr *arr = value->nullableValue;

            Win32JsonValueArrFreeDataOrAbort(arr);  // _Inout_ struct Win32JsonValueArr *arr

            break;
        }
        case WIN32_JSON_VALUE_TYPE_NULL:
        {
            WIN32_ASSERT(NULL == value->nullableValue);  // _In_ const bool assertResult

            break;
        }
        case WIN32_JSON_VALUE_TYPE_BOOL:
        {
            WIN32_ASSERT(NULL != value->nullableValue);
            // Intentional: value->nullableValue points to global constant values.  There is no need to free the memory.

            break;
        }
        case WIN32_JSON_VALUE_TYPE_STRING:
        {
            WIN32_ASSERT(NULL != value->nullableValue);

            struct Win32WStr *wstr = value->nullableValue;

            Win32WStrFreeOrAbort(&wstr);  // _Inout struct Win32WStr **wstr

            break;
        }
        case WIN32_JSON_VALUE_TYPE_NUMBER:
        {
            WIN32_ASSERT(NULL != value->nullableValue);

            double *num = value->nullableValue;

            Win32FreeOrAbort((void **) &num);  // _Inout_ void **lppData

            break;
        }
        default:
        {
            WIN32_ASSERTF(false,                                   // _In_ const bool     assertResult
                          L"Unknown enum Win32JsonValueType: %d",  // _In_ const wchar_t *format
                          value->valueType);                       // _In_ ...
        }
    }
}

