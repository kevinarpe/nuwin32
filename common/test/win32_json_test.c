#include "win32_json.h"
#include "win32_assert.h"
#include "win32_hash_map.h"
#include "win32_json_value_arr.h"
#include <stdio.h>
#include "test_assert.inc"

static void
TestWin32JsonTryParseText()
{
    puts("TestWin32JsonTryParseText");

    const struct Win32WStr inputWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"\"abc\"");
    struct Win32JsonValue rootValue  = WIN32_JSON_VALUE_NULL;
    struct Win32JsonError error      = WIN32_JSON_ERROR_EMPTY;

    assert(true == Win32JsonTryParseText(&inputWStr,  // _In_  const struct Win32WStr *inputWStr
                                         &rootValue,  // _Out_ struct Win32JsonValue  *rootValue
                                         &error));    // _Out_ struct Win32JsonError  *error

    assert(WIN32_JSON_VALUE_TYPE_STRING == rootValue.valueType);
    const struct Win32WStr *wstr = rootValue.nullableValue;
    assert(0 == Win32WStrCmp(wstr, &WIN32_WSTR_FROM_CONST_LITERAL(L"abc")));

    Win32JsonValueFreeDataOrAbort(&rootValue);  // _Inout_ struct Win32JsonValue *value
    __attribute__((unused)) int dummy = 1;
}

static void
TestWin32JsonTryParseText2()
{
    puts("TestWin32JsonTryParseText2");

    const struct Win32WStr inputWStr = WIN32_WSTR_FROM_CONST_LITERAL(
L"   \n"
L"    # comment\n"
L"  \"abc\"   \n"
L" // comment  \n"
L"  // comment 2 \n"
L" \n"
L" \n"
L" ");
    struct Win32JsonValue rootValue  = WIN32_JSON_VALUE_NULL;
    struct Win32JsonError error      = WIN32_JSON_ERROR_EMPTY;

    assert(true == Win32JsonTryParseText(&inputWStr,  // _In_  const struct Win32WStr *inputWStr
                                         &rootValue,  // _Out_ struct Win32JsonValue  *rootValue
                                         &error));    // _Out_ struct Win32JsonError  *error

    assert(WIN32_JSON_VALUE_TYPE_STRING == rootValue.valueType);

    const struct Win32WStr *wstr = rootValue.nullableValue;
    assert(0 == Win32WStrCmp(wstr, &WIN32_WSTR_FROM_CONST_LITERAL(L"abc")));

    Win32JsonValueFreeDataOrAbort(&rootValue);  // _Inout_ struct Win32JsonValue *value
    __attribute__((unused)) int dummy = 1;
}

static void
TestWin32JsonTryParseText3()
{
    puts("TestWin32JsonTryParseText3");

    // Missing leading L'"'
    const struct Win32WStr inputWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"abc\"");
    struct Win32JsonValue rootValue  = WIN32_JSON_VALUE_NULL;
    struct Win32JsonError error      = WIN32_JSON_ERROR_EMPTY;

    assert(false == Win32JsonTryParseText(&inputWStr,  // _In_  const struct Win32WStr *inputWStr
                                          &rootValue,  // _Out_ struct Win32JsonValue  *rootValue
                                          &error));    // _Out_ struct Win32JsonError  *error

    assert(0 == Win32WStrCmp(&error.wstr, &WIN32_WSTR_FROM_CONST_LITERAL(L"Char #1[a][0x61]: Unexpected input when parsing value")));
    __attribute__((unused)) int dummy = 1;
}

static void
TestWin32JsonTryParseText4()
{
    puts("TestWin32JsonTryParseText4");

    // Dangling trailing start Java-doc style comment
    const struct Win32WStr inputWStr = WIN32_WSTR_FROM_CONST_LITERAL(
L"\"abc\"\n"
L"\\");
    struct Win32JsonValue rootValue  = WIN32_JSON_VALUE_NULL;
    struct Win32JsonError error      = WIN32_JSON_ERROR_EMPTY;

    assert(false == Win32JsonTryParseText(&inputWStr,  // _In_  const struct Win32WStr *inputWStr
                                          &rootValue,  // _Out_ struct Win32JsonValue  *rootValue
                                          &error));    // _Out_ struct Win32JsonError  *error

    assert(0 == Win32WStrCmp(&error.wstr, &WIN32_WSTR_FROM_CONST_LITERAL(L"Char #7[\\]: Unexpected second root value")));
    __attribute__((unused)) int dummy = 1;
}

