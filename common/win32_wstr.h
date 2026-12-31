/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WSTR
#define H_WIN32_COMMON_WSTR

#include "win32.h"

/**
 * All values below are mutually exclusive and cannot be combined with bitwise operations.
 */
enum EWin32WStrFlag
{
    /**
     * {@link Win32WStr#wcharArr} points to a unmodifable string literal, e.g., L"" or L"abc",
     * that is (most likely) stored in read-only memory, e.g., {@code .rodata}.
     * String chars are constant and not mutable.  It is not safe to free the string.
     * Can read ?  Yes
     * Can write?  No
     * Can free ?  No
     *
     * Ex: {@code struct Win32WStr wstr = WIN32_WSTR_FROM_CONST_LITERAL(L"abc123");}
     *
     * Ref: https://en.cppreference.com/w/c/language/string_literal
     */
    WIN32_WSTR_DATA_CONST_LITERAL = 1,  // 1 << 0
    /**
     * {@link Win32WStr#wcharArr} points to a modifiable char array that is allocated on the stack.
     * String chars are not constant and mutable.  It is not safe to free the string.
     * Can read ?  Yes
     * Can write?  Yes
     * Can free ?  No
     * 
     * Ex: {@code wchar_t wcharArr[] = L"abc123";
     *            struct Win32WStr wstr = WIN32_WSTR_FROM_MUTABLE_WCHAR_ARR(wcharArr);}
     */
    WIN32_WSTR_DATA_STACK_ALLOC   = 2,  // 1 << 1
    /**
     * {@link Win32WStr#wcharArr} points to a modifiable char array that is allocated on the heap.
     * String chars are not constant and mutable.  It is safe to free the string.
     * Can read ?  Yes
     * Can write?  Yes
     * Can free ?  Yes
     *
     * Ex: {@code struct Win32WStr wstr = WIN32_WSTR_FROM_CONST_LITERAL(L"abc123");
     *            struct Win32WStr wstr2 = {0};
     *            Win32WStrCopyWStr(&wstr2,  // _Inout_ struct Win32WStr       *destWStr
     *                              &wstr);  // _In_    const struct Win32WStr *srcWStr}
     */
    WIN32_WSTR_DATA_HEAP_ALLOC    = 4,  // 1 << 2
    /**
     * Flag mask for data (struct members) memory allocation.
     * This can be used to extract the data memory allocation flag from {@link Win32WStr#flags}.
     */
    WIN32_WSTR_DATA_MASK          = (WIN32_WSTR_DATA_CONST_LITERAL
                                     | WIN32_WSTR_DATA_STACK_ALLOC
                                     | WIN32_WSTR_DATA_HEAP_ALLOC),
    /**
     * {@link Win32WStr} is allocated on the stack.
     */
    WIN32_WSTR_STRUCT_STACK_ALLOC = 8,  // 1 << 3
    /**
     * {@link Win32WStr} is allocated on the heap.
     */
    WIN32_WSTR_STRUCT_HEAP_ALLOC  = 16,  // 1 << 4
    /**
     * Flag mask for struct memory allocation.
     * This can be used to extract the struct memory allocation flag from {@link Win32WStr#flags}.
     */
    WIN32_WSTR_STRUCT_MASK        = (WIN32_WSTR_STRUCT_STACK_ALLOC
                                     | WIN32_WSTR_STRUCT_HEAP_ALLOC),
};

/**
 * Wide C-string of {@code wchar_t} with length.
 *
 * @see WIN32_WSTR_EMPTY
 */
struct Win32WStr
{
    /**
     * This is a wide C-string that is always null-terminated and never {@code NULL}.
     */
    // @EmptyStringAllowed
    wchar_t             *arr;
    /**
     * Count of chars in {@link #arr}, not including trailing null char.  Can be zero.  Always equal to: {@code wcslen(arr)}.
     * Ex: {@code L"abc"} has len 3.
     * Ex: {@code L""   } has len 0.
     */
    size_t               len;
    /**
     * A single attribute flag about this instance.
     * Zero is not a valid value.
     */
    enum EWin32WStrFlag  flags;
};

