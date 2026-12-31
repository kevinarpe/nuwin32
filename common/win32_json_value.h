/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_JSON_VALUE
#define H_WIN32_COMMON_JSON_VALUE

#include "win32.h"

enum Win32JsonValueType
{
    /** {@code struct Win32JsonValue -> nullableValue} will point to an instance of {@code struct Win32HashMap} */
    WIN32_JSON_VALUE_TYPE_OBJECT = 1,
    /** {@code struct Win32JsonValue -> nullableValue} will point to an instance of {@code struct Win32JsonValueArr} */
    WIN32_JSON_VALUE_TYPE_ARRAY,
    /** {@code struct Win32JsonValue -> nullableValue} will be {@code NULL} */
    WIN32_JSON_VALUE_TYPE_NULL,
    /** {@code struct Win32JsonValue -> nullableValue} will point to an instance of {@code bool} */
    WIN32_JSON_VALUE_TYPE_BOOL,
    /** {@code struct Win32JsonValue -> nullableValue} will point to an instance of {@code struct Win32WStr} */
    WIN32_JSON_VALUE_TYPE_STRING,
    /** {@code struct Win32JsonValue -> nullableValue} will point to an instance of {@code double} */
    WIN32_JSON_VALUE_TYPE_NUMBER,
};

// TODO: Why are these in the public API?
extern const bool WIN32_JSON_VALUE_BOOL_TRUE;   // = true;
extern const bool WIN32_JSON_VALUE_BOOL_FALSE;  // = false;

const struct Win32WStr *
Win32JsonValueTypeToWStr(const enum Win32JsonValueType e);

/**
 * @see WIN32_JSON_VALUE_NULL
 */
struct Win32JsonValue
{
    enum Win32JsonValueType  valueType;
    /**
     * if {@code type} is ... then {@code nullableValue} will be:
     * <ul>
     *   <li>{@link WIN32_JSON_VALUE_OBJECT}: dynamically allocated instance of {@link struct Win32HashMap}</li>
     *   <li>{@link WIN32_JSON_VALUE_ARRAY} : dynamically allocated instance of {@link struct Win32JsonValueArr}</li>
     *   <li>{@link WIN32_JSON_VALUE_NULL}  : {@code NULL}</li>
     *   <li>{@link WIN32_JSON_VALUE_BOOL}  : pointer to {@link WIN32_JSON_VALUE_BOOL_TRUE} or {@link WIN32_JSON_VALUE_BOOL_FALSE}.
     *                                        It is not safe to free this pointer.</li>
     *   <li>{@link WIN32_JSON_VALUE_STRING}: dynamically allocated instance of {@link struct Win32WStr}</li>
     *   <li>{@link WIN32_JSON_VALUE_NUMBER}: dynamically allocated instance of {@code double}
     *   </li>
     * </ul>
     */
    void                    *nullableValue;
};

extern const struct Win32JsonValue WIN32_JSON_VALUE_NULL;  /* =
    {
        .valueType     = WIN32_JSON_VALUE_NULL,
        .nullableValue = NULL,
    }; */

void
Win32JsonValueFreeDataOrAbort(_Inout_ struct Win32JsonValue *value);

#endif  // H_WIN32_COMMON_JSON_VALUE

