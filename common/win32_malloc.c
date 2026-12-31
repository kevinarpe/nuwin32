/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_malloc.h"
#include "win32_last_error.h"
#include "win32_log.h"
#include <assert.h>  // required for assert
#include <stdlib.h>  // required for assert on MinGW

static size_t
StaticSafeUnsignedMultiplyOrAbort(_In_ const size_t numItem,
                                  _In_ const size_t sizeOfEachItem)
{
    assert(numItem > 0);
    assert(sizeOfEachItem > 0);

    const size_t product = numItem * sizeOfEachItem;
    const size_t numItem2 = product / sizeOfEachItem;
    if (numItem != numItem2)
    {
        WIN32_LOGWF(stderr,                                 // _In_ FILE          *fp
                                                            // _In_ const wchar_t *format
                    L"ERROR: numItem[%zu] * sizeOfEachItem[%zu] overflows with a value greater than %zu",
                    numItem, sizeOfEachItem, (size_t) -1);  // _In_ ...
        abort();
    }

    return product;
}

static HANDLE
StaticGetProcessHeapOrAbort()
{
    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/heapapi/nf-heapapi-getprocessheap
    const HANDLE processHeap = GetProcessHeap();
    if (NULL == processHeap)
    {
        Win32LastErrorFPutWSOrAbort(stderr,                // _In_ FILE          *lpStream
                                    L"GetProcessHeap()");  // _In_ const wchar_t *lpMessage
    }
    return processHeap;
}

void *
Win32CAllocOrAbort(_In_ const size_t numItem,
                   _In_ const size_t sizeOfEachItem)
{
    const size_t numBytes = StaticSafeUnsignedMultiplyOrAbort(numItem,          // _In_ const size_t numItem
                                                              sizeOfEachItem);  // _In_ const size_t sizeOfEachItem

    const HANDLE processHeap = StaticGetProcessHeapOrAbort();

    // Ref: https://docs.microsoft.com/en-us/windows/win32/api/heapapi/nf-heapapi-heapalloc
    void *p = HeapAlloc(processHeap,                    // [in] HANDLE hHeap
                          (DWORD) (                     // [in] DWORD                  dwFlags
                              HEAP_GENERATE_EXCEPTIONS  // "The operating-system raises an exception to indicate a function failure,
                                                        //  such as an out-of-memory condition, instead of returning NULL."
                              | HEAP_ZERO_MEMORY),      // "If the reallocation request is for a larger size,
                                                        //  the additional region of memory beyond the original size
                                                        //  be initialized to zero. The contents of the memory block
                                                        //  up to its original size are unaffected."
                        numBytes);                      // [in] SIZE_T dwBytes
    return p;
}

// @Nullable
void *
Win32ReAllocOrAbort(_In_ void         *origPtr,
                    _In_ const size_t  numItem,
                    _In_ const size_t  sizeOfEachItem)
{
    assert(NULL != origPtr);

    if (0 == numItem || 0 == sizeOfEachItem)
    {
        Win32FreeOrAbort(&origPtr);  // _Inout_ void **p
        return NULL;
    }

    const size_t numBytes = StaticSafeUnsignedMultiplyOrAbort(numItem,          // _In_ const size_t numItem
                                                              sizeOfEachItem);  // _In_ const size_t sizeOfEachItem

    const HANDLE processHeap = StaticGetProcessHeapOrAbort();

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/heapapi/nf-heapapi-heaprealloc
    void *p = HeapReAlloc(processHeap,                  // [in] HANDLE                 hHeap
                          (DWORD) (                     // [in] DWORD                  dwFlags
                              HEAP_GENERATE_EXCEPTIONS  // "The operating-system raises an exception to indicate a function failure,
                                                        //  such as an out-of-memory condition, instead of returning NULL."
                              | HEAP_ZERO_MEMORY),      // "If the reallocation request is for a larger size,
                                                        //  the additional region of memory beyond the original size
                                                        //  be initialized to zero. The contents of the memory block
                                                        //  up to its original size are unaffected."
                          origPtr,                      // [in] _Frees_ptr_opt_ LPVOID lpMem
                          numBytes);                    // [in] SIZE_T                 dwBytes
    return p;
}

void
Win32FreeOrAbort(_Inout_ void **p)
{
    assert(NULL != p);

    if (NULL != *p)
    {
        const HANDLE processHeap = StaticGetProcessHeapOrAbort();

        // Ref: https://docs.microsoft.com/en-us/windows/win32/api/heapapi/nf-heapapi-heapfree
        if (FALSE == HeapFree(processHeap,  // [in] HANDLE                 hHeap
                              0,            // [in] DWORD                  dwFlags
                              *p))          // [in] _Frees_ptr_opt_ LPVOID lpMem
        {
            Win32LastErrorFPrintFWOrAbort(stderr,                                    // _In_ FILE          *stream
                                          L"HeapFree(processHeap:%p, 0, *p:%p/%p)",  // _In_ const wchar_t *format
                                          processHeap, p, *p);                       // ...
        }
        *p = NULL;
    }
}

void
Win32DoNotFreeData(__attribute__((unused))
                   _In_ void *key)
{
    // Intentional: Do nothing
}

