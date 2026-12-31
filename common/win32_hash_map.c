/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_hash_map.h"
#include "win32_assert.h"
#include "win32_malloc.h"
#include "win32_log.h"
#include "win32_hash_map_private.h"

// extern
const size_t WIN32_HASH_MAP_DEFAULT_CAPACITY = 16ULL;

// extern
const size_t WIN32_HASH_MAP_UNLIMITED_CAPACITY = -1ULL;

// extern
const double WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR = 0.75;

size_t
Win32HashMapKeyBytesHash(_In_ const void   *key,
                         _In_ const size_t  sizeofKey)
{
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult
    WIN32_ASSERT(sizeofKey > 0);  // _In_ const bool assertResult

    const unsigned char *bytes = key;
    // Ref: https://stackoverflow.com/questions/113511/best-implementation-for-hashcode-method-for-a-collection
    size_t hash = 1;
    for (size_t i = 0; i < sizeofKey; ++i)
    {
        const unsigned char byte = bytes[i];
        hash = (31 * hash) + byte;
    }
    return hash;
}

struct Win32HashMap *
Win32HashMapCreate(_In_ const size_t                         capacity,
                   _In_ const size_t                         maxCapacity,
                   _In_ const double                         loadFactor,
                   _In_ const Win32HashMapKeyHashFunc        keyHashFunc,
                   _In_ const Win32HashMapKeyIsEqualFunc     keyIsEqualFunc,
                   _In_ const Win32HashMapKeyOrValueCopyFunc keyCopyFunc,
                   _In_ const Win32HashMapKeyOrValueFunc     keyFreeFunc)
{
    WIN32_ASSERT(capacity > 0);  // _In_ const bool assertResult
    WIN32_ASSERT(maxCapacity > 0);  // _In_ const bool assertResult

    WIN32_ASSERTF(maxCapacity >= capacity,             // _In_ const bool     assertResult
                  L"maxCapacity:%zu >= capacity:%zu",  // _In_ const wchar_t *format
                  maxCapacity, capacity);              // _In_ ...

    // Intentional: Allow crazy people to use 1.0f!
    WIN32_ASSERTF(loadFactor > 0.0 && loadFactor <= 1.0,               // _In_ const bool     assertResult
                  L"loadFactor:%.3f > 0.0 && loadFactor:%.3f <= 1.0",  // _In_ const wchar_t *format
                  loadFactor, loadFactor);                             // _In_ ...

    WIN32_ASSERT(NULL != keyHashFunc);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != keyIsEqualFunc);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != keyCopyFunc);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != keyFreeFunc);  // _In_ const bool assertResult

    struct Win32HashMap *map = Win32CAllocOrAbort(1,                             // _In_ const size_t numItem
                                                  sizeof(struct Win32HashMap));  // _In_ const size_t sizeOfEachItem

    // This trick is used to initialise const struct members for a heap-allocated struct instance.
    // Ref: https://stackoverflow.com/a/2219034/257299
    struct Win32HashMap map2 = {
        .entryArr       = Win32CAllocOrAbort(capacity,                                  // _In_ const size_t numItem
                                             sizeof(struct PrivateWin32HashMapEntry)),  // _In_ const size_t sizeOfEachItem
        .entryCount     = 0,
        .capacity       = capacity,
        .maxCapacity    = maxCapacity,
        .loadFactor     = loadFactor,
        .keyHashFunc    = keyHashFunc,
        .keyIsEqualFunc = keyIsEqualFunc,
        .keyCopyFunc    = keyCopyFunc,
        .keyFreeFunc    = keyFreeFunc,
    };

    // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/memcpy-wmemcpy?view=msvc-170
    memcpy(map,            // void *dest
           &map2,          // const void *src
           sizeof(map2));  // size_t count

    return map;
}

