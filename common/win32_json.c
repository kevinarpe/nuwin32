/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_json.h"
#include "win32_assert.h"
#include "win32_hash_map.h"
#include "win32_wstr_builder.h"
#include "win32_json_value_arr.h"
#include "win32_malloc.h"
#include <wchar.h>  // Required for swscanf()
#include <math.h>
#include <stdint.h>

// extern
const struct Win32JsonError WIN32_JSON_ERROR_EMPTY =
    {
        // Intentional: It is not possible to use extern const WIN32_WSTR_EMPTY here.
        // Why?  It is not possible to use *another* extern value when initialising this extern value.
        .wstr      = WIN32_WSTR_FROM_CONST_LITERAL(L""),
        .charIndex = 0,
        .lineNum   = 0,
        .columnNum = 0,
    };

void
Win32JsonErrorFreeOrAbort(_Inout_ struct Win32JsonError *error)
{
    WIN32_ASSERT(NULL != error);  // _In_ const bool assertResult

    Win32WStrFreeDataOrAbort(&error->wstr);  // _Inout_ struct Win32WStr *wstr
}

static const struct Win32WStr TOKEN_NULL  = WIN32_WSTR_FROM_CONST_LITERAL(L"null");
static const struct Win32WStr TOKEN_TRUE  = WIN32_WSTR_FROM_CONST_LITERAL(L"true");
static const struct Win32WStr TOKEN_FALSE = WIN32_WSTR_FROM_CONST_LITERAL(L"false");

struct Context
{
    // @EmptyStringAllowed
    const struct Win32WStr  *jsonWStr;
    struct Win32JsonError   *error;
    /** zero-based index into {@code jsonWStr->arr} */
    size_t                   charIndex;
    /** one-based line number */
    size_t                   lineNum;
    /** one-based column number for current line */
    size_t                   columnNum;
    /** Used by StaticTryParseString() to build a JSON string value */
    struct Win32WStrBuilder  wstrBuilder;
};

static void
StaticCharIndexInc(_Inout_ struct Context   *cx,
                   _In_    const signed int  delta)
{
    cx->charIndex += delta;
    cx->columnNum += delta;
}

static void
StaticHandlePrevCharNewLine(_Inout_ struct Context *cx)
{
    if (cx->charIndex > 0)
    {
        const wchar_t c = cx->jsonWStr->arr[cx->charIndex - 1];
        if (L'\n' == c)
        {
            ++cx->lineNum;
            cx->columnNum = 1;
        }
    }
}

// Intentional: This function declaration (prototype) is required.
static bool
StaticTryParseValue(_Inout_ struct Context        *cx,
                    _Out_   struct Win32JsonValue *outputValue);

static const struct Win32HashMapPutPolicyFunctor HASH_MAP_PUT_POLICY_FUNCTOR =
    {
        .policyFunc   = &Win32HashMapPutPolicyNewOnly,
        .nullableData = NULL,
    };

static void
StaticConsumeCurrentLine(_Inout_ struct Context *cx)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult

    for (;
         cx->charIndex < cx->jsonWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        const wchar_t c = cx->jsonWStr->arr[cx->charIndex];
        if (L'\n' == c)
        {
            break;
        }
    }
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

/**
 * @return {@code true} if zero or more chars were consumed and no errors occured.
 *         {@code cx->charIndex} will point to the first char after the last consumed char.
 *         {@code false} if error occured and {@code cx->error} is set.
 */
static bool
StaticTryConsumeWhitespaceAndComments(_Inout_ struct Context *cx)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult

    __attribute__((unused))
    const size_t index0 = cx->charIndex;
    bool isBeginJavaComment = false;
    for (;
         cx->charIndex < cx->jsonWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        StaticHandlePrevCharNewLine(cx);  // _Inout_ struct Context *cx

        const wchar_t c = cx->jsonWStr->arr[cx->charIndex];
        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/isspace-iswspace-isspace-l-iswspace-l?view=msvc-170
        if (iswspace(c))  // wint_t c
        {
            __attribute__((unused))
            int dummy = 1;  // do nothing
        }
        // #-comment
        else if (L'#' == c)
        {
            StaticConsumeCurrentLine(cx);  // _Inout_ struct Context *cx
        }
        // TODO: Is it possible to support C-style comments?  /* ... */
        else if (L'/' == c)
        {
            if (isBeginJavaComment)
            {
                StaticConsumeCurrentLine(cx);  // _Inout_ struct Context *cx
                isBeginJavaComment = false;
            }
            else {
                isBeginJavaComment = true;
            }
        }
        else {
            break;
        }
    }

    // Is the last char a single L'/' char?  This is malformed input.
    if (isBeginJavaComment && cx->charIndex >= cx->jsonWStr->len)
    {
        StaticSetError(cx,                       // _Inout_ struct Context *cx,
                       L"Char #%zu: Unexpected end of input: Final char is a dangling start Java-style comment (/)",  // _In_    const wchar_t  *format
                       cx->jsonWStr->len - 1);  // _In_    ...
        return false;
    }

    return true;
}

/*
number
    integer fraction exponent

integer
    digit
    onenine digits
    '-' digit
    '-' onenine digits

digits
    digit
    digit digits

digit
    '0'
    onenine

onenine
    '1' . '9'

fraction
    ""
    '.' digits

exponent
    ""
    'E' sign digits
    'e' sign digits

sign
    ""
    '+'
    '-'
*/
enum NumberPart
{
    /** Optional initial minus sign; plus sign is not allowed */
    NUM_1_OPT_INIT_MINUS = 1,
    /** Required integer; zero padding is not allowed */
    NUM_2_INT,
    /** Optional fraction, including decimal point */
    NUM_3_OPT_FRAC,
    /** Optional exponent: Required letter 'E' or 'e' */
    NUM_4_OPT_EXP_E,
    /** Optional exponent: Optional sign: '+' or '-' */
    NUM_5_OPT_EXP_OPT_SIGN,
    /** Optional exponent: Required integer; zero padding is allowed */
    NUM_6_OPT_EXP_INT,
};

