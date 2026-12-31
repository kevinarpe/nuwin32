/**
 * Copyright (C) Kevin Connor ARPE (kevinarpe@gmail.com)
 *
 * This file is part of NuWin32/Common.
 * NuWin32/Common is free software under the GNU GPL v3 or later.
 * See the LICENSE file or https://www.gnu.org/licenses/ for details.
 */
#include "win32_stack_trace.h"
#include "win32_assert.h"  // required for WIN32_ASSERT()
#include "win32_impl.h"
#include <assert.h>
#include <dbghelp.h>

bool
Win32StackTraceTryFPutS(_In_  FILE             *stream,
                        _Out_ struct Win32WStr *errorWStr)
{
    assert(NULL != stream);
    assert(NULL != errorWStr);

    static bool staticIsRunning = false;
    if (staticIsRunning)
    {
        *errorWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"ERROR: Internal error: Recursive call to Win32StackTraceTryFPutS()");
        fwprintf(stderr, L"%ls\n", errorWStr->arr);
        return false;
    }

    bool result = false;

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-getcurrentprocess
    const HANDLE hProcess = GetCurrentProcess();

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/nf-dbghelp-symsetoptions
    __attribute__((unused))
    const DWORD symOptions =
        SymSetOptions((DWORD) (  // [in] DWORD SymOptions
            SYMOPT_LOAD_LINES    // "Loads line number information."
            | SYMOPT_UNDNAME));  // "All symbols are presented in undecorated form."

    // Ref: https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/nf-dbghelp-syminitialize
    if (FALSE == SymInitialize(hProcess,  // [in]           HANDLE hProcess
                               NULL,      // [in, optional] PCSTR  UserSearchPath
                               TRUE))     // [in]           BOOL   fInvadeProcess
    {
        *errorWStr = WIN32_WSTR_FROM_CONST_LITERAL(L"ERROR: FALSE == SymInitialize(hProcess, ...)");
        result = false;
        goto label_done;
    }

    void *stack[256];
    // Ref: https://learn.microsoft.com/en-us/windows/win32/debug/capturestackbacktrace
    const USHORT frameCount =
        CaptureStackBackTrace(
            0,                        // _In_      ULONG  FramesToSkip
            WIN32_ARRAY_SIZE(stack),  // _In_      ULONG  FramesToCapture
            stack,                    // _Out_     PVOID  *BackTrace
            NULL);                    // _Out_opt_ PULONG BackTraceHash

    fwprintf(stream, L"Stack Trace (%u frames)\n", frameCount);

    for (USHORT i = 0; i < frameCount; ++i)
    {
        const DWORD64 addr = (DWORD64) stack[i];

        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/ns-dbghelp-symbol_info
        // Allocate SYMBOL_INFO with extra trailing bytes for the function name
        char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(char)] = {0};
        SYMBOL_INFO *symbol = (SYMBOL_INFO *) buffer;
        symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
        symbol->MaxNameLen = MAX_SYM_NAME;

        SetLastError(0);

        // Ref: https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/nf-dbghelp-symfromaddr
        if (FALSE == SymFromAddr(hProcess,  // [in]            HANDLE       hProcess
                                 addr,      // [in]            DWORD64      Address
                                 NULL,      // [out, optional] PDWORD64     Displacement
                                 symbol))   // [in, out]       PSYMBOL_INFO Symbol
        {
            if (0 == GetLastError())
            {
                fwprintf(stream, L"Frame #%u: <unknown function name> 0x%llx\n", 1 + i, addr);
            }
            else {
                fwprintf(stream, L"Frame #%u: GetLastError():%u <unknown function name> 0x%llx\n", 1 + i, GetLastError(), addr);
            }
        }
        else {
            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/ns-dbghelp-imagehlp_line64
            IMAGEHLP_LINE64 line = {0};
            line.SizeOfStruct = sizeof(IMAGEHLP_LINE64);

            DWORD displacement = 0;

            SetLastError(0);

            // Ref: https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/nf-dbghelp-symgetlinefromaddr64
            if (FALSE == SymGetLineFromAddr64(hProcess,
                                              addr,
                                              &displacement,
                                              &line))
            {
                if (0 == GetLastError())
                {
                    fwprintf(stream, L"Frame #%u: %s()\n", 1 + i, symbol->Name);
                }
                else {
                    fwprintf(stream, L"Frame #%u: GetLastError():%u %s()\n", 1 + i, GetLastError(), symbol->Name);
                }
            }
            else {
                fwprintf(stream, L"Frame #%u: %s() at %s:%u\n", 1 + i, symbol->Name, line.FileName, line.LineNumber);
            }
        }
    }

    result = true;

label_done:
    staticIsRunning = false;
    return result;
}

void
Win32StackTraceFPutSOrAbort(_In_ FILE *stream)
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    if (false == Win32StackTraceTryFPutS(stream,       // _In_  FILE             *stream
                                         &errorWStr))  // _Out_ struct Win32WStr *errorWStr
    {
        fwprintf(stderr, L"%ls\n", errorWStr.arr);
        abort();
    }
}