static void
StaticAssertMapValid(_In_ const struct Win32HashMap *map)
{
    WIN32_ASSERT(NULL != map);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != map->entryArr);  // _In_ const bool assertResult
    WIN32_ASSERT(map->capacity > 0);  // _In_ const bool assertResult
    WIN32_ASSERT(map->maxCapacity > 0);  // _In_ const bool assertResult

    WIN32_ASSERTF(map->maxCapacity >= map->capacity,             // _In_ const bool     assertResult
                  L"map->maxCapacity:%zu >= map->capacity:%zu",  // _In_ const wchar_t *format
                  map->maxCapacity, map->capacity);              // _In_ ...

    // Intentional: Allow crazy people to use 1.0f!
    WIN32_ASSERTF(map->loadFactor > 0.0 && map->loadFactor <= 1.0,               // _In_ const bool     assertResult
                  L"map->loadFactor:%.3f > 0.0 && map->loadFactor:%.3f <= 1.0",  // _In_ const wchar_t *format
                  map->loadFactor, map->loadFactor);                             // _In_ ...

    WIN32_ASSERT(NULL != map->keyHashFunc);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != map->keyIsEqualFunc);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != map->keyCopyFunc);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != map->keyFreeFunc);  // _In_ const bool assertResult
}

void
Win32HashMapFreeOrAbort(_In_ struct Win32HashMap **map)
{
    WIN32_ASSERT(NULL != map);
    Win32HashMapClear(*map);  // _In_ struct Win32HashMap *map

    Win32FreeOrAbort((void **) &((*map)->entryArr));  // _Inout_ void **p
    Win32FreeOrAbort((void **) map);  // _Inout_ void **p

    WIN32_ASSERT(NULL == *map);
}

size_t
Win32HashMapGetSize(_In_ const struct Win32HashMap *map)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map

    return map->entryCount;
}

size_t
Win32HashMapGetCapacity(_In_ const struct Win32HashMap *map)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map

    return map->capacity;
}

size_t
Win32HashMapGetMaxCapacity(_In_ const struct Win32HashMap *map)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map

    return map->maxCapacity;
}

double
Win32HashMapGetLoadFactor(_In_ const struct Win32HashMap *map)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map

    return map->loadFactor;
}

void
Win32HashMapClear(_In_ struct Win32HashMap *map)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map

    for (size_t i = 0; i < map->capacity; ++i)
    {
        struct PrivateWin32HashMapEntry *entry = map->entryArr + i;
        if (NULL == entry->nullableKey)
        {
            continue;
        }

        if (NULL != entry->nullableValue)
        {
            entry->nullableValueFreeFunc(entry->nullableValue);  // _In_ const void *keyOrValue
            entry->nullableValue = NULL;
            entry->nullableValueFreeFunc = NULL;
        }

        // Intentional: Free key *after* value for better debugging experience.
        map->keyFreeFunc(entry->nullableKey);  // _In_ const void *keyOrValue
        entry->nullableKey = NULL;
    }

    map->entryCount = 0;
}

#define PRIVATE_WIN32_HASH_MAP_KEY_NOT_FOUND ((size_t) -1)

static size_t
StaticIndexOfByKey(_In_ const struct Win32HashMap *map,
                   _In_ const void                *key)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult

    const size_t hashCode = map->keyHashFunc(key);  // _In_ const void *keyOrValue
    const size_t index0 = hashCode % map->capacity;
    size_t index = index0;

    for (size_t numIter = 1;
         numIter <= map->capacity;
         ++numIter,
             // The modulo operator is a trick to wrap back to index zero.
             index = (index + 1) % map->capacity)
    {
        const struct PrivateWin32HashMapEntry *entry = map->entryArr + index;
        if (NULL == entry->nullableKey)
        {
            return PRIVATE_WIN32_HASH_MAP_KEY_NOT_FOUND;
        }

        if (true == map->keyIsEqualFunc(entry->nullableKey,  // _In_ const void *key1
                                        key))                // _In_ const void *key2
        {
            return index;
        }
    }

    return PRIVATE_WIN32_HASH_MAP_KEY_NOT_FOUND;
}