struct Number
{
    int8_t mantissaSign;
    size_t integerMantissa;
    double mantissaFraction;
    int8_t exponentSign;
    size_t exponent;
};

/**
 * Parses initial integer part or exponent integer part.
 *
 * @return {@code false} on error, else {@code true}.
 *         {@code cx->charIndex} will point to next char after integer part.
 */
static bool
StaticTryParseNumberIntPart(_Inout_ struct Context        *cx,
                            _In_    const enum NumberPart  numPart,
                            _Out_   size_t                *outputValue)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NUM_2_INT == numPart || NUM_6_OPT_EXP_INT == numPart);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputValue);  // _In_ const bool assertResult

    *outputValue = 0;
    const wchar_t *numPartDesc = (NUM_2_INT == numPart) ? L"(Non-Exponent) Integer" : L"Exponent integer";

    const wchar_t c = cx->jsonWStr->arr[cx->charIndex];
    if (false == (c >= L'0' && c <= L'9'))
    {
        StaticSetError(cx,                                           // _Inout_ struct Context *cx
                       L"Char #%zu[%lc][0x%x]: Failed to parse number: %ls part: Expected digit 0-9",  // _In_    const wchar_t  *format
                       1 + cx->charIndex, c, (int) c, numPartDesc);  // _In_    ...
        return false;
    }

    const size_t index0 = cx->charIndex;
    *outputValue = (10 * *outputValue) + (c - L'0');

    // Skip past first validated digit
    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                       +1);  // _In_    const signed int  delta

    for (;
         cx->charIndex < cx->jsonWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        const wchar_t c2 = cx->jsonWStr->arr[cx->charIndex];
        if (NUM_2_INT == numPart && 1 + index0 == cx->charIndex && L'0' == c && L'0' == c2)
        {
            StaticSetError(cx,                                             // _Inout_ struct Context *cx
                           L"Char #%zu[%lc][0x%x]: Failed to parse number: %ls part: Zero padding is not allowed",  // _In_    const wchar_t  *format
                           1 + cx->charIndex, c2, (int) c2, numPartDesc);  // _In_    ...
            return false;
        }

        if (false == (c2 >= L'0' && c2 <= L'9'))
        {
            return true;
        }

        *outputValue = (10 * *outputValue) + (c2 - L'0');
    }
    // Intentional: A single root integer is allowed, e.g., 123
    return true;
}

/**
 * @param cx
 *        {@code cx->charIndex} should point to the first char of the number.
 *        Upon success, {@code cx->charIndex} will point to the next char after the number.
 *
 * @return {@code true} if JSON number parsed correctly.
 *         {@code cx->charIndex} will point to the next char after the number.
 *         Else, {@code false} and {@code cx->error} is set.
 */
static bool
StaticTryParseNumber(_Inout_ struct Context        *cx,
                     _Out_   struct Win32JsonValue *outputValue)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputValue);  // _In_ const bool assertResult

    __attribute__((unused))
    const size_t index0 = cx->charIndex;
    enum NumberPart numPart = NUM_1_OPT_INIT_MINUS;

    struct Number number = {
        .mantissaSign     = 0,
        .integerMantissa  = 0,
        .mantissaFraction = 0,
        .exponentSign     = 0,
        .exponent         = 0,
    };

    while (cx->charIndex < cx->jsonWStr->len)
    {
        const wchar_t c = cx->jsonWStr->arr[cx->charIndex];
        if (NUM_1_OPT_INIT_MINUS == numPart)
        {
            if (L'-' == c)
            {
                number.mantissaSign = -1;
                StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                   +1);  // _In_    const signed int  delta
            }
            else {
                number.mantissaSign = +1;
            }

            numPart = NUM_2_INT;
        }
        else if (NUM_2_INT == numPart)
        {
            if (false == StaticTryParseNumberIntPart(cx,                        // _Inout_ struct Context        *cx
                                                     numPart,                   // _In_    const enum NumberPart  numPart
                                                     &number.integerMantissa))  // _Out_   int                   *outputValue
            {
                return false;
            }

            numPart = NUM_3_OPT_FRAC;
        }
        else if (NUM_3_OPT_FRAC == numPart)
        {
            if (L'.' == c)
            {
                const size_t fracIndex0 = cx->charIndex;
                StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                   +1);  // _In_    const signed int  delta

                number.mantissaFraction = 0.0;
                double divisor = 10.0;
                for (;
                     cx->charIndex < cx->jsonWStr->len;
                     StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                        +1))  // _In_    const signed int  delta
                {
                    const wchar_t c2 = cx->jsonWStr->arr[cx->charIndex];
                    if (false == (c2 >= L'0' && c2 <= L'9'))
                    {
                        break;
                    }

                    number.mantissaFraction += (c2 - L'0') / divisor;
                    divisor *= 10.0;
                }

                // Zero digits found after decimal point (.)?
                if (1 == cx->charIndex - fracIndex0)
                {
                    const wchar_t c2 = cx->jsonWStr->arr[cx->charIndex];
                    StaticSetError(cx,                                // _Inout_ struct Context *cx
                                                                      // _In_    const wchar_t  *format
                                   L"Char #%zu[%lc][0x%x]: Failed to parse number: Fraction part: Zero digits found after decimal point",
                                   1 + cx->charIndex, c2, (int) c2);  // _In_    ...
                    return false;
                }
            }

            numPart = NUM_4_OPT_EXP_E;
        }
        else if (NUM_4_OPT_EXP_E == numPart)
        {
            if (L'E' != c && L'e' != c)
            {
                break;
            }

            StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                               +1);  // _In_    const signed int  delta

            numPart = NUM_5_OPT_EXP_OPT_SIGN;
        }
        else if (NUM_5_OPT_EXP_OPT_SIGN == numPart)
        {
            if (L'+' == c || L'-' == c)
            {
                number.exponentSign = (L'+' == c) ? +1 : -1;

                StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                   +1);  // _In_    const signed int  delta
            }

            numPart = NUM_6_OPT_EXP_INT;
        }
        else if (NUM_6_OPT_EXP_INT == numPart)
        {
            if (false == StaticTryParseNumberIntPart(cx,                 // _Inout_ struct Context        *cx
                                                     numPart,            // _In_    const enum NumberPart  numPart
                                                     &number.exponent))  // _Out_   int                   *outputValue
            {
                return false;
            }

            break;
        }
        else {
            WIN32_ASSERTF(false,                                           // _In_ const bool     assertResult
                          L"Internal error: Unknown enum NumberPart: %d",  // _In_ const wchar_t *format
                          numPart);                                        // _In_ ...
        }
    }

    double *num = Win32CAllocOrAbort(1,                // _In_ const size_t numItem
                                     sizeof(double));  // _In_ const size_t sizeOfEachItem

    *num = (number.mantissaSign * number.integerMantissa) + number.mantissaFraction;
    if (0 != number.exponent)
    {
        *num *= pow(10.0, (double) (number.exponentSign * number.exponent));
    }

    outputValue->valueType     = WIN32_JSON_VALUE_TYPE_NUMBER;
    outputValue->nullableValue = num;

    return true;
}

