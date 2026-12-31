/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_WSTR_SPLIT
#define H_WIN32_COMMON_WSTR_SPLIT

#include "win32_wstr_arr.h"

extern const size_t WIN32_WSTR_SPLIT_MIN_TOKEN_COUNT;            // = 1ULL;
extern const size_t WIN32_WSTR_SPLIT_UNLIMITED_MAX_TOKEN_COUNT;  // = ULLONG_MAX;

/**
 * Matches {@link WStrTrimSpace()}
 */
typedef void (*Win32WStrConsumeFunc)(// @EmptyStringAllowed
                                     _Inout_ struct Win32WStr *wstr);

/**
 * @see WIN32_WSTR_SPLIT_OPTIONS_DEFAULT
 */
struct Win32WStrSplitOptions
{
    /**
     * Must be less or equal to {@link #maxTokenCount}.
     * Minimum is 1 (one): {@link WIN32_WSTR_SPLIT_MIN_TOKEN_COUNT}
     */
    size_t               minTokenCount;
    /** 
     * Must be greater or equal to {@link #minTokenCount}.
     * Use {@link WIN32_WSTR_SPLIT_UNLIMITED_MAX_TOKEN_COUNT} for unlimited token count.
     */
    size_t               maxTokenCount;
    /** @see Win32WStrTrimSpace() */
    // @Nullable
    Win32WStrConsumeFunc nullableWStrConsumeFunc;
    /** If {@code true}, then exclude empty tokens (after trim) from the result. */
    bool                 discardEmptyTokens;
};

extern const struct Win32WStrSplitOptions WIN32_WSTR_SPLIT_OPTIONS_DEFAULT;  /** = \
    ((const struct Win32WStrSplitOptions) {
        .minTokenCount           = 1,
        .maxTokenCount           = WIN32_UNLIMITED_MAX_TOKEN_COUNT,
        .nullableWStrConsumeFunc = NULL,
        .discardEmptyTokens      = false,
    });
*/

/**
 * Split input wide C-string by wide C-string delimiter, the store tokens in a wide C-string array.
 * If the operation fails for any reason, the return result is {@code false}
 * and {@code errorWStr} is set with a human-readable error message.
 *
 * @param wstrText
 *        wide C-string to split
 *
 * @param wstrDelim
 *        wide C-string delimited to split {@code wstrText}.  Must not be empty.
 *
 * @param options
 *        controls how the split executes
 *
 * @param tokenWStrArr
 *        always free-before-use with {@link Win32WStrArrFree()}.
 *        Tokens split from {@code wstrText} are stored in this wide C-string array.
 *
 * @param errorWStr
 *        output error string if return result is {@code false}
 *
 * @return {@code true} on success and {@code errorWStr} is unset.
 *         If number of tokens is less than {@code options->minTokenCount},
 *         {@code false} is returned and {@code errorWStr} is set with a human-readable error message.
 */
bool
Win32WStrSplitTry(// @EmptyStringAllowed
                  _In_    const struct Win32WStr             *wstrText,
                  _In_    const struct Win32WStr             *wstrDelim,
                  _In_    const struct Win32WStrSplitOptions *options,
                  _Inout_ struct Win32WStrArr                *tokenWStrArr,
                  _Out_   struct Win32WStr                   *errorWStr);

#endif  // H_WIN32_COMMON_WSTR_SPLIT

