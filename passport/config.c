/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Passport.
 * NuWin32/Passport is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "config.h"
#include "win32_assert.h"
#include "win32_json.h"
#include "win32_wstr_file_read.h"
#include "win32_hash_map.h"
#include "win32_json_value_arr.h"
#include "win32_log.h"

// extern
const struct Config CONFIG_EMPTY =
    {
        // Intentional: Cannot use WIN32_SHORTCUT_KEY_ARR_EMPTY here
        // because cannot use another extern value when init'ing an extern value.
        .shortcutKeyArr = { .arr = NULL, .len = 0, },
        // Intentional: Cannot use CONFIG_ENTRY_ARR_EMPTY here.
        .configEntryArr = { .arr = NULL, .len = 0, },
    };

void
ConfigFreeDataOrAbort(_Inout_ struct Config *config)
{
    WIN32_ASSERT(NULL != config);

    Win32ShortcutKeyArrFreeDataOrAbort(&config->shortcutKeyArr);  // _Inout_ struct Win32ShortcutKeyArr *arr
    ConfigEntryArrFreeDataOrAbort(&config->configEntryArr);  // _Inout_ struct ConfigEntryArr *arr
}

static const struct Win32WStr KEY_SHORTCUT_KEYS_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(L"shortcut_keys");

static const struct Win32WStr KEY_ENTRIES_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(L"entries");

static const struct Win32WStr KEY_USERNAME_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(L"username");

static const struct Win32WStr KEY_PASSWORD_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(L"password");

static const struct Win32WStr KEY_COMMENT_WSTR = WIN32_WSTR_FROM_CONST_LITERAL(L"comment");