extern const struct Win32WStr WIN32_WSTR_EMPTY;  // = WIN32_WSTR_FROM_CONST_LITERAL(L"");

/**
 * Intentional: Cast to {@code const struct WStr} to make compatible with both initialisation and assignment.
 * Ref: https://stackoverflow.com/a/30789420/257299
 *
 * @param wcharArrLiteral
 *        must be a const C-string literal, e.g.,
 *        {@code const struct Win32WStr wstr = WIN32_WSTR_FROM_CONST_LITERAL(L"abc");}
 *        or:
 *        {@code const wchar_t wcharArr[] = L"abc123";
 *               const struct Win32WStr wstr = WIN32_WSTR_FROM_CONST_LITERAL(wcharArr);}
 *
 *        IMPORTANT: A compiler error will be generated if the input is a pointer, not an array.
 *        This code will fail at compile-time:
 *        {@code const wchar_t *wcharArr = L"abc123";
 *               const struct Win32WStr wstr = WIN32_WSTR_FROM_CONST_LITERAL(wcharArr);}
 *
 * @return const struct WStr
 *
 * @see WIN32_WSTR_EMPTY
 */
#define WIN32_WSTR_FROM_CONST_LITERAL(/* @EmptyStringAllowed wchar_t[] */ wcharArrLiteral)                         \
    ((const struct Win32WStr) {                                                                                    \
        .arr   = (wchar_t *) (wcharArrLiteral),                                                                    \
        .len   = ((sizeof(wcharArrLiteral) / sizeof((wcharArrLiteral)[0])) - ((size_t) 1)                          \
                  + (0 * sizeof(char[__builtin_types_compatible_p(__typeof__(wcharArrLiteral),                     \
                                                                  __typeof__(&(wcharArrLiteral)[0])) ? -1 : 1]))), \
        .flags = (WIN32_WSTR_DATA_CONST_LITERAL | WIN32_WSTR_STRUCT_STACK_ALLOC)                                   \
    })

/**
 * @param wcharArr
 *        must be a stack-allocated wchar_t array, e.g.,
 *        {@code wchar_t wcharArr[] = L"abc123";
 *               struct Win32WStr wstr = WIN32_WSTR_FROM_STACK_ALLOC(wcharArr);
 *        }
 *
 * @return const struct WStr
 */
#define WIN32_WSTR_FROM_STACK_ALLOC(/* @EmptyStringAllowed wchar_t[] */ wcharArr) \
    ((const struct Win32WStr) {                                                   \
        .arr   = (wchar_t *) (wcharArr),                                          \
        .len   = wcslen(wcharArr),                                                \
        .flags = (WIN32_WSTR_DATA_STACK_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC)    \
    })

/**
 * @param wcharArr
 *        must be a heap-allocated wchar_t array, e.g.,
 *        {@code wchar_t *wcharArr = malloc(sizeof(L"abc123"));
 *               wcscpy(wcharArr, L"abc123");
 *               struct Win32WStr wstr = WIN32_WSTR_FROM_HEAP_ALLOC(wcharArr);
 *        }
 *
 * @return const struct WStr
 */
#define WIN32_WSTR_FROM_HEAP_ALLOC(/* @EmptyStringAllowed wchar_t* */ wcharArr) \
    ((const struct Win32WStr) {                                                 \
        .arr   = (wchar_t *) (wcharArr),                                        \
        .len   = wcslen(wcharArr),                                              \
        .flags = (WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC)   \
    })

/**
 * Assert that {@code wstr} is not {@code NULL} and {@code wstr->len} is reasonable
 * What is "reasonable"?  {@code NULL} and {@code L""} are length zero, and everything else has length > 0.
 */
void
Win32WStrAssertValid(// @EmptyStringAllowed
                     _In_ const struct Win32WStr *wstr);

/**
 * If heap allocated, then free memory in {@link Win32WStr#arr}.
 * All instances, regardless of flags, are reset to {@link WIN32_WSTR_EMPTY}.
 */