// @Nullable
void *
Win32HashMapTryGetValueByKey(_In_ const struct Win32HashMap *map,
                             _In_ const void                *key)
{
    const size_t index = StaticIndexOfByKey(map,   // _In_ const struct Win32HashMap *map
                                            key);  // _In_ const void                *key

    if (PRIVATE_WIN32_HASH_MAP_KEY_NOT_FOUND == index)
    {
        return NULL;
    }

    const struct PrivateWin32HashMapEntry *entry = map->entryArr + index;
    return entry->nullableValue;
}

void *
Win32HashMapGetValueByKeyOrAbort(_In_ const struct Win32HashMap *map,
                                 _In_ const void                *key,
                                 _In_ const wchar_t             *keyDesc)
{
    // @Nullable
    void *nullableValue = Win32HashMapTryGetValueByKey(map,   // _In_ const struct Win32HashMap *map
                                                       key);  // _In_ const void                *key
    if (NULL == nullableValue)
    {
        WIN32_LOGWF(stderr,                                   // _In_ FILE          *fp
                    L"ERROR: Failed to find key: [%ls]\r\n",  // _In_ const wchar_t *format
                    keyDesc);                                 // _In_ ...
        abort();
    }

    return nullableValue;
}

bool
Win32HashMapContainsKey(_In_ const struct Win32HashMap *map,
                        _In_ const void                *key)
{
    // @Nullable
    const void *nullableValue = Win32HashMapTryGetValueByKey(map,   // _In_ const struct Win32HashMap *map
                                                             key);  // _In_ const void                *key
    const bool b = (NULL != nullableValue);
    return b;
}

bool
Win32HashMapPutPolicyAny(// @Nullable
                         __attribute__((unused))
                         _In_  const void       *nullableOldKey,
                         // @Nullable
                         __attribute__((unused))
                         _In_  const void       *nullableOldValue,
                         __attribute__((unused))
                         _In_  const void       *newKey,
                         // @Nullable
                         __attribute__((unused))
                         _In_  const void       *nullableNewValue,
                         // @Nullable
                         __attribute__((unused))
                         _In_  void             *nullableData,
                         __attribute__((unused))
                         _Out_ struct Win32WStr *errorWStr)
{
    return true;
}

