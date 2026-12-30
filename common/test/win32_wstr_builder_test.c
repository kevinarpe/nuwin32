#include "win32_wstr_builder.h"
#include "win32_assert.h"
#include "test_assert.inc"
#include <stdio.h>

static void
Test_WIN32_WSTR_BUILDER_EMPTY()
{
    puts("Test_WIN32_WSTR_BUILDER_EMPTY");

    struct Win32WStrBuilder b = WIN32_WSTR_BUILDER_EMPTY;

    assert(NULL != b.arr);
    assert(L'\0' == b.arr[0]);
    assert(0 == b.len);
    assert(0 == b.capacity);
}

static void
TestWin32WStrBuilderFreeDataOrAbort()
{
    puts("TestWin32WStrBuilderFreeDataOrAbort");

    struct Win32WStrBuilder b = WIN32_WSTR_BUILDER_EMPTY;

    Win32WStrBuilderFreeDataOrAbort(&b);  // struct Win32WStrBuilder *b
}

static void
TestWin32WStrBuilderAppendWChar()
{
    puts("TestWin32WStrBuilderAppendWChar");

    struct Win32WStrBuilder b = WIN32_WSTR_BUILDER_EMPTY;

    {
        const wchar_t *lastArr = b.arr;
        Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                    L'a');  // _In_    const wchar_t            ch

        // Assert that b.arr was replaced with new malloc'd array.
        assert(lastArr != b.arr);
        assert(L'a'  == b.arr[0]);
        assert(L'\0' == b.arr[1]);
        assert(1 == b.len);
        assert(1 == b.capacity);
    }

    {
        const wchar_t *lastArr = b.arr;
        Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                    L'b');  // _In_    const wchar_t            ch

        // Assert that b.arr was replaced with new malloc'd array.
        assert(lastArr != b.arr);
        assert(L'a'  == b.arr[0]);
        assert(L'b'  == b.arr[1]);
        assert(L'\0' == b.arr[2]);
        assert(2 == b.len);
        assert(2 == b.capacity);
    }

    {
        const wchar_t *lastArr = b.arr;
        Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                    L'c');  // _In_    const wchar_t            ch

        // Assert that b.arr was replaced with new malloc'd array.
        assert(lastArr != b.arr);
        assert(L'a'  == b.arr[0]);
        assert(L'b'  == b.arr[1]);
        assert(L'c'  == b.arr[2]);
        assert(L'\0' == b.arr[3]);
        assert(3 == b.len);
        assert(4 == b.capacity);
    }

    {
        const wchar_t *lastArr = b.arr;
        Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                    L'd');  // _In_    const wchar_t            ch

        // Assert that b.arr was *not* replaced with new malloc'd array.
        assert(lastArr == b.arr);
        assert(L'a'  == b.arr[0]);
        assert(L'b'  == b.arr[1]);
        assert(L'c'  == b.arr[2]);
        assert(L'd'  == b.arr[3]);
        assert(L'\0' == b.arr[4]);
        assert(4 == b.len);
        assert(4 == b.capacity);
    }

    {
        const wchar_t *lastArr = b.arr;
        Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                    L'e');  // _In_    const wchar_t            ch

        // Assert that b.arr was replaced with new malloc'd array.
        assert(lastArr != b.arr);
        assert(L'a'  == b.arr[0]);
        assert(L'b'  == b.arr[1]);
        assert(L'c'  == b.arr[2]);
        assert(L'd'  == b.arr[3]);
        assert(L'e'  == b.arr[4]);
        assert(L'\0' == b.arr[5]);
        assert(5 == b.len);
        assert(8 == b.capacity);
    }
}

static void
TestWin32WStrBuilderAppendWStr()
{
    puts("TestWin32WStrBuilderAppendWStr()");

    struct Win32WStrBuilder b = WIN32_WSTR_BUILDER_EMPTY;

    {
        const size_t lastLen = b.len;
        Win32WStrBuilderAppendWStr(&b,                                       // _Inout_ struct Win32WStrBuilder *b
                                   &WIN32_WSTR_FROM_CONST_LITERAL(L"abc"));  // _In_    const struct Win32WStr  *wstr

        WIN32_ASSERTF(b.len == 3 + lastLen,
                      L"b.len:%zd == 3 + lastLen:%zd",
                      b.len, lastLen);

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strcmp-wcscmp-mbscmp?view=msvc-170
        WIN32_ASSERTF(0 == wcscmp(b.arr, L"abc"),
                      L"0 == wcscmp(b.arr:[%ls], L\"abc\")",
                      b.arr);
    }
    {
        const size_t lastLen = b.len;
        Win32WStrBuilderAppendWStr(&b,                                         // _Inout_ struct Win32WStrBuilder *b
                                   &WIN32_WSTR_FROM_CONST_LITERAL(L"12345"));  // _In_    const struct Win32WStr  *wstr

        WIN32_ASSERTF(b.len == 5 + lastLen,
                      L"b.len:%zd == 5 + lastLen:%zd",
                      b.len, lastLen);

        // Ref: https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/strcmp-wcscmp-mbscmp?view=msvc-170
        WIN32_ASSERTF(0 == wcscmp(b.arr, L"abc12345"),
                      L"0 == wcscmp(b.arr:[%ls], L\"abc12345\")",
                      b.arr);
    }
}

