#include "win32_dyn_arr.h"
#include "win32_assert.h"
#include "win32_wstr.h"
#include <stdio.h>

struct Val {
    int     abc;
    bool    def;
    wchar_t ghi[12];
    struct Win32WStr jkl;
};
/*
typedef void (*Win32DynArrAssignValue)(_Out_ void       *dest,
                                       _In_  const void *src);
*/
// Signature matches Win32DynArrAssignValue()
static void
StaticAssignValueVal(_Out_ void       *dest,
                     _In_  const void *src)
{
    WIN32_ASSERT(NULL != dest);  // _In_ const bool assertResult
    WIN32_ASSERT(NULL != src);  // _In_ const bool assertResult

    struct Val *dest2 = dest;
    const struct Val *src2  = src;
    *dest2 = *src2;
    Win32WStrCopyWStrData(&dest2->jkl,                 // _Inout_ struct Win32WStr          *destWStr
                          WIN32_WSTR_DATA_HEAP_ALLOC,  // _In_    const enum EWin32WStrFlag  destDataFlag
                          &src2->jkl);                 // _In_    const struct Win32WStr    *srcWStr
}
/*
typedef void (*Win32DynArrFreeValueOrAbort)(_Inout_ void *item);
*/
static void
StaticFreeValueOrAbortVal(_Inout_ void *item)
{
    WIN32_ASSERT(NULL != item);  // _In_ const bool assertResult

    struct Val *item2 = item;
    Win32WStrFreeDataOrAbort(&item2->jkl);  // _Inout_ struct Win32WStr *wstr
}

static void
TestWin32DynArr()
{
    fwprintf(stderr, L"%ls\n", L"TestWin32DynArrCreate");

    {
        struct Win32DynArr valArr =
            Win32DynArrCreate(
                sizeof(struct Val),           // _In_ const size_t                      sizeofValue
                &StaticAssignValueVal,        // _In_ const Win32DynArrAssignValue      assignValu,
                &StaticFreeValueOrAbortVal);  // _In_ const Win32DynArrFreeValueOrAbort freeValueOrAbort

        WIN32_ASSERT(NULL == valArr.arr);
        WIN32_ASSERT(0 == valArr.len);
        WIN32_ASSERT(0 == valArr.capacity);
        WIN32_ASSERT(sizeof(struct Val) == valArr.sizeofValue);
        WIN32_ASSERT(&StaticAssignValueVal == valArr.assignValue);
        WIN32_ASSERT(&StaticFreeValueOrAbortVal == valArr.freeValueOrAbort);

        Win32DynArrAppend(
            &valArr,  // struct Win32DynArr *arr
            &(struct Val) {
                .abc = 123,
                .def = true,
                .ghi = L"abc",
                .jkl = WIN32_WSTR_FROM_CONST_LITERAL(L"def"),
            });

        WIN32_ASSERT(NULL != valArr.arr);
        WIN32_ASSERT(1 == valArr.len);
        WIN32_ASSERT(1 == valArr.capacity);

        const struct Val *val0 = valArr.arr + 0;
        WIN32_ASSERT(123 == val0->abc);
        WIN32_ASSERT(true == val0->def);
        WIN32_ASSERT(0 == wcscmp(val0->ghi, L"abc"));
        WIN32_ASSERT(0 == Win32WStrCmp(&val0->jkl, &WIN32_WSTR_FROM_CONST_LITERAL(L"def")));

        Win32DynArrAppend(
            &valArr,  // struct Win32DynArr *arr
            &(struct Val) {
                .abc = 456,
                .def = false,
                .ghi = L"def",
                .jkl = WIN32_WSTR_FROM_CONST_LITERAL(L"ghi"),
            });

        WIN32_ASSERT(NULL != valArr.arr);
        WIN32_ASSERT(2 == valArr.len);
        WIN32_ASSERT(2 == valArr.capacity);

        const struct Val *val1 = valArr.arr + 1;
        WIN32_ASSERT(456 == val1->abc);
        WIN32_ASSERT(false == val1->def);
        WIN32_ASSERT(0 == wcscmp(val1->ghi, L"def"));
        WIN32_ASSERT(0 == Win32WStrCmp(&val1->jkl, &WIN32_WSTR_FROM_CONST_LITERAL(L"ghi")));

        Win32DynArrAppend(
            &valArr,  // struct Win32DynArr *arr
            &(struct Val) {
                .abc = 789,
                .def = true,
                .ghi = L"ghi",
                .jkl = WIN32_WSTR_FROM_CONST_LITERAL(L"jkl"),
            });

        WIN32_ASSERT(NULL != valArr.arr);
        WIN32_ASSERT(3 == valArr.len);
        WIN32_ASSERT(4 == valArr.capacity);

        const struct Val *val2 = valArr.arr + 2;
        WIN32_ASSERT(789 == val2->abc);
        WIN32_ASSERT(true == val2->def);
        WIN32_ASSERT(0 == wcscmp(val2->ghi, L"ghi"));
        WIN32_ASSERT(0 == Win32WStrCmp(&val2->jkl, &WIN32_WSTR_FROM_CONST_LITERAL(L"jkl")));
    }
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

    TestWin32DynArr();

    return 0;
}