void
Win32WStrFreeDataOrAbort(// @EmptyStringAllowed
                         _Inout_ struct Win32WStr *wstr);

/**
 * Calls {@link Win32WStrFreeDataOrAbort()}, then frees {@code struct Win32WStr}.
 * Upon return, {@code NULL == *wstr}.
 */
void
Win32WStrFreeOrAbort(// @EmptyStringAllowed
                     _Inout_ struct Win32WStr **wstr);

// What are the possible data copies allowed?
// literal -> literal: ==
// literal -> heap
// stack -> stack    : ==
// stack -> heap
// heap -> heap      : ==

// What are the possible struct copies allowed?
// stack -> stack
// stack -> heap
// heap -> heap
void
Win32WStrCopyWStrData(_Inout_ struct Win32WStr          *destWStr,
                      _In_    const enum EWin32WStrFlag  destDataFlag,
                      // @EmptyStringAllowed
                      _In_    const struct Win32WStr    *srcWStr);

void
Win32WStrCopyWStrData2(_Inout_ struct Win32WStr          *destWStr,
                       _In_    const enum EWin32WStrFlag  destDataFlag,
                       // @EmptyStringAllowed
                       _In_    const struct Win32WStr    *srcWStr,
                       _In_    const size_t               srcWStrOffset,
                       _In_    const size_t               srcWStrCharCount);

struct Win32WStr *
Win32WStrCopyWStr(_In_ const enum EWin32WStrFlag  destDataFlag,
                  _In_ const struct Win32WStr    *srcWStr);

struct Win32WStr *
Win32WStrCopyWStr2(_In_ const enum EWin32WStrFlag  destDataFlag,
                   _In_ const struct Win32WStr    *srcWStr,
                   _In_ const size_t               srcWStrOffset,
                   _In_ const size_t               srcWStrCharCount);

/**
 * @return {@code true} if {@code wstr->len} is zero; else {@code false}
 */
/*
bool
Win32WStrIsEmpty(// @EmptyStringAllowed
                 _In_ const struct Win32WStr *wstr);
*/

int
Win32WStrCmp(// @EmptyStringAllowed
             _In_ const struct Win32WStr *wstr1,
             // @EmptyStringAllowed
             _In_ const struct Win32WStr *wstr2);

int
Win32WStrCmpCaseInsensitive(// @EmptyStringAllowed
                            _In_ const struct Win32WStr *wstr1,
                            // @EmptyStringAllowed
                            _In_ const struct Win32WStr *wstr2);

/**
 * Trim chars from begin (left) or end (right) of a wide C-string.
 *
 * @param wstr
 *        wide C-string from which to trim chars
 *
 * @param eWStrTrimFlags
 *        one or both sides of {@code wstr} to trim -- {@code WIN32_WSTR_TRIM_BEGIN} and/or {@code WIN32_WSTR_TRIM_END}
 *
 * @param wstrWCharPredicateFunc
 *        tests if each {@code wchar_t} of {@code wstr} shall be trimmed.
 *        Ex: {@link iswspace()}
 *
 * @see Win32WStrTrimSpace()
 */
/*
void
Win32WStrTrim(// @EmptyStringAllowed
              _Inout_ struct Win32WStr                  *wstr,
              _In_    const enum EWin32WStrTrimFlag      eWStrTrimFlags,
              _In_    const Win32WStrWCharPredicateFunc  wstrWCharPredicateFunc);
*/

/**
 * This is a convenience function to call {@link Win32WStrTrim()}
 * where {@code eWStrTrimFlags} is {@code WIN32_WSTR_TRIM_BEGIN}
 * and {@code wstrWCharPredicateFunc} is {@link iswspace()}.
 */
/*
void
Win32WStrTrimSpaceLeft(// @EmptyStringAllowed
                       _Inout_ struct Win32WStr *wstr);
*/

/**
 * This is a convenience function to call {@link Win32WStrTrim()}
 * where {@code eWStrTrimFlags} is {@code WIN32_WSTR_TRIM_END}
 * and {@code wstrWCharPredicateFunc} is {@link iswspace()}.
 */