/**
 * @param cx
 *        {@code cx->charIndex} must point to opening double quote char: {@code L'"'}.
 *        Upon success, {@code cx->charIndex} will point to the first char after the closing double quote char: {@code L'"'}.
 *
 * @param nodeDesc
 *        human-readable node description, e.g., L"object key string" or L"string"
 *
 * @return {@code true} if JSON string parsed correctly.
 *         {@code cx->charIndex} will point to the first char after the closing double quote char: {@code L'"'}.
 *         Else, {@code false} and {@code cx->error} is set.
 */
static bool
StaticTryParseString(_Inout_ struct Context        *cx,
                     _In_    const wchar_t         *nodeDesc,
                     _Out_   struct Win32JsonValue *outputValue)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != nodeDesc);  // _In_ const bool assertResult
    WIN32_ASSERT(L'\0' != nodeDesc[0]);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputValue);  // _In_ const bool assertResult

    const wchar_t c0 = cx->jsonWStr->arr[cx->charIndex];
    WIN32_ASSERT(L'"' == c0);  // _In_ const bool assertResult

    Win32WStrBuilderSetLength(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                              0);                // _In_    const size_t             len
    bool isEscape = false;
    __attribute__((unused))
    const size_t index0 = cx->charIndex;

    // Skip past leading char: L'"'
    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                       +1);  // _In_    const signed int  delta

    for (;
         cx->charIndex < cx->jsonWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        const wchar_t c = cx->jsonWStr->arr[cx->charIndex];
        if (isEscape)
        {
            isEscape = false;
            wchar_t unescaped = 0;
            switch (c)
            {
                case L'"':
                case L'\\':
                case L'/':
                {
                    unescaped = c;
                    break;
                }
                case L'b':
                {
                    unescaped = L'\b';
                    break;
                }
                case L'f':
                {
                    unescaped = L'\f';
                    break;
                }
                case L'n':
                {
                    unescaped = L'\n';
                    break;
                }
                case L'r':
                {
                    unescaped = L'\r';
                    break;
                }
                case L't':
                {
                    unescaped = L'\t';
                    break;
                }
                case L'u':
                {
                    // four hex chars plus null char
                    wchar_t buf[5] = {0};
                    const size_t buf_len = 4;
                    size_t i = 0;
                    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                       +1);  // _In_    const signed int  delta

                    for (;
                         i < buf_len && cx->charIndex < cx->jsonWStr->len;
                         ++i,
                             StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                                +1))  // _In_    const signed int  delta
                    {
                        const wchar_t c2 = cx->jsonWStr->arr[cx->charIndex];
                        if ((c2 >= '0' && c2 <= '9') || (c2 >= 'A' && c2 <= 'F') || (c2 >= 'a' && c2 <= 'f'))
                        {
                            buf[i] = c2;
                        }
                        else {
                            StaticSetError(cx,                                           // _Inout_ struct Context *cx
                                                                                         // _In_    const wchar_t  *format
                                           L"Char #%zu[%lc][0x%x]: Failed to parse string: Failed to parse Unicode escape: Hex char #%zu is invalid: [%lc]",
                                           1 + cx->charIndex, c2, (int) c2, 1 + i, c2);  // _In_    ...
                            return false;
                        }
                    }

                    if (4 != i)
                    {
                        StaticSetError(cx,                                          // _Inout_ struct Context *cx
                                                                                    // _In_    const wchar_t  *format
                                       L"Char #%zu[%lc][0x%x]: Failed to parse string: Failed to parse Unicode escape: Expected exactly %zu chars after \\u, but found %zu chars",
                                       1 + cx->charIndex, c, (int) c, buf_len, i);  // _In_    ...
                        return false;
                    }

                    const int fieldCount = 1;
                    // Note: Prefixes '0x' and '0X' are automatically ignored.  Also, hex chars may be upper or lowercase.
                    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/sscanf-sscanf-l-swscanf-swscanf-l?view=msvc-170
                    // "Return Value: Each of these functions returns the number of fields successfully converted and assigned"
                    const int scanfResult = swscanf(buf,          // const wchar_t *buffer
                                                    L"%x",        // const wchar_t *format
                                                    &unescaped);  // ...
                    if (fieldCount != scanfResult)
                    {
                        StaticSetError(cx,                                                     // _Inout_ struct Context *cx
                                                                                               // _In_    const wchar_t  *format
                                       L"Char #%zu[%lc][0x%x]: Failed to parse string: Failed to parse Unicode escape: Invalid %zu char hex sequence: [%ls]: Error code: %d",
                                       1 + cx->charIndex, c, (int) c, buf_len, buf, scanfResult);  // _In_    ...
                        return false;
                    }

                    // Currently, cx->charIndex points to the first char after current JSON value.
                    // Decrement by one to offset the impending increment by one at end of for loop iteration.
                    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                                       -1);  // _In_    const signed int  delta
                    break;
                }
                default: {
                    StaticSetError(cx,                              // _Inout_ struct Context *cx
                                                                    // _In_    const wchar_t  *format
                                   L"Char #%zu[%lc][0x%x]: Failed to parse string: Unexpected escape: [\\%lc]",
                                   1 + cx->charIndex, c, (int) c, c);   // _In_    ...
                    return false;
                }
            };

            Win32WStrBuilderAppendWChar(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                        unescaped);        // _In_    const wchar_t            ch
        }  // if (isEscape)
        else if (L'\\' == c)
        {
            isEscape = true;
        }
        else if (L'"' == c)
        {
            struct Win32WStr *tokenWStr = Win32WStrBuilderCopyWStr(&cx->wstrBuilder);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder

            outputValue->valueType     = WIN32_JSON_VALUE_TYPE_STRING;
            outputValue->nullableValue = tokenWStr;

            // Skip past trailing char: L'"'
            StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                               +1);  // _In_    const signed int  delta
            return true;
        }
        else {
            Win32WStrBuilderAppendWChar(&cx->wstrBuilder,  // _Inout_ struct Win32WStrBuilder *b
                                        c);                // _In_    const wchar_t            ch
        }
    }

    StaticSetError(cx,                             // _Inout_ struct Context *cx
                   L"Char #%zu: Unexpected end of input: Failed to find end of %ls (\")",  // _In_    const wchar_t  *format
                   1 + cx->charIndex, nodeDesc);   // _In_    ...
    return false;
}


