/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_HASH_MAP
#define H_WIN32_COMMON_HASH_MAP

#include "win32.h"
#include "win32_wstr.h"

// TODO: Shall we guarantee iteration order matches insert order ("linked")?

/**
 * Callback function for a key or value.  Can be used for copy or free.
 *
 * @param keyOrValue
 *        must not be {@code NULL}
 */
typedef void
(*Win32HashMapKeyOrValueFunc)(_In_ void *keyOrValue);

/**
 * Callback function to calculate hash code for a hash map key.
 *
 * @param key
 *        must not be {@code NULL}
 */
typedef size_t
(*Win32HashMapKeyHashFunc)(_In_ const void *key);

/**
 * Callback function to copy a key or value.
 *
 * @param keyOrValue
 *        must not be {@code NULL}
 */
typedef void *
(*Win32HashMapKeyOrValueCopyFunc)(_In_ const void *keyOrValue);

/**
 * Function interface to test key equality.
 *
 * @param key1
 *        must never be {@code NULL}
 *
 * @param key2
 *        must never be {@code NULL}
 *
 * @return {@code true} if {@code key1} equals {@code key2}, else {@code false}
 */
typedef bool
(*Win32HashMapKeyIsEqualFunc)(_In_ const void *key1,
                              _In_ const void *key2);

/**
 * This function is useful to call from implementations of {@link Win32HashMapKeyHashFunc()}.
 */
size_t
Win32HashMapKeyBytesHash(_In_ const void   *key,
                         _In_ const size_t  sizeofKey);

/**
 * Opaque structure to hold implementation details of the hash map.
 */
struct Win32HashMap;

// Borrowed from Java HashMap
extern const size_t WIN32_HASH_MAP_DEFAULT_CAPACITY;  // = 16ULL;

extern const size_t WIN32_HASH_MAP_UNLIMITED_CAPACITY;  // = -1ULL;

// Borrowed from Java HashMap
extern const double WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR;  // = 0.75;

/**
 * Creates a new hash map by allocating necessary memory.
 * Values may be heterogeneous, which is important to represent JSON Objects as hash maps.
 *
 * @param capacity
 *        initial number of entries; minimum = 1
 *        See: {@link WIN32_HASH_MAP_DEFAULT_CAPACITY}
 *
 * @param maxCapacity
 *        max number of entries allowed; minimum = 1
 *        If populating a map from tainted/external data source,
 *        set this value carefully, else you may experience memory exhaustion.
 *        See: {@link WIN32_HASH_MAP_UNLIMITED_CAPACITY}
 *
 * @param loadFactor
 *        maximum ratio of used hash map entries versus capacity.
 *        For example, if 75% (0.75), then upto 750 entries can be stored in a hash map with capacity of 1000.
 *        When the next entry (#751) is inserted, the hash map will "grow" to increase capacity by two times.
 *        This value must be greater than zero, but less than or equal to 1.0.
 *        See: {@link WIN32_HASH_MAP_DEFAULT_LOAD_FACTOR}
 *
 * @param keyHashFunc
 *        function pointer to calculate the hash code of key
 *        see: {@link Win32HashMapKeyHashFunc}
 *
 * @param keyIsEqualFunc
 *        function pointer to compare two keys for equality
 *        see: {@link Win32HashMapKeyIsEqualFunc}
 *
 * @param keyCopyFunc
 *        function pointer to copy a key
 *        see: {@link Win32HashMapKeyOrValueCopyFunc}
 *
 * @param keyFreeFunc
 *        function pointer to free a key
 *        see: {@link Win32HashMapKeyOrValueFunc}
 *
 * @return newly allocated hash map
 *
 * @see Win32HashMapFreeOrAbort()
 */
struct Win32HashMap *
Win32HashMapCreate(_In_ const size_t                         capacity,
                   _In_ const size_t                         maxCapacity,
                   _In_ const double                         loadFactor,
                   _In_ const Win32HashMapKeyHashFunc        keyHashFunc,
                   _In_ const Win32HashMapKeyIsEqualFunc     keyIsEqualFunc,
                   _In_ const Win32HashMapKeyOrValueCopyFunc keyCopyFunc,
                   _In_ const Win32HashMapKeyOrValueFunc     keyFreeFunc);

/**
 * Frees each map entry (keys and values), then frees the map struct.
 *
 * @param map
 *        upon return, {@code NULL == *map}
 */
void
Win32HashMapFreeOrAbort(_Inout_ struct Win32HashMap **map);

/**
 * @return current number of entries for {@code map}
 */
size_t
Win32HashMapGetSize(_In_ const struct Win32HashMap *map);