bool
Win32HashMapPutPolicyNone(// @Nullable
                          __attribute__((unused))
                          _In_  const void       *nullableOldKey,
                          // @Nullable
                          __attribute__((unused))
                          _In_  const void       *nullableOldValue,
                          __attribute__((unused))
                          _In_  const void       *newKey,
                          // @Nullable
                          __attribute__((unused))
                          _In_  const void       *nullableNewValue,
                          // @Nullable
                          __attribute__((unused))
                          _In_  void             *nullableData,
                          _Out_ struct Win32WStr *errorWStr)
{
    const struct Win32WStr srcWStr =
        WIN32_WSTR_FROM_CONST_LITERAL(L"Immutable hash map: Any type of hash map put is not allowed");

    Win32WStrCopyWStrData(errorWStr,                      // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          &srcWStr);                      // _In_    const struct Win32WStr    *srcWStr
    return false;
}

bool
Win32HashMapPutPolicyNewOnly(// @Nullable
                             _In_  const void       *nullableOldKey,
                             // @Nullable
                             __attribute__((unused))
                             _In_  const void       *nullableOldValue,
                             __attribute__((unused))
                             _In_  const void       *newKey,
                             // @Nullable
                             __attribute__((unused))
                             _In_  const void       *nullableNewValue,
                             // @Nullable
                             __attribute__((unused))
                             _In_  void             *nullableData,
                             _Out_ struct Win32WStr *errorWStr)
{
    if (NULL == nullableOldKey)
    {
        return true;
    }
    else {
        const struct Win32WStr srcWStr =
            WIN32_WSTR_FROM_CONST_LITERAL(L"Hash map: Put same key again is not allowed");

        Win32WStrCopyWStrData(errorWStr,                      // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              &srcWStr);                      // _In_    const struct Win32WStr    *srcWStr
        return false;
    }
}

bool
Win32HashMapPutPolicyUpdateOnly(// @Nullable
                                _In_  const void       *nullableOldKey,
                                // @Nullable
                                __attribute__((unused))
                                _In_  const void       *nullableOldValue,
                                __attribute__((unused))
                                _In_  const void       *newKey,
                                // @Nullable
                                __attribute__((unused))
                                _In_  const void       *nullableNewValue,
                                // @Nullable
                                __attribute__((unused))
                                _In_  void             *nullableData,
                                _Out_ struct Win32WStr *errorWStr)
{
    if (NULL == nullableOldKey)
    {
        const struct Win32WStr srcWStr =
            WIN32_WSTR_FROM_CONST_LITERAL(L"Hash map: Put new key is not allowed");

        Win32WStrCopyWStrData(errorWStr,                      // _Inout_ struct Win32WStr          *destWStr
                              WIN32_WSTR_DATA_CONST_LITERAL,  // _In_    const enum EWin32WStrFlag  destDataFlag
                              &srcWStr);                      // _In_    const struct Win32WStr    *srcWStr
        return false;
    }
    else {
        return true;
    }
}

static bool
StaticTryGrowOrAbort(_In_  struct Win32HashMap *map,
                     _Out_ struct Win32WStr    *errorWStr)
{
    WIN32_ASSERT(NULL != map);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != errorWStr);  // _In_ const bool assertResult

    const size_t nextCapacity0 = 2 * map->capacity;
    size_t nextCapacity = nextCapacity0;

    if (nextCapacity > map->maxCapacity
        || nextCapacity < map->capacity)  // unsigned (size_t) overflow?
    {
        nextCapacity = map->maxCapacity;
    }

    if (map->capacity == nextCapacity)
    {
        Win32WStrSprintf(errorWStr,                         // _Inout_ struct Win32WStr *destWStr
                                                            // _In_    const wchar_t    *format
                         L"Hash map: Unable to increase capacity: map->capacity:%zu == map->maxCapacity:%zu",
                         map->capacity, map->maxCapacity);  // _In_    ...
        return false;
    }

    struct PrivateWin32HashMapEntry *nextArr =
        Win32CAllocOrAbort(nextCapacity,                              // _In_ const size_t numItem
                           sizeof(struct PrivateWin32HashMapEntry));  // _In_ const size_t sizeOfEachItem

    for (size_t index = 0; index < map->capacity; ++index)
    {
        const struct PrivateWin32HashMapEntry *entry = map->entryArr + index;
        if (NULL == entry->nullableKey)
        {
            continue;
        }

        const size_t hashCode = map->keyHashFunc(entry->nullableKey);  // _In_ const void   *key
        const size_t nextIndex0 = hashCode % nextCapacity;
        size_t nextIndex = nextIndex0;
        bool isOk = false;

        for (size_t numIter = 1;
             numIter <= nextCapacity;
             ++numIter,
                 // The modulo operator is a trick to wrap back to index zero.
                 nextIndex = (nextIndex + 1) % nextCapacity)
        {
            struct PrivateWin32HashMapEntry *nextEntry = nextArr + nextIndex;
            if (NULL == nextEntry->nullableKey)
            {
                *nextEntry = *entry;
                isOk = true;
                break;
            }
        }

        if (false == isOk)
        {
            // Intentional: If the entry array has increased capacity,
            // it should be impossible to fail re-insert.
            WIN32_ASSERTF(false,          // _In_ const bool     assertResult
                                          // _In_ const wchar_t *format
                          L"Internal error: Failed to put hash map entry into larger hash map after %zu iterations",
                          nextCapacity);  // _In_ ...
        }
    }

    Win32FreeOrAbort((void **) &(map->entryArr));  // _Inout_ void **p

    map->entryArr = nextArr;
    map->capacity = nextCapacity;
    return true;
}

bool
Win32HashMapTryPut(_In_  struct Win32HashMap                       *map,
                   _In_  const void                                *key,
                   // @Nullable
                   _In_  const void                                *nullableValue,
                   // @Nullable
                   _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc,
                   // @Nullable
                   _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc,
                   _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor,
                   _Out_ struct Win32WStr                          *errorWStr)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult

    WIN32_ASSERTF((NULL == nullableValue && NULL == nullableValueCopyFunc && NULL == nullableValueFreeFunc)
                      || (NULL != nullableValue && NULL != nullableValueCopyFunc && NULL != nullableValueFreeFunc),           // _In_ const bool     assertResult
                  L"(NULL == nullableValue:%p && NULL == nullableValueCopyFunc:%p && NULL == nullableValueFreeFunc:%p)"
                  L" || (NULL != nullableValue:%p && NULL != nullableValueCopyFunc:%p && NULL != nullableValueFreeFunc:%p)",  // _In_ const wchar_t *format
                  nullableValue, nullableValueCopyFunc, nullableValueFreeFunc,                                                // _In_ ...
                  nullableValue, nullableValueCopyFunc, nullableValueFreeFunc);

    WIN32_ASSERT(NULL != policyFunctor);
    WIN32_ASSERT(NULL != errorWStr);

    if (map->entryCount >= map->capacity * map->loadFactor)
    {
        if (false == StaticTryGrowOrAbort(map,         // _In_  struct Win32HashMap *map
                                          errorWStr))  // _Out_ struct Win32WStr    *errorWStr
        {
            return false;
        }
    }

    const size_t hashCode = map->keyHashFunc(key);  // _In_ const void *key

    const size_t index0 = hashCode % map->capacity;
    size_t index = index0;

    for (size_t numIter = 1;
         numIter <= map->capacity;
         ++numIter,
             // The modulo operator is a trick to wrap back to index zero.
             index = (index + 1) % map->capacity)
    {
        struct PrivateWin32HashMapEntry *entry = map->entryArr + index;
        // Is this entry free to insert a new entry?
        if (NULL == entry->nullableKey)
        {
            if (false == policyFunctor->policyFunc(NULL,                         // _In_  const void       *nullableOldKey
                                                   NULL,                         // _In_  const void       *nullableOldValue
                                                   key,                          // _In_  const void       *newKey
                                                   nullableValue,                // _In_  const void       *nullableNewValue
                                                   policyFunctor->nullableData,  // _In_  void             *nullableData
                                                   errorWStr))                   // _Out_ struct Win32WStr *errorWStr
            {
                return false;
            }

            entry->nullableKey = map->keyCopyFunc(key);  // _In_ const void *keyOrValue

            if (NULL == nullableValue)
            {
                entry->nullableValue = NULL;
                entry->nullableValueFreeFunc = NULL;  // explicit
            }
            else {
                entry->nullableValue = nullableValueCopyFunc(nullableValue);  // _In_ const void *keyOrValue
                entry->nullableValueFreeFunc = nullableValueFreeFunc;
            }

            map->entryCount += 1;
            return true;
        }
        else {
            // Does the key match this (occupied) entry?
            if (false == map->keyIsEqualFunc(entry->nullableKey,  // _In_ const void *key1
                                             key))                    // _In_ const void *key2
            {
                // Try next entry
                continue;
            }

            if (false == policyFunctor->policyFunc(entry->nullableKey,       // _In_  const void       *nullableOldKey
                                                   entry->nullableValue,     // _In_  const void       *nullableOldValue
                                                   key,                          // _In_  const void       *newKey
                                                   nullableValue,                // _In_  const void       *nullableNewValue
                                                   policyFunctor->nullableData,  // _In_  void             *nullableData
                                                   errorWStr))                   // _Out_ struct Win32WStr *errorWStr
            {
                return false;
            }

            if (NULL != entry->nullableValue)
            {
                entry->nullableValueFreeFunc(entry->nullableValue);  // _In_ const void *keyOrValue
                entry->nullableValue = NULL;
                entry->nullableValueFreeFunc = NULL;  // explicit
            }

            if (NULL == nullableValue)
            {
                entry->nullableValue = NULL;
                entry->nullableValueFreeFunc = NULL;  // explicit
            }
            else {
                entry->nullableValue = nullableValueCopyFunc(nullableValue);  // _In_ const void *keyOrValue
                entry->nullableValueFreeFunc = nullableValueFreeFunc;
            }

            // Intentional: Map size is unchanged; only the value was overwritten.
            return true;
        }
    }

    WIN32_ASSERTF(false,           // _In_ const bool     assertResult
                                   // _In_ const wchar_t *format
                  L"Internal error: Failed to put hash map entry after %zu iterations",
                  map->capacity);  // _In_ ...

    return false;  // unreachable code
}