/**
 * Function signature matches {@link Win32HashMapKeyOrValueCopyFunc}.
 */
static void *
StaticHashMapJsonValueCopy(_In_ const void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    const struct Win32JsonValue *value = keyOrValue;
    struct Win32JsonValue *valueCopy = Win32CAllocOrAbort(1,                               // _In_ const size_t numItem
                                                          sizeof(struct Win32JsonValue));  // _In_ const size_t sizeOfEachItem
    *valueCopy = *value;
    return valueCopy;
}

/**
 * Function signature matches {@link Win32HashMapKeyOrValueFunc}.
 */
static void
StaticHashMapJsonValueFreeOrAbort(_In_ void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    struct Win32JsonValue *value = keyOrValue;
    Win32JsonValueFreeDataOrAbort(value);  // _Inout_ struct Win32JsonValue *value
}

enum ObjectNodeType
{
    OBJECT_1_KEY = 1,
    OBJECT_2_COLON,
    OBJECT_3_VALUE,
    OBJECT_4_COMMA,
};

static void *
StaticHashMapKeyCopy(_In_ const void *keyOrValue)
{
    WIN32_ASSERT(NULL != keyOrValue);  // _In_ const bool assertResult

    const struct Win32WStr *srcWStr = keyOrValue;

    WIN32_ASSERT(srcWStr->flags == (WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_HEAP_ALLOC));  // _In_ const bool assertResult

    // Intentional: If both data and struct is heap allocated, then "steal" the pointer.
    // There is no need to copy (data and struct).
    return (void *) srcWStr;
}

/**
 * @param cx
 *        {@code cx->charIndex} should point to opening curly brace char: {@code L'{'}.
 *        Upon success, {@code cx->charIndex} will point to the next char after the closing curly brace char: {@code L'}'}.
 *
 * @return {@code true} if JSON object parsed correctly.
 *         Else, {@code false} and {@code cx->error} is set.
 */