/**
 * @return current entry capacity for {@code map}.
 *         The map is resized if {@code Win32HashMapGetSize() * Win32HashMapGetLoadFactor() > Win32HashMapGetCapacity()}.
 */
size_t
Win32HashMapGetCapacity(_In_ const struct Win32HashMap *map);

/**
 * @return maximum number of entries allowed for {@code map}
 */
size_t
Win32HashMapGetMaxCapacity(_In_ const struct Win32HashMap *map);

/**
 * @return load factor for {@code map}
 */
double
Win32HashMapGetLoadFactor(_In_ const struct Win32HashMap *map);

/**
 * Removes all entries.  Upon return, {@code Win32HashMapGetSize()} will be zero.
 */
void
Win32HashMapClear(_Inout_ struct Win32HashMap *map);

/**
 * Given a key, try to find the mapped value.
 *
 * @param key
 *        must not be {@code NULL}
 *
 * @return if key is found, then pointer to mapped value, else {@code NULL}.
 *         Ownership of this pointer is not passed to the called; it is not safe to free this pointer.
 *
 * @see Win32HashMapGetValueByKeyOrAbort()
 * @see Win32HashMapContainsKey()
 */
// @Nullable
void *
Win32HashMapTryGetValueByKey(_In_ const struct Win32HashMap *map,
                             _In_ const void                *key);

/**
 * This is a convenience function to call {@link Win32HashMapTryGetValueByKey()},
 * then log error and abort if result is {@code NULL}.
 *
 * @param key
 *        must not be {@code NULL}
 *
 * @param keyDesc
 *        human-readable description of parameter {@code key} to be used when logging an error before abort.
 *        Must not be {@code NULL}.
 *
 * @return if key is found, then pointer to mapped value, else log error, then abort.
 *         Ownership of this pointer is not passed to the called; it is not safe to free this pointer.
 *
 * @see Win32HashMapTryGetValueByKey()
 * @see Win32HashMapContainsKey()
 */
void *
Win32HashMapGetValueByKeyOrAbort(_In_ const struct Win32HashMap *map,
                                 _In_ const void                *key,
                                 _In_ const wchar_t             *keyDesc);

/**
 * This is a convenience function to call {@link Win32HashMapTryGetValueByKey()},
 * then return {@code true} if result is not {@code NULL}.
 */
bool
Win32HashMapContainsKey(_In_ const struct Win32HashMap *map,
                        _In_ const void                *key);

/**
 * Implementations should define a policy to accept or reject a hash map put operation.
 * Example (ANY): {@code return true} would accept any type of put operation (the hash map is fully writable).
 * Example (NONE): {@code return false} would reject any type of put operation (the hash map is read-only).
 * Example (NEW_OR_SAME): Allow put new entry or same entry, but not update an existing entry.
 * Example (NEW_ONLY): Allow put new entry, but reject put same entry or update an existing entry.
 * Example (UPDATE_ONLY): Allow update value for existing entry, but reject insert new entry.
 *
 * @param nullableOldKey
 *        key from existing entry that will be overwritten or replaced.
 *        If {@code NULL}, this is a new entry insert.
 *
 * @param nullableOldValue
 *        value from existing entry that will be overwritten or replaced.
 *        If {@code NULL}, this is a new entry insert.
 *
 * @param newKey
 *        key from new entry that will be inserted.
 *        Must never be {@code NULL}.
 *
 * @param nullableNewValue
 *        value from new entry that will be inserted.
 *        May be {@code NULL}.
 *
 * @param nullableData
 *        passed from {@link struct Win32HashMapPutPolicyFunctor}
 *
 * @param errorWStr
 *        if result is {@code false}, implementations should set a human-readable error message.
 *        Example: {@code L"Immutable hash map: Any type of hash map put is not allowed"}
 *
 * @return {@code true} if put is allowed, else {@code false}
 *
 * @see Win32HashMapPutPolicyAny()
 * @see Win32HashMapPutPolicyNone()
 * @see Win32HashMapPutPolicyNewOnly()
 * @see Win32HashMapPutPolicyUpdateOnly()
 */
typedef bool
(*Win32HashMapPutPolicyFunc)(// @Nullable
                             _In_  const void       *nullableOldKey,
                             // @Nullable
                             _In_  const void       *nullableOldValue,
                             _In_  const void       *newKey,
                             // @Nullable
                             _In_  const void       *nullableNewValue,
                             // @Nullable
                             _In_  void             *nullableData,
                             _Out_ struct Win32WStr *errorWStr);

struct Win32HashMapPutPolicyFunctor
{
    const Win32HashMapPutPolicyFunc  policyFunc;
    /**
     * Optional data to be passed to {@link #policyFunc}.
     */
    // @Nullable
    void                            *nullableData;
};

