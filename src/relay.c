/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * comdlg32 relay. Every export leads to Wine's own comdlg32, loaded from a private copy named
 * comdlgwo.dll (see bin/wine-native-picker). The file dialogs first try the desktop's:
 * GetOpenFileName and GetSaveFileName (filedialog.c), IFileOpenDialog and IFileSaveDialog
 * (itemdialog.c). In Wine's explorer.exe, folders go to the desktop's file manager (explorer.c).
 */
#define COBJMACROS
#include "filedialog.h"
#include "itemdialog.h"
#include "explorer.h"
#include <shobjidl.h>

#define RELAY_VERSION 3

/* name, ordinal, stdcall argument count, value returned if Wine's DLL is missing */
#include "exports.h"

/* Without Wine's DLL a call fails cleanly instead of jumping to NULL. */
#ifdef __x86_64__
# define X(name, ord, nargs, ret) \
    Y(name, ord, nargs, ret) \
    __asm__(".globl relay_" #name "\nrelay_" #name ":\n\tjmp *target_" #name "(%rip)\n");
# define Y(name, ord, nargs, ret) \
    __attribute__((used)) void *target_##name; \
    void missing_##name(void); \
    __asm__(".text\n.globl missing_" #name "\nmissing_" #name ":\n\tmovl $" #ret ", %eax\n\tret\n");
#else
# define X(name, ord, nargs, ret) \
    Y(name, ord, nargs, ret) \
    __asm__(".globl _relay_" #name "\n_relay_" #name ":\n\tjmp *_target_" #name "\n");
# define Y(name, ord, nargs, ret) \
    __attribute__((used)) void *target_##name; \
    void missing_##name(void); \
    __asm__(".text\n.globl _missing_" #name "\n_missing_" #name ":\n\tmovl $" #ret ", %eax\n\tret $4*" #nargs "\n");
#endif
#define JUMP(name, ord, nargs, ret) X(name, ord, nargs, ret)
#define OURS(name, ord, nargs, ret) Y(name, ord, nargs, ret)
EXPORT_LIST
#undef X
#undef Y

static HMODULE wine_dll, self;

/* A program started without the launcher in the same prefix may get the relay too: it does
 * not inherit this variable, and must keep Wine's dialogs. */
static BOOL enabled(void)
{
    WCHAR value[2];
    return GetEnvironmentVariableW(L"WINE_NATIVE_PICKER_ACTIVE", value, 2) == 1 && *value == '1';
}

/* In development: off unless asked for. */
static BOOL folders_enabled(void)
{
    WCHAR value[2];
    return enabled() && GetEnvironmentVariableW(L"WINE_NATIVE_PICKER_FOLDERS", value, 2) == 1 && *value == '1';
}

static BOOL postponed;          /* Wine's DLL waits for the first call */
static void find_wine_dll(void);

/* bit 0: linked to Wine's DLL, bit 1: portal dialogs allowed in this process */
DWORD WINAPI WineNativePickerStatus(void)
{
    if (postponed) find_wine_dll();
    return (RELAY_VERSION << 8) | (enabled() ? 2 : 0) | (wine_dll != NULL);
}

/* bin/wine-native-picker writes the full path of comdlgwo.dll after the tag, in the copy of this
 * file it mounts. An environment variable would not do: files are opened by wineserver, so a
 * program started without the launcher in a prefix still in use also gets the relay. */
#define TAG L"WINE-NATIVE-PICKER-ORIG:"
__attribute__((used)) volatile WCHAR orig_path[1024] = TAG;

/* Same for the Unix path of bin/portal-file-chooser, in UTF-8. */
#define HELPER_TAG "WINE-NATIVE-PICKER-HELPER:"
__attribute__((used)) volatile char helper_path[1024] = HELPER_TAG;

/* What CommDlgExtendedError reports is per thread. Wine's DLL keeps its own; ours, stored
 * plus one, wins until the thread opens another common dialog. */
static DWORD error_slot = TLS_OUT_OF_INDEXES;

DWORD WINAPI relay_CommDlgExtendedError(void)
{
    DWORD ours = error_slot == TLS_OUT_OF_INDEXES ? 0 : (DWORD)(DWORD_PTR)TlsGetValue(error_slot);
    return ours ? ours - 1 : ((DWORD (WINAPI *)(void))target_CommDlgExtendedError)();
}

static void set_error(DWORD_PTR value) { if (error_slot != TLS_OUT_OF_INDEXES) TlsSetValue(error_slot, (void *)value); }

#define DIALOG(name) \
    DWORD_PTR WINAPI relay_##name(void *arg) { set_error(0); return ((DWORD_PTR (WINAPI *)(void *))target_##name)(arg); }
DIALOG_LIST
#undef DIALOG

static BOOL file_dialog(void *ofn, BOOL ansi, BOOL save, void *original)
{
    BOOL result;
    DWORD error;

    set_error(0);
    if (postponed) find_wine_dll();
    if (wine_dll && error_slot != TLS_OUT_OF_INDEXES && enabled() &&
        portal_file_dialog(ofn, ansi, save, wine_dll, (const char *)helper_path + sizeof(HELPER_TAG) - 1, &result, &error))
    {
        set_error((DWORD_PTR)error + 1);
        return result;
    }
    set_error(0);
    return ((BOOL (WINAPI *)(void *))original)(ofn);
}

BOOL WINAPI relay_GetOpenFileNameA(void *ofn) { return file_dialog(ofn, TRUE, FALSE, target_GetOpenFileNameA); }
BOOL WINAPI relay_GetOpenFileNameW(void *ofn) { return file_dialog(ofn, FALSE, FALSE, target_GetOpenFileNameW); }
BOOL WINAPI relay_GetSaveFileNameA(void *ofn) { return file_dialog(ofn, TRUE, TRUE, target_GetSaveFileNameA); }
BOOL WINAPI relay_GetSaveFileNameW(void *ofn) { return file_dialog(ofn, FALSE, TRUE, target_GetSaveFileNameW); }

/* Class factories of the two COM dialogs. Each stands before Wine's own, which it finds again
 * at every call; it has no state. */
typedef HRESULT (WINAPI *get_class_t)(REFCLSID, REFIID, void **);

static HRESULT WINAPI factory_QueryInterface(IClassFactory *iface, REFIID iid, void **out)
{
    if (!out) return E_POINTER;
    *out = IsEqualIID(iid, &IID_IUnknown) || IsEqualIID(iid, &IID_IClassFactory) ? iface : NULL;
    return *out ? S_OK : E_NOINTERFACE;
}
static ULONG WINAPI factory_AddRef(IClassFactory *iface) { return 2; }
static ULONG WINAPI factory_Release(IClassFactory *iface) { return 1; }
static HRESULT WINAPI factory_LockServer(IClassFactory *iface, BOOL lock) { return S_OK; }  /* this DLL never unloads by itself */

static const IClassFactoryVtbl factory_vtbl;
static IClassFactory factories[2] = { { (IClassFactoryVtbl *)&factory_vtbl }, { (IClassFactoryVtbl *)&factory_vtbl } };  /* open, save */

static HRESULT WINAPI factory_CreateInstance(IClassFactory *iface, IUnknown *outer, REFIID iid, void **out)
{
    BOOL save = iface == &factories[1];
    IClassFactory *wine;
    HRESULT hr = ((get_class_t)target_DllGetClassObject)(save ? &CLSID_FileSaveDialog : &CLSID_FileOpenDialog, &IID_IClassFactory, (void **)&wine);

    if (FAILED(hr)) return hr;
    hr = IClassFactory_CreateInstance(wine, outer, iid, out);
    IClassFactory_Release(wine);
    if (hr == S_OK && !outer) adopt_item_dialog(*out, save, wine_dll, (const char *)helper_path + sizeof(HELPER_TAG) - 1);
    return hr;
}
static const IClassFactoryVtbl factory_vtbl = { factory_QueryInterface, factory_AddRef, factory_Release, factory_CreateInstance, factory_LockServer };

HRESULT WINAPI relay_DllGetClassObject(REFCLSID clsid, REFIID iid, void **out)
{
    HRESULT hr = ((get_class_t)target_DllGetClassObject)(clsid, iid, out);
    BOOL save;

    if (hr != S_OK || !wine_dll || !enabled()) return hr;
    if (!(save = IsEqualCLSID(clsid, &CLSID_FileSaveDialog)) && !IsEqualCLSID(clsid, &CLSID_FileOpenDialog)) return hr;
    if (!IsEqualIID(iid, &IID_IClassFactory) && !IsEqualIID(iid, &IID_IUnknown)) return hr;
    IUnknown_Release((IUnknown *)*out);
    *out = &factories[save];
    return S_OK;
}

static HMODULE load_wine_dll(void)
{
    const WCHAR *path = (const WCHAR *)orig_path + ARRAYSIZE(TAG) - 1;
    HMODULE dll = *path ? LoadLibraryW(path) : NULL;
    return dll == self ? NULL : dll;
}

static void find_wine_dll(void)
{
    wine_dll = load_wine_dll();
#define X(name, ord, nargs, ret) \
    if (!wine_dll || !(target_##name = (void *)GetProcAddress(wine_dll, #name))) \
        target_##name = (void *)missing_##name;
#define Y X
    EXPORT_LIST
#undef Y
#undef X
    postponed = FALSE;
}

/* First call of each export while postponed: finds Wine's DLL, then goes on to it with the
 * same arguments. Calls at the same time are harmless, they all find the same. */
__attribute__((used)) static void find_wine_dll_now(void) { find_wine_dll(); }
#ifdef __x86_64__
# define X(name, ord, nargs, ret) \
    void first_##name(void); \
    __asm__(".text\nfirst_" #name ":\n\tpushq %rcx\n\tpushq %rdx\n\tpushq %r8\n\tpushq %r9\n\tsubq $40, %rsp\n\tcall find_wine_dll_now\n" \
            "\taddq $40, %rsp\n\tpopq %r9\n\tpopq %r8\n\tpopq %rdx\n\tpopq %rcx\n\tjmp *target_" #name "(%rip)\n");
#else
# define X(name, ord, nargs, ret) \
    void first_##name(void); \
    __asm__(".text\n_first_" #name ":\n\tcall _find_wine_dll_now\n\tjmp *_target_" #name "\n");
#endif
#define Y X
EXPORT_LIST
#undef Y
#undef X

static void postpone_wine_dll(void)
{
#define X(name, ord, nargs, ret) target_##name = (void *)first_##name;
#define Y X
    EXPORT_LIST
#undef Y
#undef X
    postponed = TRUE;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, void *reserved)
{
    if (reason == DLL_PROCESS_DETACH && !reserved && error_slot != TLS_OUT_OF_INDEXES) TlsFree(error_slot);
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(inst);
    self = inst;
    if (is_wine_explorer())
    {
        /* reserved: only as explorer.exe starts, never once it runs and loads this DLL by itself */
        if (reserved && folders_enabled() && portal_open_folder((const char *)helper_path + sizeof(HELPER_TAG) - 1)) ExitProcess(0);
        /* Wine's comdlg32 brings libraries that want a desktop, and this may be the very
         * process that is about to create it: with some Protons no window would ever show. */
        error_slot = TlsAlloc();
        postpone_wine_dll();
        return TRUE;
    }
    /* Resolved here, as the PE loader would for a static import: Wine's loader lock is
     * recursive and Wine's comdlg32 needs the libraries imported here anyway. */
    error_slot = TlsAlloc();
    find_wine_dll();
    return TRUE;
}