/*
void
Win32WStrTrimSpaceRight(// @EmptyStringAllowed
                        _Inout_ struct Win32WStr *wstr);
*/

/**
 * This is a convenience function to call {@link Win32WStrTrim()}
 * where {@code eWStrTrimFlags} is {@code WIN32_WSTR_TRIM_BEGIN | WIN32_WSTR_TRIM_END}
 * and {@code wstrWCharPredicateFunc} is {@link iswspace()}.
 */
void
Win32WStrTrimSpace(// @EmptyStringAllowed
                   _Inout_ struct Win32WStr *wstr);

/**
 * Sets a {@link struct Win32WStr} instance from a heap-allocated wide C-string (null terminated).
 * <p>
 * See macros: {@link WIN32_WSTR_FROM_CONST_LITERAL()} and {@link WIN32_WSTR_FROM_STACK()}.
 *
 * @param wstr
 *        always free-before-use with {@link #Win32WStrFreeOrAbort()}.
 *        All fields are set upon return.
 *
 * @param srcWCharArr
 *        heap-allocated wide C-string (null terminated)
 */
/*
void
Win32WStrSetWCharArrFromHeap(_Inout_ struct Win32WStr *wstr,
                             // @EmptyStringAllowed
                             _In_    const wchar_t    *srcWCharArr);
*/
/**
 * To compare against a string literal, try:
 * <pre>{@code
 * struct WStr leftWStr = ...;
 * if (0 == WStrCompare(&leftWStr, &WSTR_FROM_LITERAL(L"my string literal"))) ...
 * }</pre>
 */
/*
int
Win32WStrCompare(// @EmptyStringAllowed
                 _In_ const struct Win32WStr *wstrLeft,
                 // @EmptyStringAllowed
                 _In_ const struct Win32WStr *wstrRight);
*/

/**
 * Copies from a source wide C-string to a destination wide C-string.
 *
 * @param destWStr
 *        destination wide C-string.  Always free-before-use with {@link #Win32WStrFreeOrAbort()}.
 *
 * @param srcWCharArr
 *        source wide C-string.  Empty string is allowed.
 *
 * @param srcWCharCount
 *        number of wide chars to copy from {@code srcWCharArr}, not including trailing NULL char.
 *        Zero is allowed, which will result in {@code destWStr} being an empty string, e.g., {@code L""}.
 *
 * @see Win32WStrCopyWStr()
 */
void
Win32WStrCopyWCharArr(_Inout_ struct Win32WStr *destWStr,
                      // @EmptyStringAllowed
                      _In_    const wchar_t    *srcWCharArr,
                      _In_    const size_t      srcWCharCount);

/**
 * Copies from a source wide C-string to a destination wide C-string.
 *
 * @param destWStr
 *        destination wide C-string.  Always free-before-use with {@link #Win32WStrFreeOrAbort()}.
 *
 * @param srcWStr
 *        source wide C-string.  Empty string is allowed.
 *
 * @see Win32WStrCopyWCharArr()
 */
/*
void
Win32WStrCopyWStr(_Inout_ struct Win32WStr       *destWStr,
                  // @EmptyStringAllowed
                  _In_    const struct Win32WStr *srcWStr);
*/
/**
 * Calls {@link swprintf()} to format a string.
 *
 * @param destWStr
 *        destination wide C-string to receive the formatted result.
 *        Always free-before-use with {@link #Win32WStrFreeOrAbort()}.
 *
 * @param errorWStr
 *        only set on failure.  Always free-before-use with {@link #Win32WStrFreeOrAbort()}.
 *
 * @param format
 *        defines how the final wide C-string will be generated, e.g., {@code L"size: %zu"}
 *
 * @param ...
 *        zero or more args used by {@code format} to create final wide C-string stored in {@code destWStr}
 *
 * @return {@code true} on success, and {@code errorWStr} will be unset.
 *         Else, {@code false} on failure, and {@code errorWStr will be set}.
 *
 * @see Win32WStrSprintf()
 */