static bool
StaticTryParseObject(_Inout_ struct Context        *cx,
                     _Out_   struct Win32JsonValue *outputValue)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputValue);  // _In_ const bool assertResult

    const wchar_t c0 = cx->jsonWStr->arr[cx->charIndex];
    WIN32_ASSERT(L'{' == c0);  // _In_ const bool assertResult

    // Skip past leading char: L'{'
    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                       +1);  // _In_    const signed int  delta

    enum ObjectNodeType nodeType = OBJECT_1_KEY;

    struct Win32HashMap *map =
        Win32HashMapCreate(WIN32_HASH_MAP_DEFAULT_CAPACITY,          // _In_ const size_t                            capacity
                           WIN32_HASH_MAP_UNLIMITED_CAPACITY,        // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,       // _In_ const double                            loadFactor
                           &Win32WStrHashMapKeyHash,                 // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &Win32WStrHashMapKeyIsEqual,              // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &StaticHashMapKeyCopy,                    // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &Win32WStrHashMapKeyOrValueFreeOrAbort);  // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    struct Win32JsonValue key = WIN32_JSON_VALUE_NULL;
    size_t keyBeginIndex = -1;  // Intentional: Invalid initial value
    wchar_t keyWChar0 = 0;

    for (;
         cx->charIndex < cx->jsonWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        if (false == StaticTryConsumeWhitespaceAndComments(cx))  // _Inout_ struct Context *cx
        {
            goto label_fail;
        }

        const wchar_t c = cx->jsonWStr->arr[cx->charIndex];

        if (OBJECT_1_KEY == nodeType)
        {
            // This branch will allow an empty object, or trailing comma after last key-value entry.
            if (L'}' == c)
            {
                goto label_done;
            }
            else if (L'"' == c)
            {
                keyBeginIndex = cx->charIndex;
                keyWChar0 = c;
                key = WIN32_JSON_VALUE_NULL;

                const bool b = StaticTryParseString(cx,                    // _Inout_ struct Context        *cx
                                                    L"object key string",  // _In_    const wchar_t         *nodeDesc
                                                    &key);                 // _Out_   struct Win32JsonValue *outputValue
                if (false == b)
                {
                    goto label_fail;
                }
            }
            else
            {
                StaticSetError(cx,                                                        // _Inout_ struct Context *cx
                               L"Char #%zu[%lc][0x%x]: Expected object key string (\")",  // _In_    const wchar_t  *format
                               1 + cx->charIndex, c, (int) c);                                // _In_    ...
                goto label_fail;
            }

            // Currently, cx->charIndex points to the first char after current JSON value.
            // Decrement by one to offset the impending increment by one at end of for loop iteration.
            StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                               -1);  // _In_    const signed int  delta

            nodeType = OBJECT_2_COLON;
            continue;
        }
        else if (OBJECT_2_COLON == nodeType)
        {
            if (L':' == c)
            {
                nodeType = OBJECT_3_VALUE;
                continue;
            }
            else {
                StaticSetError(cx,                              // _Inout_ struct Context *cx,
                                                                // _In_    const wchar_t  *format
                               L"Char #%zu[%lc][0x%x]: Expected colon (:) between object key and value",
                               1 + cx->charIndex, c, (int) c);  // _In_    ...
                goto label_fail;
            }
        }
        else if (OBJECT_3_VALUE == nodeType)
        {
            struct Win32JsonValue value = WIN32_JSON_VALUE_NULL;

            const bool b = StaticTryParseValue(cx,       // _Inout_ struct Context        *cx
                                               &value);  // _Out_   struct Win32JsonValue *outputValue
            if (false == b)
            {
                goto label_fail;
            }

            struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;
            struct Win32WStr *keyWStr = key.nullableValue;

            if (false == Win32HashMapTryPut(map,                                 // _In_  struct Win32HashMap                       *map
                                            keyWStr,                             // _In_  const void                                *key
                                            &value,                              // _In_  const void                                *nullableValue
                                            &StaticHashMapJsonValueCopy,         // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                            &StaticHashMapJsonValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                            &HASH_MAP_PUT_POLICY_FUNCTOR,        // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                            &errorWStr))                         // _Out_ struct Win32WStr                          *errorWStr

            {
                StaticSetError(cx,                                                                           // _Inout_ struct Context *cx
                               L"Char #%zu[%lc][0x%x]: Failed to put new JSON object entry: [%ls]: %ls",     // _In_    const wchar_t  *format
                               1 + keyBeginIndex, keyWChar0, (int) keyWChar0, keyWStr->arr, errorWStr.arr);  // _In_    ...

                Win32WStrFreeDataOrAbort(&errorWStr);  // _Inout_ struct Win32WStr *wstr

                goto label_fail;
            }

            key = WIN32_JSON_VALUE_NULL;  // explicit

            // Currently, cx->charIndex points to the first char after current JSON value.
            // Decrement by one to offset the impending increment by one at end of for loop iteration.
            StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                               -1);  // _In_    const signed int  delta

            nodeType = OBJECT_4_COMMA;
            continue;
        }
        else if (OBJECT_4_COMMA == nodeType)
        {
            if (L'}' == c)
            {
                goto label_done;
            }
            else if (L',' == c)
            {
                nodeType = OBJECT_1_KEY;
                continue;
            }
            else {
                StaticSetError(cx,                              // _Inout_ struct Context *cx
                                                                // _In_    const wchar_t  *format
                               L"Char #%zu[%lc][0x%x]: Expected comma (,) or end-of-object (}) after object value",
                               1 + cx->charIndex, c, (int) c);  // _In_    ...
                goto label_fail;
            }
        }
        else {
            WIN32_ASSERTF(false,                                         // _In_ const bool     assertResult
                          L"Internal error: Unknown enum NodeType: %d",  // _In_ const wchar_t *format
                          nodeType);                                     // _In_ ...
        }
    }

    StaticSetError(cx,                  // _Inout_ struct Context *cx,
                   L"Char #%zu: Unexpected end of input: Failed to find end-of-object (})",  // _In_    const wchar_t  *format
                   1 + cx->charIndex);  // _In_    ...
    goto label_fail;

label_done:
    true;  // empty statement after a label

    // Skip past trailing char: L'}'
    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                       +1);  // _In_    const signed int  delta

    outputValue->valueType     = WIN32_JSON_VALUE_TYPE_OBJECT;
    outputValue->nullableValue = map;

    return true;

label_fail:
    true;  // empty statement after a label

    if (NULL != key.nullableValue)
    {
        struct Win32WStr *keyWStr = key.nullableValue;
        Win32WStrFreeOrAbort(&keyWStr);  // _Inout struct Win32WStr **wstr
    }

    Win32HashMapFreeOrAbort(&map);  // _In_ struct Win32HashMap **map

    return false;
}

enum ArrayNodeType
{
    ARRAY_1_VALUE = 1,
    ARRAY_2_COMMA,
};

/**
 * @param cx
 *        {@code cx->charIndex} must point to opening square bracket char: {@code L'['}.
 *        Upon success, {@code cx->charIndex} will point to the next char after the closing square bracket char: {@code L']'}.
 *
 * @return {@code true} if JSON array parsed correctly.
 *         Else, {@code false} and {@code cx->error} is set.
 */