/**
 * Allow all puts -- new and update value.
 *
 * @see Win32HashMapPutPolicyFunc
 */
bool
Win32HashMapPutPolicyAny(// @Nullable
                         _In_  const void       *nullableOldKey,
                         // @Nullable
                         _In_  const void       *nullableOldValue,
                         _In_  const void       *newKey,
                         // @Nullable
                         _In_  const void       *nullableNewValue,
                         // @Nullable
                         _In_  void             *nullableData,
                         _Out_ struct Win32WStr *errorWStr);

/**
 * Do not allow any puts -- new or update value.
 *
 * @see Win32HashMapPutPolicyFunc
 */
bool
Win32HashMapPutPolicyNone(// @Nullable
                          _In_  const void       *nullableOldKey,
                          // @Nullable
                          _In_  const void       *nullableOldValue,
                          _In_  const void       *newKey,
                          // @Nullable
                          _In_  const void       *nullableNewValue,
                          // @Nullable
                          _In_  void             *nullableData,
                          _Out_ struct Win32WStr *errorWStr);

/**
 * Only allow put new entry.  Do not allow update value.
 *
 * @see Win32HashMapPutPolicyFunc
 */
bool
Win32HashMapPutPolicyNewOnly(// @Nullable
                             _In_  const void       *nullableOldKey,
                             // @Nullable
                             _In_  const void       *nullableOldValue,
                             _In_  const void       *newKey,
                             // @Nullable
                             _In_  const void       *nullableNewValue,
                             // @Nullable
                             _In_  void             *nullableData,
                             _Out_ struct Win32WStr *errorWStr);

/**
 * Only allow update value.  Do not allow put new entry.
 *
 * @see Win32HashMapPutPolicyFunc
 */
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
                                _Out_ struct Win32WStr *errorWStr);

/**
 * Try to put an entry into a hash map.  There are two possible results:
 * (1) The key does not exist, and a new entry is added.
 * (2) The key already exists, and the existing entry has its value updated.
 *
 * @param nullableValue
 *        optional value to insert/update.
 *        If {@code NULL}, then {@code nullableValueCopyFunc} and {@code nullableValueFreeFunc} must be {@code NULL}.
 *
 * @param nullableValueCopyFunc
 *        optional function pointer to copy {@code nullableValue} before insert into map.
 *        If {@code NULL}, then {@code nullableValue} and {@code nullableValueFreeFunc} must be {@code NULL}.
 *
 * @param nullableValueFreeFunc
 *        optional function pointer to free the value before remove from map.
 *        If {@code NULL}, then {@code nullableValueCopyFunc} and {@code nullableValueFreeFunc} must be {@code NULL}.
 *
 * @param policyFunctor
 *        policy to control if put is allowed
 *        see: {@link Win32HashMapPutPolicyAny()} and {@link Win32HashMapPutPolicyNone()}
 *
 * @param errorWStr
 *        passed to {@code policyFunc}.
 *        If {@code policyFunc} returns {@code false}, implementations should set a human-readable error message.
 *        If this function returns {@code false}, this value will always be set.
 *
 * @return {@code true} if put is successful.
 *         {@code false} is put fails due to insufficient capacity (full hash map) or failed policy function.
 *
 * @see Win32HashMapPutOrAbort()
 */
bool
Win32HashMapTryPut(_Inout_ struct Win32HashMap                       *map,
                   _In_    const void                                *key,
                   // @Nullable
                   _In_    const void                                *nullableValue,
                   // @Nullable
                   _In_    const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc,
                   // @Nullable
                   _In_    const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc,
                   _In_    const struct Win32HashMapPutPolicyFunctor *policyFunctor,
                   _Out_   struct Win32WStr                          *errorWStr);

/**
 * This is a convenience function to call {@link Win32HashMapTryPut()},
 * then log error and abort if result is {@code false}.
 *
 * @param key
 *        must not be {@code NULL}
 *
 * @param keyDesc
 *        human-readable description of parameter {@code key} to be used when logging an error before abort.
 *        Must not be {@code NULL}.
 *
 * @see Win32HashMapTryPut()
 */
void
Win32HashMapPutOrAbort(_Inout_ struct Win32HashMap                       *map,
                       _In_    const void                                *key,
                       _In_    const wchar_t                             *keyDesc,
                       // @Nullable
                       _In_    const void                                *nullableValue,
                       // @Nullable
                       _In_    const Win32HashMapKeyOrValueCopyFunc       nullableValueCopyFunc,
                       // @Nullable
                       _In_    const Win32HashMapKeyOrValueFunc           nullableValueFreeFunc,
                       _In_    const struct Win32HashMapPutPolicyFunctor *policyFunctor);

