#include "win32_hash_map.h"
#include "win32_impl.h"
#include "win32_assert.h"
#include "win32_hash_map_private.h"
#include <stdio.h>
#include "test_assert.inc"

void
TestWin32HashMapKeyBytesHash()
{
    printf("TestWin32HashMapKeyBytesHash()\n");

    const char *inputCharArr = "abc123";
    const size_t actualHash = Win32HashMapKeyBytesHash(inputCharArr,           // _In_ const void   *key
                                                       strlen(inputCharArr));  // _In_ const size_t  sizeofKey
    size_t expectedHash = 1;
    expectedHash = (31 * expectedHash) + 'a';
    expectedHash = (31 * expectedHash) + 'b';
    expectedHash = (31 * expectedHash) + 'c';
    expectedHash = (31 * expectedHash) + '1';
    expectedHash = (31 * expectedHash) + '2';
    expectedHash = (31 * expectedHash) + '3';

    assert(actualHash == expectedHash);
}

static const struct Win32HashMapPutPolicyFunctor PUT_POLICY_ANY_FUNCTOR = {
    .policyFunc   = &Win32HashMapPutPolicyAny,
    .nullableData = NULL,
};

static const struct Win32HashMapPutPolicyFunctor PUT_POLICY_NONE_FUNCTOR = {
    .policyFunc   = &Win32HashMapPutPolicyNone,
    .nullableData = NULL,
};

static const struct Win32HashMapPutPolicyFunctor PUT_POLICY_NEW_ONLY_FUNCTOR = {
    .policyFunc   = &Win32HashMapPutPolicyNewOnly,
    .nullableData = NULL,
};

static const struct Win32HashMapPutPolicyFunctor PUT_POLICY_UPDATE_ONLY_FUNCTOR = {
    .policyFunc   = &Win32HashMapPutPolicyUpdateOnly,
    .nullableData = NULL,
};