static void
TestWin32JsonTryParseText5()
{
    puts("TestWin32JsonTryParseText5");

    const struct Win32WStr inputWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"{\"abc\":123.456, \"def\":[123, \"ghi\"], \"j\" : null, \"k\": true, \"l\" : false, \"m\": \"xyz\", \"n\"  :  {}  ,  \"o\"   :    {  \"123\"  :  456.7890123   , \"456\"   : true }}");
    struct Win32JsonValue rootValue  = WIN32_JSON_VALUE_NULL;
    struct Win32JsonError error      = WIN32_JSON_ERROR_EMPTY;

    assert(true == Win32JsonTryParseText(&inputWStr,  // _In_  const struct Win32WStr *inputWStr
                                         &rootValue,  // _Out_ struct Win32JsonValue  *rootValue
                                         &error));    // _Out_ struct Win32JsonError  *error

    assert(WIN32_JSON_VALUE_TYPE_OBJECT == rootValue.valueType);
    const struct Win32HashMap *map = rootValue.nullableValue;

    struct Win32HashMapIter iter = Win32HashMapCreateIter(map);  // _In_ const struct Win32HashMap *map
    const struct Win32WStr *key = NULL;
    struct Win32JsonValue *nullableValue = NULL;

    while (true == Win32HashMapIterTryNext(&iter,                      // _In_  struct Win32HashMapIterator *iter
                                           (const void **) &key,       // _Out_ const void **key
                                           (void **) &nullableValue))  // _Out_ void **nullableValue
    {
        printf("Hash map key=L\"%ls\"\n", key->arr);
        assert(NULL != nullableValue);
        if (WIN32_JSON_VALUE_TYPE_NULL == nullableValue->valueType)
        {
            assert(NULL == nullableValue->nullableValue);
        }
        else {
            assert(NULL != nullableValue->nullableValue);
        }

        if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"abc")))
        {
            assert(WIN32_JSON_VALUE_TYPE_NUMBER == nullableValue->valueType);
            const double *dblVal = nullableValue->nullableValue;
            AssertDoubleEqual("%.17f",     // const char   *valFormat
                              "actual",    // const char   *leftDesc
                              *dblVal,     // const double  leftVal
                              "expected",  // const char   *rightDesc
                              123.456,     // const double  rightVal
                              1e-12,       // const double  relativeTolerance
                              1e-15);      // const double  absoluteTolerance
        }
        else if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"def")))
        {
            assert(WIN32_JSON_VALUE_TYPE_ARRAY == nullableValue->valueType);
            const struct Win32JsonValueArr *jsonValArr = nullableValue->nullableValue;
            assert(2 == jsonValArr->len);

            const struct Win32JsonValue *jsonVal0 = jsonValArr->arr + 0;
            assert(WIN32_JSON_VALUE_TYPE_NUMBER == jsonVal0->valueType);
            assert(NULL != jsonVal0->nullableValue);
            const double *val0 = jsonVal0->nullableValue;
            AssertDoubleEqual("%.17f",     // const char   *valFormat
                              "actual",    // const char   *leftDesc
                              *val0,       // const double  leftVal
                              "expected",  // const char   *rightDesc
                              123,         // const double  rightVal
                              1e-12,       // const double  relativeTolerance
                              1e-15);      // const double  absoluteTolerance

            const struct Win32JsonValue *jsonVal1 = jsonValArr->arr + 1;
            assert(WIN32_JSON_VALUE_TYPE_STRING == jsonVal1->valueType);
            assert(NULL != jsonVal1->nullableValue);
            const struct Win32WStr *val1 = jsonVal1->nullableValue;
            assert(0 == Win32WStrCmp(val1, &WIN32_WSTR_FROM_CONST_LITERAL(L"ghi")));
        }
        else if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"j")))
        {
            assert(WIN32_JSON_VALUE_TYPE_NULL == nullableValue->valueType);
            assert(NULL == nullableValue->nullableValue);
        }
        else if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"k")))
        {
            assert(WIN32_JSON_VALUE_TYPE_BOOL == nullableValue->valueType);
            assert(NULL != nullableValue->nullableValue);
            const bool *b = nullableValue->nullableValue;
            assert(true == *b);
        }
        else if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"l")))
        {
            assert(WIN32_JSON_VALUE_TYPE_BOOL == nullableValue->valueType);
            assert(NULL != nullableValue->nullableValue);
            const bool *b = nullableValue->nullableValue;
            assert(false == *b);
        }
        else if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"m")))
        {
            assert(WIN32_JSON_VALUE_TYPE_STRING == nullableValue->valueType);
            assert(NULL != nullableValue->nullableValue);
            const struct Win32WStr *s = nullableValue->nullableValue;
            assert(0 == Win32WStrCmp(s, &WIN32_WSTR_FROM_CONST_LITERAL(L"xyz")));
        }
        else if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"n")))
        {
            assert(WIN32_JSON_VALUE_TYPE_OBJECT == nullableValue->valueType);
            assert(NULL != nullableValue->nullableValue);
            const struct Win32HashMap *m = nullableValue->nullableValue;
            const size_t size = Win32HashMapGetSize(m);  // _In_ struct Win32HashMap *map
            assert(0 == size);
        }
        else if (0 == Win32WStrCmp(key, &WIN32_WSTR_FROM_CONST_LITERAL(L"o")))
        {
            assert(WIN32_JSON_VALUE_TYPE_OBJECT == nullableValue->valueType);
            assert(NULL != nullableValue->nullableValue);
            const struct Win32HashMap *m = nullableValue->nullableValue;

            struct Win32HashMapIter iter2 = Win32HashMapCreateIter(m);  // _In_ const struct Win32HashMap *map
            const struct Win32WStr *key2 = NULL;
            struct Win32JsonValue *nullableValue2 = NULL;

            while (true == Win32HashMapIterTryNext(&iter2,                      // _In_  struct Win32HashMapIterator *iter
                                                   (const void **) &key2,       // _Out_ const void **key
                                                   (void **) &nullableValue2))  // _Out_ void **nullableValue
            {
                printf("o: Hash map key=L\"%ls\"\n", key2->arr);
                assert(NULL != nullableValue2);
                assert(NULL != nullableValue2->nullableValue);
                // {  \"123\"  :  456.7890123   , \"456\"   : true }
                if (0 == Win32WStrCmp(key2, &WIN32_WSTR_FROM_CONST_LITERAL(L"123")))
                {
                    assert(WIN32_JSON_VALUE_TYPE_NUMBER == nullableValue2->valueType);
                    assert(NULL != nullableValue2->nullableValue);
                    const double *dblVal = nullableValue2->nullableValue;
                    AssertDoubleEqual("%.17f",      // const char   *valFormat
                                      "actual",     // const char   *leftDesc
                                      *dblVal,      // const double  leftVal
                                      "expected",   // const char   *rightDesc
                                      456.7890123,  // const double  rightVal
                                      1e-12,        // const double  relativeTolerance
                                      1e-15);       // const double  absoluteTolerance
                }
                else if (0 == Win32WStrCmp(key2, &WIN32_WSTR_FROM_CONST_LITERAL(L"456")))
                {
                    assert(WIN32_JSON_VALUE_TYPE_BOOL == nullableValue2->valueType);
                    assert(NULL != nullableValue2->nullableValue);
                    const bool *b = nullableValue2->nullableValue;
                    assert(true == *b);
                }
                else {
                    WIN32_ASSERTF(false,                     // _In_ const bool     assertResult
                                  L"o: Unexpected key: [%ls]",  // _In_ const wchar_t *format
                                  key->arr);                 // _In_ ...
                }
            }
        }
        else {
            WIN32_ASSERTF(false,                     // _In_ const bool     assertResult
                          L"Unexpected key: [%ls]",  // _In_ const wchar_t *format
                          key->arr);                 // _In_ ...

        }
    }

    Win32JsonValueFreeDataOrAbort(&rootValue);  // _Inout_ struct Win32JsonValue *value
    __attribute__((unused)) int dummy = 1;
}

// Ref: https://stackoverflow.com/a/13872211/257299
// Ref: https://docs.microsoft.com/en-us/windows/win32/learnwin32/winmain--the-application-entry-point
int WINAPI
wWinMain(__attribute__((unused)) HINSTANCE hInstance,      // The operating system uses this value to identify the executable (EXE) when it is loaded in memory.
         __attribute__((unused)) HINSTANCE hPrevInstance,  // ... has no meaning. It was used in 16-bit Windows, but is now always zero.
         __attribute__((unused)) PWSTR     lpCmdLine,      // ... contains the command-line arguments as a Unicode string.
         __attribute__((unused)) int       nCmdShow)       // ... is a flag that says whether the main application window will be minimized, maximized, or shown normally.
{
    // Ref: https://docs.microsoft.com/en-us/cpp/c-runtime-library/reference/set-error-mode?view=msvc-170
    _set_error_mode(_OUT_TO_STDERR);  // assert to STDERR

    TestWin32JsonTryParseText();
    TestWin32JsonTryParseText2();
    TestWin32JsonTryParseText3();
    TestWin32JsonTryParseText4();
    TestWin32JsonTryParseText5();

    return 0;
}