/**
 * Given a key, try to remove the associated entry.
 *
 * @param key
 *        must not be {@code NULL}
 *
 * @return {@code true} if key was found and entry was removed, else {@code false}
 *
 * @see Win32HashMapRemoveByKeyOrAbort()
 */
bool
Win32HashMapTryRemoveByKey(_Inout_ struct Win32HashMap *map,
                           _In_    const void          *key);

/**
 * This is a convenience function to call {@link Win32HashMapTryRemoveByKey()},
 * then log error and abort if result is {@code false}.
 *
 * @param key
 *        must not be {@code NULL}
 *
 * @param keyDesc
 *        human-readable description of parameter {@code key} to be used when logging an error before abort.
 *        Must not be {@code NULL}.
 *
 * @see Win32HashMapTryRemoveByKey()
 */
void
Win32HashMapRemoveByKeyOrAbort(_Inout_ struct Win32HashMap *map,
                               _In_    const void          *key,
                               _In_    const wchar_t       *keyDesc);

/**
 * @see Win32HashMapConsumeEntryFunc
 * @see Win32HashMapIterate()
 */
enum EWin32HashMapIterateNext
{
    /* Return this value when iteration should stop. */
    WIN32_HASH_MAP_ITER_NEXT_STOP     = false,
    /* Return this value when iteration should continue. */
    WIN32_HASH_MAP_ITER_NEXT_CONTINUE = true,
};

/**
 * @param nullableData
 *        optional context data for callback
 *
 * @return {@link WIN32_HASH_MAP_ITER_NEXT_STOP} to stop iteration early,
           else return {@link WIN32_HASH_MAP_ITER_NEXT_CONTINUE}
 *
 * @see EWin32HashMapIterateNext
 * @see Win32HashMapIterate()
 */
typedef enum EWin32HashMapIterateNext
(*Win32HashMapConsumeEntryFunc)(_In_ const void *key,
                                // @Nullable
                                _In_ void *nullableValue,
                                // @Nullable
                                _In_ void *nullableData);

/**
 * Iterate entries from the hash map.
 * This is a traditional internal iteration, similar to for-each methods in other collection frameworks.
 *
 * @param map
 *        hash map to iterate entries
 *
 * @param consumeEntryFunc
 *        function pointer callback for each entry in the hash map ({@code map}).
 *        Return {@link WIN32_HASH_MAP_ITER_NEXT_STOP} to stop iteration early.
 *
 * @param nullableData
 *        optional data to pass to {@code consumeEntryFunc} for each entry
 *
 * @see EWin32HashMapIterateNext
 * @see Win32HashMapConsumeEntryFunc
 */
void
Win32HashMapIterate(_In_ const struct Win32HashMap          *map,
                    _In_ const Win32HashMapConsumeEntryFunc  consumeEntryFunc,
                    // @Nullable
                    _In_ void                               *nullableData);

/**
 * This struct is public to allow stack allocation.  Do not touch private data members.
 *
 * @see Win32HashMapCreateIter()
 * @see Win32HashMapIterTryNext()
 */
struct Win32HashMapIter
{
    const struct Win32HashMap *map;
    /** Private data member: Do not modify this value. */
    size_t                     index;
};

/**
 * Initialises a new iterator struct.  No allocation is done.  This struct may be stored on the stack.
 *
 * @see Win32HashMapIterTryNext()
 */
struct Win32HashMapIter
Win32HashMapCreateIter(_In_ const struct Win32HashMap *map);

/**
 * Attempts to iterate over the next hash map entry.
 *
 * This is a traditional external iteration, similar to iterators in other collection frameworks.
 *
 * @param iter
 *        pointer to iterator struct
 *
 * @param key
 *        output pointer to key for each hash map entry.  Must not be {@code NULL}.
 *        If return value is {@code true}, then {@code *key} will not be {@code NULL}.
 *        Ownership of this value is not passed to the caller.  It is not safe to free this value.
 *
 * @param nullableValue
 *        output pointer to (nullable) value for each hash map entry.  Must not be {@code NULL}.
 *        If return value is {@code true}, then {@code *nullableValue} may be {@code NULL}.
 *        Ownership of this value is not passed to the caller.  It is not safe to free this value.
 *
 * @return if {@code true}, then both {@code *key} and {@code *nullableValue} will be set.
 *         Else, it is not safe to use {@code *key} and {@code *nullableValue}.
 *
 * @see Win32HashMapCreateIter()
 */
bool
Win32HashMapIterTryNext(_In_  struct Win32HashMapIter  *iter,
                        _Out_ const void              **key,
                        _Out_ void                    **nullableValue);

#endif  // H_WIN32_COMMON_HASH_MAP