bool
ConfigTryParseFile(_In_  const struct Win32WStr *filePathWStr,
                   _Out_ struct Config          *config,
                   _Out_ struct Win32WStr       *errorWStr)
{
    Win32WStrAssertValid(filePathWStr);  // const struct Win32WStr *wstr
    WIN32_ASSERT(NULL != config);  // _In_ const bool assertResult
    Win32WStrAssertValid(errorWStr);  // const struct Win32WStr *wstr

    *config = CONFIG_EMPTY;
    bool result = false;
    struct Win32WStr configWStr = WIN32_WSTR_EMPTY;
    struct Win32JsonValue rootValue = WIN32_JSON_VALUE_NULL;
    struct Win32JsonError jsonError = WIN32_JSON_ERROR_EMPTY;
    struct Win32HashMap *nullableRootMap = NULL;
    struct Win32WStr errorWStr2 = WIN32_WSTR_EMPTY;

    if (false == Win32WStrFileReadTry(filePathWStr,  // _In_  const struct Win32WStr *filePathWStr
                                      CP_UTF8,       // _In_  const UINT              win32CodePage
                                      &configWStr,   // _Out_ struct Win32WStr       *destWStr
                                      errorWStr))    // _Out_ struct Win32WStr       *errorWStr
    {
        goto label_cleanup;
    }

    if (false == Win32JsonTryParseText(&configWStr,  // _In_  const struct Win32WStr *inputWStr
                                       &rootValue,   // _Out_ struct Win32JsonValue  *rootValue
                                       &jsonError))  // _Out_ struct Win32JsonError  *error
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse JSON from file [%ls]: Error at char #%zu[%lc][0x%x] (line/col: %zu/%zu): [%ls]",
                                     // _In_    ...
                         filePathWStr->arr, 1 + jsonError.charIndex, configWStr.arr + jsonError.charIndex, configWStr.arr + jsonError.charIndex,
                         jsonError.lineNum, jsonError.columnNum, jsonError.wstr.arr);
        goto label_cleanup;
    }

    if (WIN32_JSON_VALUE_TYPE_OBJECT != rootValue.valueType)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse JSON from file [%ls]: Expected root value as object, but found: %ls",
                                     // _In_    ...
                         filePathWStr->arr,
                         Win32JsonValueTypeToWStr(rootValue.valueType)->arr);  // const enum Win32JsonValueType e
        goto label_cleanup;
    }

    /*
{
    # One or more shortcut keys
    "shortcut_keys": [ "Ctrl+Shift+Alt+P", "Ctrl+Shift+Alt+Q", ... ],

    "entries": [
        {
            "username": "username",
            "password": "password",
            "comment":  "comment"
        },
        {
            "username": "username2",
            "password": "password2",
            "comment":  "comment2"
        },
        ...
    ]
}
    */
    nullableRootMap = rootValue.nullableValue;

    // @Nullable
    struct Win32JsonValue *shortcutKeysJsonArrVal =
        Win32HashMapTryGetValueByKey(nullableRootMap,           // _In_ const struct Win32HashMap *map
                                     &KEY_SHORTCUT_KEYS_WSTR);  // _In_ const void                *key
    if (NULL == shortcutKeysJsonArrVal)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                       // _In_    const wchar_t    *format
                         L"Failed to parse JSON from file [%ls]: Failed to find root key [%ls]",
                                       // _In_    ...
                         filePathWStr->arr, KEY_SHORTCUT_KEYS_WSTR.arr);
        goto label_cleanup;
    }

    if (WIN32_JSON_VALUE_TYPE_ARRAY != shortcutKeysJsonArrVal->valueType)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                       // _In_    const wchar_t    *format
                         L"Failed to parse JSON from file [%ls]: Expected root key [%ls] mapped to an array, but found: %ls",
                                       // _In_    ...
                         filePathWStr->arr, KEY_SHORTCUT_KEYS_WSTR.arr,
                         Win32JsonValueTypeToWStr(shortcutKeysJsonArrVal->valueType)->arr);  // const enum Win32JsonValueType e
        goto label_cleanup;
    }

    struct Win32JsonValueArr *shortcutKeyJsonValArr = shortcutKeysJsonArrVal->nullableValue;

    for (size_t i = 0; i < shortcutKeyJsonValArr->len; ++i)
    {
        struct Win32JsonValue *shortcutKeyJsonVal = shortcutKeyJsonValArr->arr + i;

        if (WIN32_JSON_VALUE_TYPE_STRING != shortcutKeyJsonVal->valueType)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Expected root key [%ls] mapped to an array of strings, but found non-string at index %zu: %ls",
                                         // _In_    ...
                             filePathWStr->arr, KEY_SHORTCUT_KEYS_WSTR.arr, i,
                             Win32JsonValueTypeToWStr(shortcutKeysJsonArrVal->valueType)->arr);  // const enum Win32JsonValueType e
            goto label_cleanup;
        }

        struct Win32WStr *shortcutKeyWStr = shortcutKeyJsonVal->nullableValue;
        struct Win32ShortcutKey shortcutKey = WIN32_SHORTCUT_KEY_EMPTY;

        if (false == Win32ShortcutKeyTryParseWStr(shortcutKeyWStr,  // _In_  const struct Win32WStr  *shortcutKeyWStr
                                                  &shortcutKey,     // _Out_ struct Win32ShortcutKey *shortcutKey
                                                  &errorWStr2))     // _Out_ struct Win32WStr        *errorWStr
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Key [%ls]: Failed to parse shortcut key at index %zu [%ls]: Error: %ls",
                                         // _In_    ...
                             filePathWStr->arr, KEY_SHORTCUT_KEYS_WSTR.arr, i, shortcutKeyWStr->arr, errorWStr2.arr);
            goto label_cleanup;
        }

        Win32ShortcutKeyArrAppend(&config->shortcutKeyArr,  // _Inout_ struct Win32ShortcutKeyArr *arr
                                  &shortcutKey);            // _In_    struct Win32ShortcutKey    *item
    }

    Win32HashMapRemoveByKeyOrAbort(nullableRootMap,              // _In_ struct Win32HashMap *map
                                   &KEY_SHORTCUT_KEYS_WSTR,      // _In_ const void          *key
                                   KEY_SHORTCUT_KEYS_WSTR.arr);  // _In_ const wchar_t       *keyDesc

    // @Nullable
    struct Win32JsonValue *entryJsonArrVal =
        Win32HashMapTryGetValueByKey(nullableRootMap,     // _In_ const struct Win32HashMap *map
                                     &KEY_ENTRIES_WSTR);  // _In_ const void                *key
    if (NULL == entryJsonArrVal)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse JSON from file [%ls]: Failed to find root key [%ls]",
                                     // _In_    ...
                         filePathWStr->arr, KEY_ENTRIES_WSTR.arr);
        goto label_cleanup;
    }

    if (WIN32_JSON_VALUE_TYPE_ARRAY != entryJsonArrVal->valueType)
    {
        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse JSON from file [%ls]: Expected root key [%ls] mapped to an array, but found: %ls",
                                     // _In_    ...
                         filePathWStr->arr, KEY_ENTRIES_WSTR.arr,
                         Win32JsonValueTypeToWStr(entryJsonArrVal->valueType)->arr);  // const enum Win32JsonValueType e
        goto label_cleanup;
    }

    struct Win32JsonValueArr *entryJsonValArr = entryJsonArrVal->nullableValue;

    for (size_t i = 0; i < entryJsonValArr->len; ++i)
    {
        struct Win32JsonValue *entryObjectJsonVal = entryJsonValArr->arr + i;

        if (WIN32_JSON_VALUE_TYPE_OBJECT != entryObjectJsonVal->valueType)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Expected root key [%ls] mapped to an array of objects, but found non-object at index %zu: %ls",
                                         // _In_    ...
                             filePathWStr->arr, KEY_ENTRIES_WSTR.arr, i,
                             Win32JsonValueTypeToWStr(entryObjectJsonVal->valueType)->arr);  // const enum Win32JsonValueType e
            goto label_cleanup;
        }

        struct Win32HashMap *entryMap = entryObjectJsonVal->nullableValue;

        // @Nullable
        struct Win32JsonValue *usernameJsonVal =
            Win32HashMapTryGetValueByKey(entryMap,             // _In_ const struct Win32HashMap *map
                                         &KEY_USERNAME_WSTR);  // _In_ const void                *key
        if (NULL == usernameJsonVal)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Failed to find root key [%ls]",
                                         // _In_    ...
                             filePathWStr->arr, KEY_USERNAME_WSTR.arr);
            goto label_cleanup;
        }

        if (WIN32_JSON_VALUE_TYPE_STRING != usernameJsonVal->valueType)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Expected root key [%ls] mapped to an array, but found: %ls",
                                         // _In_    ...
                             filePathWStr->arr, KEY_USERNAME_WSTR.arr,
                             Win32JsonValueTypeToWStr(usernameJsonVal->valueType)->arr);  // const enum Win32JsonValueType e
            goto label_cleanup;
        }

        const struct Win32WStr *usernameWStr = usernameJsonVal->nullableValue;

        // @Nullable
        struct Win32JsonValue *passwordJsonVal =
            Win32HashMapTryGetValueByKey(entryMap,             // _In_ const struct Win32HashMap *map
                                         &KEY_PASSWORD_WSTR);  // _In_ const void                *key
        if (NULL == passwordJsonVal)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Failed to find root key [%ls]",
                                         // _In_    ...
                             filePathWStr->arr, KEY_PASSWORD_WSTR.arr);
            goto label_cleanup;
        }

        if (WIN32_JSON_VALUE_TYPE_STRING != passwordJsonVal->valueType)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Expected root key [%ls] mapped to an array, but found: %ls",
                                         // _In_    ...
                             filePathWStr->arr, KEY_PASSWORD_WSTR.arr,
                             Win32JsonValueTypeToWStr(passwordJsonVal->valueType)->arr);  // const enum Win32JsonValueType e
            goto label_cleanup;
        }

        const struct Win32WStr *passwordWStr = passwordJsonVal->nullableValue;

        // @Nullable
        struct Win32JsonValue *commentJsonVal =
            Win32HashMapTryGetValueByKey(entryMap,            // _In_ const struct Win32HashMap *map
                                         &KEY_COMMENT_WSTR);  // _In_ const void                *key
        if (NULL == commentJsonVal)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Failed to find root key [%ls]",
                                         // _In_    ...
                             filePathWStr->arr, KEY_COMMENT_WSTR.arr);
            goto label_cleanup;
        }

        if (WIN32_JSON_VALUE_TYPE_STRING != commentJsonVal->valueType)
        {
            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Expected root key [%ls] mapped to an array, but found: %ls",
                                         // _In_    ...
                             filePathWStr->arr, KEY_COMMENT_WSTR.arr,
                             Win32JsonValueTypeToWStr(commentJsonVal->valueType)->arr);  // const enum Win32JsonValueType e
            goto label_cleanup;
        }

        const struct Win32WStr *commentWStr = commentJsonVal->nullableValue;

        struct ConfigEntry entry = CONFIG_ENTRY_EMPTY;

        Win32WStrCopyWStrData(&entry.usernameWStr,         // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              usernameWStr);               // _In_    const struct Win32WStr    *srcWStr

        Win32WStrCopyWStrData(&entry.passwordWStr,         // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              passwordWStr);               // _In_    const struct Win32WStr    *srcWStr

        Win32WStrCopyWStrData(&entry.commentWStr,          // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              commentWStr);                // _In_    const struct Win32WStr    *srcWStr

        ConfigEntryArrAppend(&config->configEntryArr,  // _Inout_ struct ConfigEntryArr *arr
                             &entry);                  // _In_    struct ConfigEntry    *item

        Win32HashMapRemoveByKeyOrAbort(entryMap,                // _In_ struct Win32HashMap *map
                                       &KEY_USERNAME_WSTR,      // _In_ const void          *key
                                       KEY_USERNAME_WSTR.arr);  // _In_ const wchar_t       *keyDesc

        Win32HashMapRemoveByKeyOrAbort(entryMap,                // _In_ struct Win32HashMap *map
                                       &KEY_PASSWORD_WSTR,      // _In_ const void          *key
                                       KEY_PASSWORD_WSTR.arr);  // _In_ const wchar_t       *keyDesc

        Win32HashMapRemoveByKeyOrAbort(entryMap,               // _In_ struct Win32HashMap *map
                                       &KEY_COMMENT_WSTR,      // _In_ const void          *key
                                       KEY_COMMENT_WSTR.arr);  // _In_ const wchar_t       *keyDesc

        const size_t entryMapSize = Win32HashMapGetSize(entryMap);  // _In_ const struct Win32HashMap *map
        if (0 != entryMapSize)
        {
            struct Win32HashMapIter entryMapIter = Win32HashMapCreateIter(entryMap);  // _In_ const struct Win32HashMap *map
            const struct Win32WStr *extraKeyWStr = NULL;
            void *extraValue = NULL;
            WIN32_ASSERT(true == Win32HashMapIterTryNext(&entryMapIter,                  // _In_  struct Win32HashMapIter  *iter
                                                         (const void **) &extraKeyWStr,  // _Out_ const void              **key
                                                         &extraValue));                  // _Out_ void                    **nullableValue

            Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                         // _In_    const wchar_t    *format
                             L"Failed to parse JSON from file [%ls]: Key [%ls]: Entry #%zu has an unexpected extra key: [%ls]",
                                         // _In_    ...
                             filePathWStr->arr, KEY_ENTRIES_WSTR.arr, 1 + i, extraKeyWStr->arr);
            goto label_cleanup;
        }
    }

    Win32HashMapRemoveByKeyOrAbort(nullableRootMap,        // _In_ struct Win32HashMap *map
                                   &KEY_ENTRIES_WSTR,      // _In_ const void          *key
                                   KEY_ENTRIES_WSTR.arr);  // _In_ const wchar_t       *keyDesc

    const size_t rootMapSize = Win32HashMapGetSize(nullableRootMap);  // _In_ const struct Win32HashMap *map
    if (0 != rootMapSize)
    {
        struct Win32HashMapIter rootMapIter = Win32HashMapCreateIter(nullableRootMap);  // _In_ const struct Win32HashMap *map
        struct Win32WStr *extraKeyWStr = NULL;
        void *extraValue = NULL;
        WIN32_ASSERT(true == Win32HashMapIterTryNext(&rootMapIter,                   // _In_  struct Win32HashMapIter  *iter
                                                     (const void **) &extraKeyWStr,  // _Out_ const void              **key
                                                     &extraValue));                  // _Out_ void                    **nullableValue

        Win32WStrSprintf(errorWStr,  // _Inout_ struct Win32WStr *destWStr
                                     // _In_    const wchar_t    *format
                         L"Failed to parse JSON from file [%ls]: Root object has an unexpected extra key: [%ls]",
                                     // _In_    ...
                         filePathWStr->arr, extraKeyWStr->arr);
        goto label_cleanup;
    }

    result = true;

label_cleanup:
    Win32WStrFreeDataOrAbort(&configWStr);  // _Inout_ struct Win32WStr *wstr
    Win32JsonErrorFreeOrAbort(&jsonError);  // _Inout_ struct Win32JsonError *error
    if (NULL != nullableRootMap)
    {
        Win32HashMapFreeOrAbort(&nullableRootMap);  // _Inout_ struct Win32HashMap **map
    }
    Win32WStrFreeDataOrAbort(&errorWStr2);  // _Inout_ struct Win32WStr *wstr

    return result;
}

void
ConfigParseFileOrAbort(_In_  const struct Win32WStr *filePathWStr,
                       _Out_ struct Config          *config)
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;
    if (false == ConfigTryParseFile(filePathWStr,  // _In_  const struct Win32WStr *filePathWStr
                                    config,        // _Out_ struct Config          *config
                                    &errorWStr))   // _Out_ struct Win32WStr       *errorWStr
    {
        WIN32_LOGWF(stderr,           // _In_ FILE          *fp
                    L"ERROR: %ls\n",  // _In_ const wchar_t *format
                    errorWStr.arr);   // _In_ ...
        abort();
    }
}