bool
Win32WStrTrySprintf(_Inout_ struct Win32WStr *destWStr,
                    _Inout_ struct Win32WStr *errorWStr,
                    // @EmptyStringAllowed
                    _In_    const wchar_t    *format,
                    _In_    ...);

/**
 * This is a convenience function to call {@link Win32WStrTrySprintf()}.  If result is {@code false},
 * then print error message to {@link stderr} and call {@link abort()}.
 */
void
Win32WStrSprintf(_Inout_ struct Win32WStr *destWStr,
                 // @EmptyStringAllowed
                 _In_    const wchar_t    *format,
                 _In_    ...);

/**
 * Calls {@link swprintf()} to format a string.
 *
 * @param destWStr
 *        destination wide C-string to receive the formatted result.
 *        Always free-before-use with {@link #Win32WStrFreeOrAbort()}.
 *
 * @param errorWStr
 *        only set on failure.  Always free-before-use with {@link #Win32WStrFreeOrAbort()}.
 *
 * @param format
 *        defines how the final wide C-string will be generated, e.g., {@code L"size: %zu"}
 *
 * @param ...
 *        zero or more args used by {@code format} to create final wide C-string stored in {@code destWStr}
 *
 * @return {@code true} on success, and {@code errorWStr} will be unset.
 *         Else, {@code false} on failure, and {@code errorWStr will be set}.
 *
 * @see Win32WStrTrySprintf()
 */
bool
Win32WStrTrySprintfV(_Inout_ struct Win32WStr *destWStr,
                     _Inout_ struct Win32WStr *errorWStr,
                     // @EmptyStringAllowed
                     _In_    const wchar_t    *format,
                     _In_    va_list           ap);

/**
 * This is a convenience function to call {@link Win32WStrTrySprintfV()}.  If result is {@code false},
 * then print error message to {@link stderr} and call {@link abort()}.
 */
void
Win32WStrSprintfV(_Inout_ struct Win32WStr *destWStr,
                  // @EmptyStringAllowed
                  _In_    const wchar_t    *format,
                  _In_    va_list           ap);

/**
 * Function signature matches {@link Win32HashMapKeyHashFunc}.
 */
size_t
Win32WStrHashMapKeyHash(_In_ const void *key);

/**
 * Function signature matches {@link Win32HashMapKeyIsEqualFunc}.
 */
bool
Win32WStrHashMapKeyIsEqual(_In_ const void *key1,
                           _In_ const void *key2);

/**
 * Function signature matches {@link Win32HashMapKeyOrValueCopyFunc}.
 */
void *
Win32WStrHashMapKeyOrValueCopy(_In_ const void *keyOrValue);

/**
 * Function signature matches {@link Win32HashMapKeyOrValueFunc}.
 */
void
Win32WStrHashMapKeyOrValueFreeOrAbort(_In_ void *keyOrValue);

/*
    // Ref: https://learn.microsoft.com/ja-jp/cpp/c-runtime-library/reference/sprintf-sprintf-l-swprintf-swprintf-l-swprintf-l?view=msvc-170
    // "The functions return the number of wide characters written, excluding the terminating null wide character
    //  in case of the functions swprintf() and vswprintf().  They return -1 when an error occurs."
bool
WStrSprintf2(_Inout_ struct WStr   *destWStr,
             _In_    FILE          *lpErrorStream,
             // @EmptyStringAllowed
             _In_    const wchar_t *lpFormatWCharArr,
             _In_    ...);

void
WStrSprintfV(_Inout_ struct WStr   *destWStr,
             // @EmptyStringAllowed
             _In_    const wchar_t *lpFormatWCharArr,
             _In_    va_list        ap);

# TODO: Do not over-expose the API!  Only add what is necessary!
bool
WStrSprintfV2(_Inout_ struct WStr   *destWStr,
              _In_    FILE          *lpErrorStream,
              // @EmptyStringAllowed
              _In_    const wchar_t *lpFormatWCharArr,
              _In_    va_list        ap);
*/

