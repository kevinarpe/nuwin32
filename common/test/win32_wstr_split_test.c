#include "win32_wstr_split.h"
#include "win32_assert.h"
#include "test_assert.inc"
#include <stdio.h>

static void
TestWin32WStrSplitTry()
{
    struct Win32WStr errorWStr = WIN32_WSTR_EMPTY;

    struct Win32WStrSplitOptions splitOptions = {
        .minTokenCount           = WIN32_WSTR_SPLIT_MIN_TOKEN_COUNT,
        .maxTokenCount           = WIN32_WSTR_SPLIT_UNLIMITED_MAX_TOKEN_COUNT,
        .nullableWStrConsumeFunc = NULL,
        .discardEmptyTokens      = false,
    };

    struct Win32WStrArr tokenWStrArr = WIN32_WSTR_ARR_EMPTY;

    assert(true == Win32WStrSplitTry(&WIN32_WSTR_FROM_CONST_LITERAL(L"a-+-bc-+-def"),  // _In_    const struct Win32WStr             *wstrText
                                     &WIN32_WSTR_FROM_CONST_LITERAL(L"-+-"),       // _In_    const struct Win32WStr             *wstrDelim
                                     &splitOptions,    // _In_    const struct Win32WStrSplitOptions *options
                                     &tokenWStrArr,    // _Inout_ struct Win32WStrArr                *tokenWStrArr
                                     &errorWStr));      // _Out_   struct Win32WStr                   *errorWStr

    assert(3 == tokenWStrArr.len);
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"a"), tokenWStrArr.arr + 0)); 
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"bc"), tokenWStrArr.arr + 1)); 
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"def"), tokenWStrArr.arr + 2)); 

    splitOptions.minTokenCount = 4;

    assert(false == Win32WStrSplitTry(&WIN32_WSTR_FROM_CONST_LITERAL(L"a-+-bc-+-def"),  // _In_    const struct Win32WStr             *wstrText
                                      &WIN32_WSTR_FROM_CONST_LITERAL(L"-+-"),       // _In_    const struct Win32WStr             *wstrDelim
                                      &splitOptions,    // _In_    const struct Win32WStrSplitOptions *options
                                      &tokenWStrArr,    // _Inout_ struct Win32WStrArr                *tokenWStrArr
                                      &errorWStr));      // _Out_   struct Win32WStr                   *errorWStr

    splitOptions.minTokenCount = 1;
    splitOptions.maxTokenCount = 2;

    assert(true == Win32WStrSplitTry(&WIN32_WSTR_FROM_CONST_LITERAL(L"  a-+-bc  -+-  def"),  // _In_    const struct Win32WStr             *wstrText
                                     &WIN32_WSTR_FROM_CONST_LITERAL(L"-+-"),       // _In_    const struct Win32WStr             *wstrDelim
                                     &splitOptions,    // _In_    const struct Win32WStrSplitOptions *options
                                     &tokenWStrArr,    // _Inout_ struct Win32WStrArr                *tokenWStrArr
                                     &errorWStr));      // _Out_   struct Win32WStr                   *errorWStr

    assert(2 == tokenWStrArr.len);
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"  a"), tokenWStrArr.arr + 0)); 
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"bc  -+-  def"), tokenWStrArr.arr + 1)); 

    splitOptions.maxTokenCount = 3;
    splitOptions.nullableWStrConsumeFunc = &Win32WStrTrimSpace;

    assert(true == Win32WStrSplitTry(&WIN32_WSTR_FROM_CONST_LITERAL(L"  a-+-bc  -+-  def"),  // _In_    const struct Win32WStr             *wstrText
                                     &WIN32_WSTR_FROM_CONST_LITERAL(L"-+-"),       // _In_    const struct Win32WStr             *wstrDelim
                                     &splitOptions,    // _In_    const struct Win32WStrSplitOptions *options
                                     &tokenWStrArr,    // _Inout_ struct Win32WStrArr                *tokenWStrArr
                                     &errorWStr));      // _Out_   struct Win32WStr                   *errorWStr

    assert(3 == tokenWStrArr.len);
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"a"), tokenWStrArr.arr + 0)); 
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"bc"), tokenWStrArr.arr + 1)); 
    assert(0 == Win32WStrCmp(&WIN32_WSTR_FROM_CONST_LITERAL(L"def"), tokenWStrArr.arr + 2)); 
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

    TestWin32WStrSplitTry();

    return 0;
}