static bool
StaticTryParseArray(_Inout_ struct Context        *cx,
                    _Out_   struct Win32JsonValue *outputValue)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputValue);  // _In_ const bool assertResult

    const wchar_t c0 = cx->jsonWStr->arr[cx->charIndex];
    WIN32_ASSERT(L'[' == c0);  // _In_ const bool assertResult

    // Skip past leading char: L'['
    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                       +1);  // _In_    const signed int  delta

    enum ArrayNodeType nodeType = ARRAY_1_VALUE;

    struct Win32JsonValueArr *valueArr = Win32CAllocOrAbort(1,                                  // _In_ const size_t numItem
                                                            sizeof(struct Win32JsonValueArr));  // _In_ const size_t sizeOfEachItem
    for (;
         cx->charIndex < cx->jsonWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        if (false == StaticTryConsumeWhitespaceAndComments(cx))  // _Inout_ struct Context *cx
        {
            goto label_fail;
        }

        const wchar_t c = cx->jsonWStr->arr[cx->charIndex];

        if (ARRAY_1_VALUE == nodeType)
        {
            // This branch will allow an empty array, or trailing comma after last value.
            if (L']' == c)
            {
                goto label_done;
            }

            struct Win32JsonValue value = WIN32_JSON_VALUE_NULL;

            if (false == StaticTryParseValue(cx,       // _Inout_ struct Context        *cx
                                             &value))  // _Out_   struct Win32JsonValue *outputValue
            {
                goto label_fail;
            }

            Win32JsonValueArrAppend(valueArr,  // _Inout_ struct Win32JsonValueArr    *arr
                                    &value);   // _In_    const struct Win32JsonValue *value

            // Currently, cx->charIndex points to the first char after current JSON value.
            // Decrement by one to offset the impending increment by one at end of for loop iteration.
            StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                               -1);  // _In_    const signed int  delta

            nodeType = ARRAY_2_COMMA;
            continue;
        }
        else if (ARRAY_2_COMMA == nodeType)
        {
            if (L']' == c)
            {
                goto label_done;
            }
            else if (L',' == c)
            {
                nodeType = ARRAY_1_VALUE;
                continue;
            }
            else {
                StaticSetError(cx,                              // _Inout_ struct Context *cx,
                                                                // _In_    const wchar_t  *format
                               L"Char #%zu[%lc][0x%x]: Expected comma (,) or end-of-array (]) after array value",
                               1 + cx->charIndex, c, (int) c);  // _In_    ...
                goto label_fail;
            }
        }
        else {
            WIN32_ASSERTF(false,                                         // _In_ const bool     assertResult
                          L"Internal error: Unknown enum NodeType: %d",  // _In_ const wchar_t *format
                          nodeType);                                     // _In_ ...
        }
    }

    StaticSetError(cx,                  // _Inout_ struct Context *cx,
                                        // _In_    const wchar_t  *format
                   L"Char #%zu: Unexpected end of input: Failed to find end-of-array (])",
                   1 + cx->charIndex);  // _In_    ...
    goto label_fail;

label_done:
    true;  // empty statement after a label

    // Skip past trailing char: L']'
    StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                       +1);  // _In_    const signed int  delta

    outputValue->valueType     = WIN32_JSON_VALUE_TYPE_ARRAY;
    outputValue->nullableValue = valueArr;

    return true;

label_fail:
    true;  // empty statement after a label

    Win32JsonValueArrFreeDataOrAbort(valueArr);  // _Inout_ struct Win32JsonValueArr *arr

    return false;
}

/**
 * @param cx
 *        {@code cx->charIndex} must point to first char of token.
 *        Upon success, {@code cx->charIndex} will point to the next char after the parsed token.
 *
 * @param valueType
 *        {@link WIN32_JSON_VALUE_TYPE_NULL} or {@link WIN32_JSON_VALUE_TYPE_BOOL}
 *
 * @param tokenWStr
 *        JSON token to parse, e.g., {@code L"null", L"true", or L"false"}.
 *        See: {@link TOKEN_NULL}, {@link TOKEN_TRUE}, {@link TOKEN_FALSE}
 *
 * @return {@code true} if JSON token parsed correctly.
 *         Else, {@code false} and {@code cx->error} is <b>NOT</b> set.
 */
static bool
StaticTryParseNullOrBool(_In_  struct Context                *cx,
                         _In_  const enum Win32JsonValueType  valueType,
                         _In_  const struct Win32WStr        *tokenWStr,
                         _Out_ struct Win32JsonValue         *outputValue)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult

    WIN32_ASSERTF(WIN32_JSON_VALUE_TYPE_NULL == valueType || WIN32_JSON_VALUE_TYPE_BOOL == valueType,              // _In_ const bool     assertResult
                  L"WIN32_JSON_VALUE_TYPE_NULL:%d == valueType:%d || WIN32_JSON_VALUE_TYPE_BOOL:%d == valueType",  // _In_ const wchar_t *format
                  WIN32_JSON_VALUE_TYPE_NULL, valueType, WIN32_JSON_VALUE_TYPE_BOOL);                              // _In_ ...

    WIN32_ASSERT(NULL != tokenWStr);  // _In_ const bool assertResult
    WIN32_ASSERT(0 != tokenWStr->len);  // _In_ const bool assertResult
    WIN32_ASSERT((WIN32_WSTR_DATA_CONST_LITERAL | WIN32_WSTR_STRUCT_STACK_ALLOC) == tokenWStr->flags);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputValue);  // _In_ const bool assertResult

    size_t matchCharCount = 0;
    size_t inputIndex = cx->charIndex;

    for (size_t i = 0;
         i < tokenWStr->len && inputIndex < cx->jsonWStr->len;
         ++i, ++inputIndex)
    {
        const wchar_t c1 = tokenWStr->arr[i];
        const wchar_t c2 = cx->jsonWStr->arr[inputIndex];

        if (c1 != c2)
        {
            goto label_fail;
        }
        ++matchCharCount;
    }

    if (matchCharCount != tokenWStr->len)
    {
        goto label_fail;
    }

    outputValue->valueType = valueType;

    if (WIN32_JSON_VALUE_TYPE_NULL == valueType)
    {
        outputValue->nullableValue = NULL;
    }
    else if (WIN32_JSON_VALUE_TYPE_BOOL == valueType)
    {
        // 't' for "true"
        if (L't' == tokenWStr->arr[0])
        {
            outputValue->nullableValue = (void *) &WIN32_JSON_VALUE_BOOL_TRUE;
        }
        else {
            outputValue->nullableValue = (void *) &WIN32_JSON_VALUE_BOOL_FALSE;
        }
    }
    else {
        WIN32_ASSERTF(WIN32_JSON_VALUE_TYPE_NULL == valueType || WIN32_JSON_VALUE_TYPE_BOOL == valueType,
                      L"WIN32_JSON_VALUE_TYPE_NULL:%d == valueType:%d || WIN32_JSON_VALUE_TYPE_BOOL:%d == valueType",
                      WIN32_JSON_VALUE_TYPE_NULL, valueType, WIN32_JSON_VALUE_TYPE_BOOL);
    }

    StaticCharIndexInc(cx,               // _Inout_ struct Context   *cx
                       tokenWStr->len);  // _In_    const signed int  delta
    return true;