void
Win32HashMapPutOrAbort(_In_  struct Win32HashMap                       *map,
                       _In_  const void                                *key,
                       _In_  const wchar_t                             *keyDesc,
                       // @Nullable
                       _In_  const void                                *nullableValue,
                       // @Nullable
                       _In_  const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc,
                       // @Nullable
                       _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc,
                       _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor)
{
    WIN32_ASSERT(NULL != keyDesc);

    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;
    if (false == Win32HashMapTryPut(map,                    // _In_  struct Win32HashMap                       *map
                                    key,                    // _In_  const void                                *key
                                    nullableValue,          // _In_  const void                                *nullableValue
                                    nullableValueCopyFunc,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueCopyFunc
                                    nullableValueFreeFunc,  // _In_  const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc
                                    policyFunctor,          // _In_  const struct Win32HashMapPutPolicyFunctor *policyFunctor
                                    &errorWStr))            // _Out_ struct Win32WStr                          *errorWStr
    {
        WIN32_LOGWF(stderr,                                   // _In_ FILE          *fp
                    L"ERROR: Failed to find key: [%ls]\r\n",  // _In_ const wchar_t *format
                    keyDesc);                                 // _In_ ...
        abort();
    }
}

static void
StaticRemove(_In_ struct Win32HashMap *map,
             _In_ const size_t         index)
{
    struct PrivateWin32HashMapEntry *entry = map->entryArr + index;

    map->keyFreeFunc(entry->nullableKey);
    entry->nullableKey = NULL;

    if (NULL != entry->nullableValue)
    {
        entry->nullableValueFreeFunc(entry->nullableValue);
        entry->nullableValue = NULL;
        entry->nullableValueFreeFunc = NULL;
    }

    map->entryCount -= 1;

    // If necessary, shift other entries with same hash code back one index.
    size_t prevIndex = index;
    size_t nextIndex = (index + 1) % map->capacity;
    for (size_t numIter = 2;
         numIter <= map->capacity;
         ++numIter,
             // The modulo operator is a trick to wrap back to index zero.
             prevIndex = (prevIndex + 1) % map->capacity,
             nextIndex = (nextIndex + 1) % map->capacity)
    {
        struct PrivateWin32HashMapEntry *nextEntry = map->entryArr + nextIndex;
        if (NULL == nextEntry->nullableKey)
        {
            break;
        }

        const size_t hashCode = map->keyHashFunc(nextEntry->nullableKey);  // _In_ const void   *key

        const size_t nextIndex2 = hashCode % map->capacity;
        if (nextIndex2 == nextIndex)
        {
            break;
        }

        struct PrivateWin32HashMapEntry *prevEntry = map->entryArr + prevIndex;

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/memcpy-wmemcpy?view=msvc-170
        memcpy(prevEntry,            // void *dest
               nextEntry,            // const void *src
               sizeof(*nextEntry));  // size_t count

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/memset-wmemset?view=msvc-170
        memset(nextEntry,            // void *dest
               0,                    // int c
               sizeof(*nextEntry));  // size_t count
    }
}