static void
TestWin32HashMap()
{
    printf("TestWin32HashMap()\n");

    struct Win32HashMap *map =
        Win32HashMapCreate(WIN32_HASH_MAP_DEFAULT_CAPACITY,          // _In_ const size_t                            capacity
                           256,                                      // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,       // _In_ const double                            loadFactor
                           &Win32WStrHashMapKeyHash,                 // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &Win32WStrHashMapKeyIsEqual,              // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &Win32WStrHashMapKeyOrValueCopy,          // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &Win32WStrHashMapKeyOrValueFreeOrAbort);  // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    assert(NULL != map->entryArr);
    assert(0 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);
    assert(256 == map->maxCapacity);
    assert(WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR == map->loadFactor);
    assert(&Win32WStrHashMapKeyHash == map->keyHashFunc);
    assert(&Win32WStrHashMapKeyIsEqual == map->keyIsEqualFunc);
    assert(&Win32WStrHashMapKeyOrValueCopy == map->keyCopyFunc);
    assert(&Win32WStrHashMapKeyOrValueFreeOrAbort == map->keyFreeFunc);

    const struct Win32WStr key1 = WIN32_WSTR_FROM_CONST_LITERAL(L"key1_string");
    struct Win32WStr value1 = WIN32_WSTR_FROM_CONST_LITERAL(L"value1");
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    assert(false == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                       &key1,                            // _In_  const void                                *key
                                       &value1,                          // _In_  const void                                *nullableValue
                                       &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                       &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                       &PUT_POLICY_NONE_FUNCTOR,         // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                       &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key1,                            // _In_  const void                                *key
                                      &value1,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);

    assert(false == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                       &key1,                            // _In_  const void                                *key
                                       &value1,                          // _In_  const void                                *nullableValue
                                       &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                       &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                       &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                       &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);
    assert(errorWStr.len > 0);
    printf("errorWStr: [%ls]\n", errorWStr.arr);
    Win32WStrFreeDataOrAbort(&errorWStr);  // _Inout_ struct Win32WStr *wstr
    assert(0 == errorWStr.len);

    // local var scope
    {
    // @Nullable
    struct Win32WStr *value1Ref = Win32HashMapTryGetValueByKey(map,     // _In_ const struct Win32HashMap *map
                                                               &key1);  // _In_ const void                *key
    assert(NULL != value1Ref);

    assert(0 == Win32WStrCmp(&value1,      // _In_ const struct Win32WStr *wstr1
                             value1Ref));  // _In_ const struct Win32WStr *wstr2

    struct Win32WStr *value1RefB = Win32HashMapGetValueByKeyOrAbort(map,       // _In_ const struct Win32HashMap *map
                                                                    &key1,     // _In_ const void                *key
                                                                    L"key1");  // _In_ const wchar_t             *keyDesc

    assert(0 == Win32WStrCmp(&value1,       // _In_ const struct Win32WStr *wstr1
                             value1RefB));  // _In_ const struct Win32WStr *wstr2
    }

    assert(true == Win32HashMapContainsKey(map,      // _In_ const struct Win32HashMap *map
                                           &key1));  // _In_ const void                *key

    // local var scope
    {
    struct Win32WStr key1b = WIN32_WSTR_EMPTY;

    Win32WStrCopyWStrData(&key1b,                         // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          &key1);                         // _In_    const struct Win32WStr    *srcWStr

    assert(true == Win32HashMapContainsKey(map,       // _In_ const struct Win32HashMap *map
                                           &key1b));  // _In_ const void                *key

    Win32WStrCopyWStrData(&key1b,                      // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          &key1);                      // _In_    const struct Win32WStr    *srcWStr

    assert(true == Win32HashMapContainsKey(map,       // _In_ const struct Win32HashMap *map
                                           &key1b));  // _In_ const void                *key

    Win32WStrFreeDataOrAbort(&key1b);  // _Inout_ struct Win32WStr *wstr

    struct Win32WStr *key1c = Win32WStrCopyWStr(WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_ const enum EWin32WStrFlag  destDataFlag
                                                &key1);                      // _In_ const struct Win32WStr    *srcWStr

    assert(true == Win32HashMapContainsKey(map,      // _In_ const struct Win32HashMap *map
                                           key1c));  // _In_ const void                *key

    Win32WStrFreeOrAbort(&key1c);  // _Inout_ struct Win32WStr **wstr
    assert(NULL == key1c);

    const struct Win32WStr key1d = WIN32_WSTR_FROM_CONST_LITERAL(L"key1_string2");

    assert(false == Win32HashMapContainsKey(map,       // _In_ const struct Win32HashMap *map
                                            &key1d));  // _In_ const void                *key
    }

    // local var scope
    {
    // Test we cannot update value for existing entry.
    struct Win32WStr value2 = WIN32_WSTR_FROM_CONST_LITERAL(L"value2");

    assert(false == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                       &key1,                            // _In_  const void                                *key
                                       &value2,                          // _In_  const void                                *nullableValue
                                       &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                       &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                       &PUT_POLICY_NONE_FUNCTOR,         // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                       &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);

    assert(false == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                       &key1,                            // _In_  const void                                *key
                                       &value2,                          // _In_  const void                                *nullableValue
                                       &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                       &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                       &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                       &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key1,                            // _In_  const void                                *key
                                      &value2,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_UPDATE_ONLY_FUNCTOR,  // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);

    // @Nullable
    struct Win32WStr *value2Ref = Win32HashMapTryGetValueByKey(map,     // _In_ const struct Win32HashMap *map
                                                               &key1);  // _In_ const void                *key
    assert(NULL != value2Ref);

    assert(0 == Win32WStrCmp(&value2,      // _In_ const struct Win32WStr *wstr1
                             value2Ref));  // _In_ const struct Win32WStr *wstr2

    struct Win32WStr value3 = WIN32_WSTR_FROM_CONST_LITERAL(L"value3");

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key1,                            // _In_  const void                                *key
                                      &value3,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_ANY_FUNCTOR,          // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);

    // @Nullable
    struct Win32WStr *value3Ref = Win32HashMapTryGetValueByKey(map,     // _In_ const struct Win32HashMap *map
                                                               &key1);  // _In_ const void                *key
    assert(NULL != value3Ref);

    assert(0 == Win32WStrCmp(&value3,      // _In_ const struct Win32WStr *wstr1
                             value3Ref));  // _In_ const struct Win32WStr *wstr2
    }

    // local var scope
    {
    const struct Win32WStr key2 = WIN32_WSTR_FROM_CONST_LITERAL(L"key2_string");

    assert(false == Win32HashMapTryRemoveByKey(map,      // _In_ struct Win32HashMap *map
                                               &key2));  // _In_ const void          *key
    assert(1 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);

    Win32HashMapRemoveByKeyOrAbort(map,       // _In_ struct Win32HashMap *map
                                   &key1,     // _In_ const void          *key
                                   L"key1");  // _In_ const wchar_t       *keyDesc
    assert(0 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);

    assert(false == Win32HashMapTryRemoveByKey(map,      // _In_ struct Win32HashMap *map
                                               &key1));  // _In_ const void          *key
    assert(0 == map->entryCount);
    assert(WIN32_HASH_MAP_DEFAULT_CAPACITY == map->capacity);
    }

    Win32HashMapFreeOrAbort(&map);  // _In_ struct Win32HashMap **map
    assert(NULL == map);
}

static void
TestWin32HashMapIter()
{
    printf("TestWin32HashMapIter()\n");

    struct Win32HashMap *map =
        Win32HashMapCreate(1,                                   // _In_ const size_t                            capacity
                           32,                                  // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,  // _In_ const double                            loadFactor
                           &Win32WStrHashMapKeyHash,            // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &Win32WStrHashMapKeyIsEqual,         // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &Win32WStrHashMapKeyOrValueCopy,     // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &Win32WStrHashMapKeyOrValueFreeOrAbort);    // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    assert(NULL != map->entryArr);
    assert(0 == map->entryCount);
    assert(1 == map->capacity);
    assert(32 == map->maxCapacity);
    assert(WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR == map->loadFactor);
    assert(&Win32WStrHashMapKeyHash == map->keyHashFunc);
    assert(&Win32WStrHashMapKeyIsEqual == map->keyIsEqualFunc);
    assert(&Win32WStrHashMapKeyOrValueCopy == map->keyCopyFunc);
    assert(&Win32WStrHashMapKeyOrValueFreeOrAbort == map->keyFreeFunc);

    const struct Win32WStr key1 = WIN32_WSTR_FROM_CONST_LITERAL(L"key1_string");
    struct Win32WStr value1 = WIN32_WSTR_FROM_CONST_LITERAL(L"value1_string");

    const struct Win32WStr key2 = WIN32_WSTR_FROM_CONST_LITERAL(L"key2_string");
    struct Win32WStr value2 = WIN32_WSTR_FROM_CONST_LITERAL(L"value2_string");

    const struct Win32WStr key3 = WIN32_WSTR_FROM_CONST_LITERAL(L"key3_string");
    struct Win32WStr value3 = WIN32_WSTR_FROM_CONST_LITERAL(L"value3_string");

    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key1,                            // _In_  const void                                *key
                                      &value1,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(1 == map->capacity);

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key2,                            // _In_  const void                                *key
                                      &value2,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(2 == map->entryCount);
    assert(2 == map->capacity);

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key3,                            // _In_  const void                                *key
                                      &value3,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(3 == map->entryCount);
    assert(4 == map->capacity);

    struct Win32HashMapIter iter = Win32HashMapCreateIter(map);  // _In_ const struct Win32HashMap *map
    const struct Win32WStr *key = NULL;
    struct Win32WStr *nullableValue = NULL;

    bool seen[3] = {false, false, false};

    while (true == Win32HashMapIterTryNext(&iter,                      // _In_  struct Win32HashMapIterator *iter
                                           (const void **) &key,       // _Out_ const void **key
                                           (void **) &nullableValue))  // _Out_ void **nullableValue
    {
        printf("Hash map entry: key=L\"%ls\", value=L\"%ls\"\n",
               key->arr, (NULL == nullableValue ? L"NULL" : nullableValue->arr));

        if (0 == Win32WStrCmp(key,     // _In_ const struct Win32WStr *wstr1
                              &key1))  // _In_ const struct Win32WStr *wstr2
        {
            assert(NULL != nullableValue
                   && 0 == Win32WStrCmp(nullableValue,  // _In_ const struct Win32WStr *wstr1
                                        &value1));      // _In_ const struct Win32WStr *wstr2

            assert(false == seen[0]);
            seen[0] = true;
        }
        else if (0 == Win32WStrCmp(key,     // _In_ const struct Win32WStr *wstr1
                                   &key2))  // _In_ const struct Win32WStr *wstr2
        {
            assert(NULL != nullableValue
                   && 0 == Win32WStrCmp(nullableValue,  // _In_ const struct Win32WStr *wstr1
                                        &value2));      // _In_ const struct Win32WStr *wstr2

            assert(false == seen[1]);
            seen[1] = true;
        }
        else if (0 == Win32WStrCmp(key,     // _In_ const struct Win32WStr *wstr1
                                   &key3))  // _In_ const struct Win32WStr *wstr2
        {
            assert(NULL != nullableValue
                   && 0 == Win32WStrCmp(nullableValue,  // _In_ const struct Win32WStr *wstr1
                                        &value3));      // _In_ const struct Win32WStr *wstr2

            assert(false == seen[2]);
            seen[2] = true;
        }
    }

    assert(true == seen[0]);
    assert(true == seen[1]);
    assert(true == seen[2]);

    Win32HashMapFreeOrAbort(&map);  // _In_ struct Win32HashMap **map
    assert(NULL == map);
}

struct ConsumeEntryData
{
    const struct Win32WStr key1;
    const struct Win32WStr value1;
    const struct Win32WStr key2;
    const struct Win32WStr value2;
    const struct Win32WStr key3;
    const struct Win32WStr value3;
    size_t visitCount;
    const size_t maxVisitCount;
    bool seen[3];
};

static enum EWin32HashMapIterateNext
ConsumeEntry(_In_ const void *key,
             // @Nullable
             _In_ void *nullableValue,
             // @Nullable
             _In_ void *nullableData)
{
    const struct Win32WStr *keyx = key;
    const struct Win32WStr *nullableValuex = nullableValue;
    struct ConsumeEntryData *data = nullableData;

    data->visitCount += 1;

    printf("Hash map entry[%zd]: key=L\"%ls\", value=L\"%ls\"\n",
           data->visitCount, keyx->arr, (NULL == nullableValuex ? L"NULL" : nullableValuex->arr));

    if (data->visitCount > data->maxVisitCount)
    {
        printf("data->visitCount:%zd > data->maxVisitCount:%zd: STOP\n",
                data->visitCount, data->maxVisitCount);

        return WIN32_HASH_MAP_ITER_NEXT_STOP;
    }

    if (0 == Win32WStrCmp(keyx,          // _In_ const struct Win32WStr *wstr1
                          &data->key1))  // _In_ const struct Win32WStr *wstr2
    {
        assert(NULL != nullableValuex
               && 0 == Win32WStrCmp(nullableValuex,   // _In_ const struct Win32WStr *wstr1
                                    &data->value1));  // _In_ const struct Win32WStr *wstr2

        assert(false == data->seen[0]);
        data->seen[0] = true;
    }
    else if (0 == Win32WStrCmp(keyx,          // _In_ const struct Win32WStr *wstr1
                               &data->key2))  // _In_ const struct Win32WStr *wstr2
    {
        assert(NULL != nullableValuex
               && 0 == Win32WStrCmp(nullableValuex,   // _In_ const struct Win32WStr *wstr1
                                    &data->value2));  // _In_ const struct Win32WStr *wstr2

        assert(false == data->seen[1]);
        data->seen[1] = true;
    }
    else if (0 == Win32WStrCmp(keyx,          // _In_ const struct Win32WStr *wstr1
                               &data->key3))  // _In_ const struct Win32WStr *wstr2
    {
        assert(NULL != nullableValuex
               && 0 == Win32WStrCmp(nullableValuex,   // _In_ const struct Win32WStr *wstr1
                                    &data->value3));  // _In_ const struct Win32WStr *wstr2

        assert(false == data->seen[2]);
        data->seen[2] = true;
    }

    return WIN32_HASH_MAP_ITER_NEXT_CONTINUE;
}

static void
TestWin32HashMapIterate()
{
    printf("TestWin32HashMapIterate()\n");

    struct Win32HashMap *map =
        Win32HashMapCreate(1,                                   // _In_ const size_t                            capacity
                           32,                                  // _In_ const size_t                            maxCapacity
                           WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR,  // _In_ const double                            loadFactor
                           &Win32WStrHashMapKeyHash,            // _In_ const Win32HashMapKeyHashFunc           keyHashFunc
                           &Win32WStrHashMapKeyIsEqual,         // _In_ const Win32HashMapKeyOrValueIsEqualFunc keyIsEqualFunc
                           &Win32WStrHashMapKeyOrValueCopy,     // _In_ const Win32HashMapKeyOrValueCopyFunc    keyCopyFunc
                           &Win32WStrHashMapKeyOrValueFreeOrAbort);    // _In_ const Win32HashMapKeyOrValueFunc        keyFreeFunc

    assert(NULL != map->entryArr);
    assert(0 == map->entryCount);
    assert(1 == map->capacity);
    assert(32 == map->maxCapacity);
    assert(WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR == map->loadFactor);
    assert(&Win32WStrHashMapKeyHash == map->keyHashFunc);
    assert(&Win32WStrHashMapKeyIsEqual == map->keyIsEqualFunc);
    assert(&Win32WStrHashMapKeyOrValueCopy == map->keyCopyFunc);
    assert(&Win32WStrHashMapKeyOrValueFreeOrAbort == map->keyFreeFunc);

    const struct Win32WStr key1 = WIN32_WSTR_FROM_CONST_LITERAL(L"key1_string");
    struct Win32WStr value1 = WIN32_WSTR_FROM_CONST_LITERAL(L"value1_string");

    const struct Win32WStr key2 = WIN32_WSTR_FROM_CONST_LITERAL(L"key2_string");
    struct Win32WStr value2 = WIN32_WSTR_FROM_CONST_LITERAL(L"value2_string");

    const struct Win32WStr key3 = WIN32_WSTR_FROM_CONST_LITERAL(L"key3_string");
    struct Win32WStr value3 = WIN32_WSTR_FROM_CONST_LITERAL(L"value3_string");

    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key1,                            // _In_  const void                                *key
                                      &value1,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(1 == map->entryCount);
    assert(1 == map->capacity);

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key2,                            // _In_  const void                                *key
                                      &value2,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(2 == map->entryCount);
    assert(2 == map->capacity);

    assert(true == Win32HashMapTryPut(map,                              // _In_  struct Win32HashMap                       *map
                                      &key3,                            // _In_  const void                                *key
                                      &value3,                          // _In_  const void                                *nullableValue
                                      &Win32WStrHashMapKeyOrValueCopy,  // _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc
                                      &Win32WStrHashMapKeyOrValueFreeOrAbort,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                      &PUT_POLICY_NEW_ONLY_FUNCTOR,     // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                      &errorWStr));                     // _Out_ struct Win32WStr                          *errorWStr
    assert(3 == map->entryCount);
    assert(4 == map->capacity);

    // local var scope
    {
    struct ConsumeEntryData data = {
        .key1 = key1,
        .value1 = value1,
        .key2 = key2,
        .value2 = value2,
        .key3 = key3,
        .value3 = value3,
        .visitCount = 0,
        .maxVisitCount = 99,
        .seen = {false, false, false},
    };

    Win32HashMapIterate(map,            // _In_ const struct Win32HashMap          *map
                        &ConsumeEntry,  // _In_ const Win32HashMapConsumeEntryFunc  consumeEntryFunc
                        // @Nullable
                        &data);         // _In_ void                               *nullableData

    assert(true == data.seen[0]);
    assert(true == data.seen[1]);
    assert(true == data.seen[2]);
    }

    // local var scope
    {
    struct ConsumeEntryData data = {
        .key1 = key1,
        .value1 = value1,
        .key2 = key2,
        .value2 = value2,
        .key3 = key3,
        .value3 = value3,
        .visitCount = 0,
        .maxVisitCount = 2,
        .seen = {false, false, false},
    };

    Win32HashMapIterate(map,            // _In_ const struct Win32HashMap          *map
                        &ConsumeEntry,  // _In_ const Win32HashMapConsumeEntryFunc  consumeEntryFunc
                        // @Nullable
                        &data);         // _In_ void                               *nullableData

    assert(((int) data.maxVisitCount) ==
           (true == data.seen[0] ? 1 : 0) + (true == data.seen[1] ? 1 : 0) + (true == data.seen[2] ? 1 : 0));
    }

    assert(map->entryCount == Win32HashMapGetSize(map));  // _In_ struct Win32HashMap *map

    assert(map->capacity == Win32HashMapGetCapacity(map));  // _In_ struct Win32HashMap *map

    assert(map->maxCapacity == Win32HashMapGetMaxCapacity(map));  // _In_ struct Win32HashMap *map

    assert(map->loadFactor == Win32HashMapGetLoadFactor(map));  // _In_ struct Win32HashMap *map

    Win32HashMapClear(map);  // _In_ struct Win32HashMap *map

    assert(0 == Win32HashMapGetSize(map));  // _In_ struct Win32HashMap *map
    assert(map->entryCount == Win32HashMapGetSize(map));  // _In_ struct Win32HashMap *map

    assert(map->capacity == Win32HashMapGetCapacity(map));  // _In_ struct Win32HashMap *map

    assert(map->maxCapacity == Win32HashMapGetMaxCapacity(map));  // _In_ struct Win32HashMap *map

    assert(map->loadFactor == Win32HashMapGetLoadFactor(map));  // _In_ struct Win32HashMap *map

    Win32HashMapFreeOrAbort(&map);  // _In_ struct Win32HashMap **map
    assert(NULL == map);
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

    TestWin32HashMapKeyBytesHash();
    TestWin32HashMap();
    TestWin32HashMapIter();
    TestWin32HashMapIterate();

    return 0;
}