/**
 * Concatenate two WStr objects.
 *
 * @param destWStr
 *        destination Wstr.  If non-empty, free, then malloc new WStr.
 * 
 * @param lpSrcWStr
 *        first WStr to concatenate
 * 
 * @param lpSrcWStr2
 *        second WStr to concatenate
 */
/*
void
WStrConcat(_Inout_ struct WStr       *destWStr,
           // @EmptyStringAllowed
           _In_    const struct WStr *lpSrcWStr,
           // @EmptyStringAllowed
           _In_    const struct WStr *lpSrcWStr2);
*/

/**
 * Concatenate two or more WStr objects.
 *
 * @param destWStr
 *        destination Wstr.  If non-empty, free, then malloc new WStr.
 * 
 * @param lpSrcWStr
 *        first WStr to concatenate
 * 
 * @param lpSrcWStr2
 *        second WStr to concatenate
 * 
 * @param ...
 *        zero or more additional WStr objects to concatenate.
 *        Last value must be NULL.
 */
/*
void
WStrConcatMany(_Inout_ struct WStr       *destWStr,
               // @EmptyStringAllowed
               _In_    const struct WStr *lpSrcWStr,
               // @EmptyStringAllowed
               _In_    const struct WStr *lpSrcWStr2, 
               // @EmptyStringAllowed
               _In_    ...);

// Maybe: WStrInsert, WStrAppend

enum EWStrTrim
{
    WSTR_LTRIM = 1,
    WSTR_RTRIM = 2,
};

typedef int (*WStrCharPredicateFunc)(_In_ const wchar_t ch);

void
WStrTrim(// @EmptyStringAllowed
         _Inout_ struct WStr                 *wstr,
         _In_    const enum EWStrTrim         eWStrTrim,
         _In_    const WStrCharPredicateFunc  fpWStrCharPredicateFunc);

void
WStrLTrimSpace(// @EmptyStringAllowed
               _Inout_ struct WStr *wstr);

void
WStrRTrimSpace(// @EmptyStringAllowed
               _Inout_ struct WStr *wstr);

void
WStrTrimSpace(// @EmptyStringAllowed
              _Inout_ struct WStr *wstr);

extern const int UNLIMITED_MIN_TOKEN_COUNT;  // = -1;
extern const int UNLIMITED_MAX_TOKEN_COUNT;  // = -1;

// Matches WStrTrimSpace(), etc.
typedef void (*WStrConsumerFunc)(// @EmptyStringAllowed
                                 _Inout_ struct WStr *wstr);

struct WStrSplitOptions
{
    int              iMinTokenCount;  // UNLIMITED_MIN_TOKEN_COUNT for unlimited
    int              iMaxTokenCount;  // UNLIMITED_MAX_TOKEN_COUNT for unlimited
    WStrConsumerFunc fpNullableWStrConsumerFunc;
};

void
WStrSplit(// @EmptyStringAllowed
          _In_    const struct WStr             *lpWStrText,
          _In_    const struct WStr             *lpWStrDelim,
          _In_    const struct WStrSplitOptions *lpOptions,
          _Inout_ struct WStrArr                *lpTokenWStrArr);

void
WStrSplitNewLine(// @EmptyStringAllowed
                 _In_    const struct WStr             *lpWStrText,
                 _In_    const struct WStrSplitOptions *lpOptions,
                 _Inout_ struct WStrArr                *lpTokenWStrArr);

void
WStrJoin(_In_    const struct WStrArr *lpWStrArr,
         // @EmptyStringAllowed
         _In_    const struct WStr    *lpDelimWStr,
         _Inout_ struct WStr          *destWStr);

void
WStrFileWrite(_In_ const wchar_t     *lpFilePath,
              _In_ const UINT         codePage,  // Ex: CP_UTF8
              // @EmptyStringAllowed
              _In_ const struct WStr *wstr);

void
WStrFileRead(_In_    const wchar_t *lpFilePath,
             _In_    const UINT     codePage,  // Ex: CP_UTF8
             _Inout_ struct WStr   *destWStr);

void
Win32WStrFromStackTrace(_Inout_ struct Win32WStr *wstr);
*/

#endif  // H_COMMON_WSTR

