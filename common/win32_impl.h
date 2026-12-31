/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#ifndef H_WIN32_COMMON_IMPL
#define H_WIN32_COMMON_IMPL

// Collection of macros that should only be included in .c files (implementations).

#define WIN32_DEBUG_BREAKPOINT \
    do { \
        __attribute__((unused)) \
        int dummy = 1; \
    } \
    while (0)

#define WIN32_ARRAY_SIZE(arr) \
    (sizeof(arr) / sizeof((arr)[0]))

#endif  // H_WIN32_COMMON_IMPL