label_fail:
    true;  // empty statement after a label

    const wchar_t c0 = cx->jsonWStr->arr[cx->charIndex];
    StaticSetError(cx,                                                     // _Inout_ struct Context *cx
                   L"Char #%zu[%lc][0x%x]: Failed to parse token: [%ls]",  // _In_    const wchar_t  *format
                   1 + cx->charIndex, c0, (int) c0, tokenWStr->arr);       // _In_    ...
    return false;
}

static bool
StaticTryParseValue(_Inout_ struct Context        *cx,
                    _Out_   struct Win32JsonValue *outputValue)
{
    WIN32_ASSERT(NULL != cx);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != outputValue);  // _In_ const bool assertResult

    for (;
         cx->charIndex < cx->jsonWStr->len;
         StaticCharIndexInc(cx,   // _Inout_ struct Context   *cx
                            +1))  // _In_    const signed int  delta
    {
        if (false == StaticTryConsumeWhitespaceAndComments(cx))  // _Inout_ struct Context *cx
        {
            return false;
        }

        const wchar_t c = cx->jsonWStr->arr[cx->charIndex];
        if (L'{' == c)
        {
            const bool x = StaticTryParseObject(cx,            // _Inout_ struct Context        *cx
                                                outputValue);  // _Out_   struct Win32JsonValue *outputValue
            return x;
        }
        else if (L'[' == c)
        {
            const bool x = StaticTryParseArray(cx,            // _Inout_ struct Context        *cx
                                               outputValue);  // _Out_   struct Win32JsonValue *outputValue
            return x;
        }
        else if (L'n' == c)
        {
            const bool x = StaticTryParseNullOrBool(cx,                          // _In_  const struct Context          *cx
                                                    WIN32_JSON_VALUE_TYPE_NULL,  // _In_  const enum Win32JsonValueType  valueType
                                                    &TOKEN_NULL,                 // _In_  const Win32WStr               *tokenWStr
                                                    outputValue);                // _Out_ struct Win32JsonValue         *outputValue
            return x;
        }
        else if (L't' == c)
        {
            const bool x = StaticTryParseNullOrBool(cx,                          // _In_ const struct Context          *cx
                                                    WIN32_JSON_VALUE_TYPE_BOOL,  // _In_ const enum Win32JsonValueType  valueType
                                                    &TOKEN_TRUE,                 // _In_ const Win32WStr               *tokenWStr
                                                    outputValue);                // _Out_ struct Win32JsonValue        *outputValue
            return x;
        }
        else if (L'f' == c)
        {
            const bool x = StaticTryParseNullOrBool(cx,                          // _In_  const struct Context          *cx
                                                    WIN32_JSON_VALUE_TYPE_BOOL,  // _In_  const enum Win32JsonValueType  valueType
                                                    &TOKEN_FALSE,                // _In_  const Win32WStr               *tokenWStr
                                                    outputValue);                // _Out_ struct Win32JsonValue         *outputValue
            return x;
        }
        else if (L'"' == c)
        {
            const bool x = StaticTryParseString(cx,            // _Inout_ struct Context        *cx
                                                L"string",     // _In_    const wchar_t         *nodeDesc
                                                outputValue);  // _Out_   struct Win32JsonValue *outputValue
            return x;
        }
        else if (L'-' == c || (c >= L'0' && c <= L'9'))
        {
            const bool x = StaticTryParseNumber(cx,            // _Inout_ struct Context        *cx
                                                outputValue);  // _Out_   struct Win32JsonValue *outputValue
            return x;
        }
        else
        {
            StaticSetError(cx,                                                            // _Inout_ struct Context *cx
                           L"Char #%zu[%lc][0x%x]: Unexpected input when parsing value",  // _In_    const wchar_t  *format
                           1 + cx->charIndex, c, (int) c);                                // _In_    ...
            return false;
        }
    }

    StaticSetError(cx,              // _Inout_ struct Context *cx
                                    // _In_    const wchar_t  *format
                   L"Char #%zu: Unexpected end-of-input when parsing value",
                   cx->charIndex);  // _In_    ...
    return false;
}

bool
Win32JsonTryParseText(_In_  const struct Win32WStr *jsonWStr,
                      _Out_ struct Win32JsonValue  *rootValue,
                      _Out_ struct Win32JsonError  *error)
{
    Win32WStrAssertValid(jsonWStr);  // _In_ const struct Win32WStr *wstr
    WIN32_ASSERT(0 != jsonWStr->len);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != rootValue);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != error);  // _In_ const bool assertResult

    bool result = true;

    struct Context cx = {
        .jsonWStr    = jsonWStr,
        .error       = error,
        .charIndex   = 0,
        .lineNum     = 1,
        .columnNum   = 1,
        .wstrBuilder = WIN32_WSTR_BUILDER_EMPTY,
    };

    if (false == StaticTryParseValue(&cx,         // _Inout_ struct Context        *cx
                                     rootValue))  // _Out_   struct Win32JsonValue *outputValue
    {
        result = false;
        goto label_done;
    }

    if (cx.charIndex < jsonWStr->len)
    {
        if (false == StaticTryConsumeWhitespaceAndComments(&cx))  // _Inout_ struct Context *cx
        {
            result = false;
            goto label_done;
        }

        if (cx.charIndex < jsonWStr->len)
        {
            const wchar_t c = cx.jsonWStr->arr[cx.charIndex];
            StaticSetError(&cx,                                              // _Inout_ struct Context *cx
                           L"Char #%zu[%lc]: Unexpected second root value",  // _In_    const wchar_t  *format
                           cx.charIndex + 1, c);                             // _In_    ...
            result = false;
            goto label_done;
        }
    }