bool
Win32HashMapTryRemoveByKey(_In_ struct Win32HashMap *map,
                           _In_ const void          *key)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult

    const size_t index = StaticIndexOfByKey(map,   // _In_ const struct Win32HashMap *map
                                            key);  // _In_ const void                *key

    if (PRIVATE_WIN32_HASH_MAP_KEY_NOT_FOUND == index)
    {
        return false;
    }

    StaticRemove(map,     // _In_ struct Win32HashMap *map
                 index);  // _In_ const size_t         index

    return true;
}

void
Win32HashMapRemoveByKeyOrAbort(_In_ struct Win32HashMap *map,
                               _In_ const void          *key,
                               _In_ const wchar_t       *keyDesc)
{
    if (false == Win32HashMapTryRemoveByKey(map,   // _In_ struct Win32HashMap *map
                                            key))  // _In_ const void          *key
    {
        WIN32_LOGWF(stderr,                                   // _In_ FILE          *fp
                    L"ERROR: Failed to find key: [%ls]\r\n",  // _In_ const wchar_t *format
                    keyDesc);                                 // _In_ ...
        abort();
    }
}

void
Win32HashMapIterate(_In_ const struct Win32HashMap          *map,
                    _In_ const Win32HashMapConsumeEntryFunc  consumeEntryFunc,
                    // @Nullable
                    _In_ void                               *nullableData)
{
    StaticAssertMapValid(map);  // _In_ struct Win32HashMap *map
    WIN32_ASSERT(NULL != consumeEntryFunc);  // _In_ const bool assertResult

    size_t i = 0;
    do {
        const struct PrivateWin32HashMapEntry *entry = map->entryArr + i;
        if (NULL != entry->nullableKey)
        {
            const enum EWin32HashMapIterateNext next = consumeEntryFunc(entry->nullableKey,    // _In_ const void *key
                                                                        entry->nullableValue,  // _In_ void *nullableValue
                                                                        nullableData);         // _In_ void *nullableData
            if (WIN32_HASH_MAP_ITER_NEXT_STOP == next)
            {
                break;
            }
        }
        ++i;
    }
    while (0 != i && i < map->capacity);
}