static void
TestWin32WStrBuilderAppendSprintfOrAbort()
{
    puts("TestWin32WStrBuilderAppendSprintfOrAbort()");

    struct Win32WStrBuilder b = WIN32_WSTR_BUILDER_EMPTY;

    Win32WStrBuilderAppendSprintfOrAbort(&b,                    // _Inout_ struct Win32WStrBuilder *b,
                                         L"abc|%d|def|%ls|%s",  // _In_    const wchar_t *format,
                                         123, L"ghi", "jkl");   // _In_    ...);

    assert(0 == wcscmp(b.arr, L"abc|123|def|ghi|jkl"));
    assert(b.len == wcslen(L"abc|123|def|ghi|jkl"));
}

static void
TestWin32WStrBuilderCopyWStrData()
{
    puts("TestWin32WStrBuilderCopyWStrData");

    struct Win32WStrBuilder b = WIN32_WSTR_BUILDER_EMPTY;

    const struct Win32WStr emptyWStr = WIN32_WSTR_EMPTY;

    struct Win32WStr destWStr = WIN32_WSTR_EMPTY;

    Win32WStrBuilderCopyWStrData(&destWStr,  // _Inout_ struct Win32WStr        *destWStr
                                 &b);        // _Inout_ struct Win32WStrBuilder *b

    assert(emptyWStr.arr[0] == destWStr.arr[0]);
    assert(emptyWStr.len    == destWStr.len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC) == destWStr.flags);

    Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                L'a');  // _In_    const wchar_t            ch

    Win32WStrBuilderCopyWStrData(&destWStr,  // _Inout_ struct Win32WStr        *destWStr
                                 &b);        // _Inout_ struct Win32WStrBuilder *b

    assert(0 == Win32WStrCmp(&destWStr, &WIN32_WSTR_FROM_CONST_LITERAL(L"a")));
    assert(1 == destWStr.len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC) == destWStr.flags);

    Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                L'b');  // _In_    const wchar_t            ch

    Win32WStrBuilderCopyWStrData(&destWStr,  // _Inout_ struct Win32WStr        *destWStr
                                 &b);        // _Inout_ struct Win32WStrBuilder *b

    assert(0 == Win32WStrCmp(&destWStr, &WIN32_WSTR_FROM_CONST_LITERAL(L"ab")));
    assert(2 == destWStr.len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC) == destWStr.flags);

    Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                L'c');  // _In_    const wchar_t            ch

    Win32WStrBuilderCopyWStrData(&destWStr,  // _Inout_ struct Win32WStr        *destWStr
                                 &b);        // _Inout_ struct Win32WStrBuilder *b

    assert(0 == Win32WStrCmp(&destWStr, &WIN32_WSTR_FROM_CONST_LITERAL(L"abc")));
    assert(3 == destWStr.len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_STACK_ALLOC) == destWStr.flags);

    Win32WStrFreeDataOrAbort(&destWStr);  // _Inout_ struct Win32WStr *wstr
}

static void
TestWin32WStrBuilderCopyWStr()
{
    puts("TestWin32WStrBuilderCopyWStr");

    struct Win32WStrBuilder b = WIN32_WSTR_BUILDER_EMPTY;

    struct Win32WStr *destWStr = Win32WStrBuilderCopyWStr(&b);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder

    assert(0 == Win32WStrCmp(destWStr, &WIN32_WSTR_FROM_CONST_LITERAL(L"")));
    assert(0 == destWStr->len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_HEAP_ALLOC) == destWStr->flags);

    Win32WStrFreeOrAbort(&destWStr);  // _Inout_ struct Win32WStr **wstr

    Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                L'a');  // _In_    const wchar_t            ch

    destWStr = Win32WStrBuilderCopyWStr(&b);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder

    assert(0 == Win32WStrCmp(destWStr, &WIN32_WSTR_FROM_CONST_LITERAL(L"a")));
    assert(1 == destWStr->len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_HEAP_ALLOC) == destWStr->flags);

    Win32WStrFreeOrAbort(&destWStr);  // _Inout_ struct Win32WStr **wstr

    Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                L'b');  // _In_    const wchar_t            ch

    destWStr = Win32WStrBuilderCopyWStr(&b);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder

    assert(0 == Win32WStrCmp(destWStr, &WIN32_WSTR_FROM_CONST_LITERAL(L"ab")));
    assert(2 == destWStr->len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_HEAP_ALLOC) == destWStr->flags);

    Win32WStrFreeOrAbort(&destWStr);  // _Inout_ struct Win32WStr **wstr

    Win32WStrBuilderAppendWChar(&b,     // _Inout_ struct Win32WStrBuilder *b
                                L'c');  // _In_    const wchar_t            ch

    destWStr = Win32WStrBuilderCopyWStr(&b);  // _In_ const struct Win32WStrBuilder *srcWStrBuilder

    assert(0 == Win32WStrCmp(destWStr, &WIN32_WSTR_FROM_CONST_LITERAL(L"abc")));
    assert(3 == destWStr->len);
    assert((WIN32_WSTR_DATA_HEAP_ALLOC | WIN32_WSTR_STRUCT_HEAP_ALLOC) == destWStr->flags);

    Win32WStrFreeOrAbort(&destWStr);  // _Inout_ struct Win32WStr **wstr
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

    Test_WIN32_WSTR_BUILDER_EMPTY();

    TestWin32WStrBuilderFreeDataOrAbort();

    TestWin32WStrBuilderAppendWChar();

    TestWin32WStrBuilderAppendWStr();

    TestWin32WStrBuilderAppendSprintfOrAbort();

    TestWin32WStrBuilderCopyWStrData();

    TestWin32WStrBuilderCopyWStr();

    return 0;
}