label_done:
    true;  // empty statement after a label

    Win32WStrBuilderFreeDataOrAbort(&cx.wstrBuilder);  // _Inout_ struct Win32WStrBuilder *b

    return result;
}

static void
StaticDebugValueToWCharArr(_In_    const struct Win32JsonValue *value,
                           _Inout_ struct Win32WStrBuilder     *wstrB)
{
    WIN32_ASSERT(NULL != value);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != wstrB);  // _In_ const bool assertResult

    switch (value->valueType)
    {
        case WIN32_JSON_VALUE_TYPE_OBJECT:
        {
            WIN32_ASSERT(NULL != value->nullableValue);  // _In_ const bool assertResult

            Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                        L'{');  // _In_    const wchar_t            ch

            struct Win32HashMap *map = value->nullableValue;

            struct Win32HashMapIter iter = Win32HashMapCreateIter(map);  // _In_ const struct Win32HashMap *map
            const struct Win32JsonValue *entryKey = NULL;
            struct Win32JsonValue *entryValue = NULL;

            size_t entryIndex = 0;
            while (true == Win32HashMapIterTryNext(&iter,                      // _In_  struct Win32HashMapIterator  *iter
                                                   (const void **) &entryKey,  // _Out_ const void                  **key
                                                   (void **) &entryValue))     // _Out_ void                        **nullableValue
            {
                if (entryIndex > 0)
                {
                    Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                                L',');  // _In_    const wchar_t            ch
                }
                ++entryIndex;

                Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                            L'"');  // _In_    const wchar_t            ch

                const struct Win32WStr *wstr = entryKey->nullableValue;

                Win32WStrBuilderAppendWStr(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                           wstr);  // _In_    const struct Win32WStr  *wstr

                Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                            L'"');  // _In_    const wchar_t            ch

                Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                            L':');  // _In_    const wchar_t            ch

                StaticDebugValueToWCharArr(entryValue,  // _In_    const struct Win32JsonValue *value
                                           wstrB);      // _Inout_ struct Win32WStrBuilder     *wstrB
            }

            Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                        L'}');  // _In_    const wchar_t            ch
            break;
        }
        case WIN32_JSON_VALUE_TYPE_ARRAY:
        {
            WIN32_ASSERT(NULL != value->nullableValue);  // _In_ const bool assertResult

            Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                        L'[');  // _In_    const wchar_t            ch

            struct Win32JsonValueArr *arr = value->nullableValue;

            for (size_t i = 0; i < arr->len; ++i)
            {
                if (i > 0)
                {
                    Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                                L',');  // _In_    const wchar_t            ch
                }

                struct Win32JsonValue *item = arr->arr + i;

                StaticDebugValueToWCharArr(item,    // _In_    const struct Win32JsonValue *value
                                           wstrB);  // _Inout_ struct Win32WStrBuilder     *wstrB
            }

            Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                        L']');  // _In_    const wchar_t            ch
            break;
        }
        case WIN32_JSON_VALUE_TYPE_NULL:
        {
            WIN32_ASSERT(NULL == value->nullableValue);  // _In_ const bool assertResult

            Win32WStrBuilderAppendWStr(wstrB,         // _Inout_ struct Win32WStrBuilder *b
                                       &TOKEN_NULL);  // _In_    const struct Win32WStr  *wstr
            break;
        }
        case WIN32_JSON_VALUE_TYPE_BOOL:
        {
            WIN32_ASSERT(NULL != value->nullableValue);  // _In_ const bool assertResult

            bool *b = value->nullableValue;

            const struct Win32WStr *boolWStr = *b ? &TOKEN_TRUE : &TOKEN_FALSE;

            Win32WStrBuilderAppendWStr(wstrB,      // _Inout_ struct Win32WStrBuilder *b
                                       boolWStr);  // _In_    const struct Win32WStr  *wstr
            break;
        }
        case WIN32_JSON_VALUE_TYPE_STRING:
        {
            WIN32_ASSERT(NULL != value->nullableValue);  // _In_ const bool assertResult

            struct Win32WStr *wstr = value->nullableValue;

            Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                        L'"');  // _In_    const wchar_t            ch

            Win32WStrBuilderAppendWStr(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                       wstr);  // _In_    const struct Win32WStr  *wstr

            Win32WStrBuilderAppendWChar(wstrB,  // _Inout_ struct Win32WStrBuilder *b
                                        L'"');  // _In_    const wchar_t            ch
            break;
        }
        case WIN32_JSON_VALUE_TYPE_NUMBER:
        {
            WIN32_ASSERT(NULL != value->nullableValue);  // _In_ const bool assertResult

            double *val = value->nullableValue;

            wchar_t buf[1024] = {0};
            // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/sprintf-sprintf-l-swprintf-swprintf-l-swprintf-l?view=msvc-180
            const int wcharCount = swprintf(buf,          // wchar_t *buffer
                                            sizeof(buf),  // size_t count
                                            L"%.17f",     // const wchar_t *format
                                            *val);        // ...
            const struct Win32WStr wstr = {
                .arr   = buf,
                .len   = wcharCount,
                .flags = WIN32_WSTR_DATA_STACK_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC,
            };

            Win32WStrBuilderAppendWStr(wstrB,   // _Inout_ struct Win32WStrBuilder *b
                                       &wstr);  // _In_    const struct Win32WStr  *wstr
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

wchar_t *
Win32JsonDebugValueToWCharArr(_In_ const struct Win32JsonValue *value)
{
    WIN32_ASSERT(NULL != value);  // _In_ const bool assertResult

    struct Win32WStrBuilder wstrB = WIN32_WSTR_BUILDER_EMPTY;

    StaticDebugValueToWCharArr(value,    // _In_    const struct Win32JsonValue *value
                               &wstrB);  // _Inout_ struct Win32WStrBuilder     *wstrB
    return wstrB.arr;
}