static const size_t MIN_ITER_INDEX = -1;

struct Win32HashMapIter
Win32HashMapCreateIter(_In_ const struct Win32HashMap *map)
{
    StaticAssertMapValid(map);  // _In_ const struct Win32HashMap *map

    const struct Win32HashMapIter x = {
        .map   = map,
        .index = MIN_ITER_INDEX,
    };
    return x;
}

static void
StaticIterAssertValid(_In_ const struct Win32HashMapIter *iter)
{
    WIN32_ASSERT(NULL != iter);  // _In_ const bool assertResult
    StaticAssertMapValid(iter->map);  // _In_ const struct Win32HashMap *map)

    WIN32_ASSERTF(MIN_ITER_INDEX == iter->index || iter->index <= iter->map->capacity,                 // _In_ const bool     assertResult
                  L"MIN_ITER_INDEX:%zu == iter->index:%zu || iter->index >= iter->map->capacity:%zu",  // _In_ const wchar_t *format
                  MIN_ITER_INDEX, iter->index, iter->map->capacity);                                   // _In_ ...
}

bool
Win32HashMapIterTryNext(_In_  struct Win32HashMapIter  *iter,
                        _Out_ const void              **key,
                        _Out_ void                    **nullableValue)
{
    StaticIterAssertValid(iter);  // _In_ const struct Win32HashMapIter *iter
    WIN32_ASSERT(NULL != key);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != nullableValue);  // _In_ const bool assertResult

// x N N y N
// 0 1 2 3 4
//^
    if (MIN_ITER_INDEX != iter->index
        && iter->index >= iter->map->capacity)
    {
        return false;
    }

    while (true)
    {
        iter->index += 1;
        if (iter->index >= iter->map->capacity)
        {
            return false;
        }

        const struct PrivateWin32HashMapEntry *entry = iter->map->entryArr + iter->index;
        if (NULL != entry->nullableKey)
        {
            *key           = entry->nullableKey;
            *nullableValue = entry->nullableValue;
            return true;
        }
    }
}

