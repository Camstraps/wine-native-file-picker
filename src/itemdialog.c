/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * IFileOpenDialog and IFileSaveDialog through bin/portal-file-chooser.
 *
 * The object stays Wine's own. Only its method tables are replaced, by copies in which a few
 * methods lead here; they pass everything on to Wine and take note of what Wine cannot be
 * asked later (title, filters, event sinks...). Wine's dialog is therefore always ready to
 * take over. Whatever this file does not fully understand is left to it.
 */
#define COBJMACROS
#include "itemdialog.h"
#include "chooser.h"
#include <shobjidl.h>

#define E_CANCELLED HRESULT_FROM_WIN32(ERROR_CANCELLED)
#define MAX_SINKS 16

/* Not listed, hence left to Wine: FOS_NOVALIDATE, FOS_CREATEPROMPT, FOS_ALLNONSTORAGEITEMS
 * and any option unknown here. */
#define SUPPORTED_OPTIONS (FOS_OVERWRITEPROMPT | FOS_STRICTFILETYPES | FOS_NOCHANGEDIR | FOS_PICKFOLDERS | \
    FOS_FORCEFILESYSTEM | FOS_ALLOWMULTISELECT | FOS_PATHMUSTEXIST | FOS_FILEMUSTEXIST | FOS_SHAREAWARE | \
    FOS_NOREADONLYRETURN | FOS_NOTESTFILECREATE | FOS_HIDEMRUPLACES | FOS_HIDEPINNEDPLACES | \
    FOS_NODEREFERENCELINKS | FOS_DONTADDTORECENT | FOS_FORCESHOWHIDDEN | FOS_DEFAULTNOMINIMODE | \
    FOS_FORCEPREVIEWPANEON | 0x40000000 /* FOS_SUPPORTSTREAMABLEITEMS */)

static struct
{
    void (WINAPI *mem_free)(void *);
    void *(WINAPI *mem_alloc)(SIZE_T);
    LPITEMIDLIST (WINAPI *simple_list)(const WCHAR *);
    HRESULT (WINAPI *make_array)(LPCITEMIDLIST, IShellFolder *, UINT, PCUITEMID_CHILD_ARRAY, IShellItemArray **);
    HRESULT (WINAPI *make_item)(LPCITEMIDLIST, REFIID, void **);
    HRESULT (WINAPI *desktop)(IShellFolder **);
    void (WINAPI *free_list)(LPITEMIDLIST);
} shell;

struct sink { DWORD cookie; IFileDialogEvents *events; };

struct dialog
{
    IFileDialog2 *object;
    const IFileDialog2Vtbl *wine;   /* its own methods */
    HMODULE wine_dll;
    const char *helper;
    BOOL save;
    /* what the program asked for */
    WCHAR *title, *accept, *defext;
    struct filter *filters;
    UINT filter_count;
    struct sink sinks[MAX_SINKS];
    BOOL folder_set, default_folder_set;
    BOOL wine_only;                 /* custom controls or anything else no portal can do */
    /* the dialog on screen */
    LONG shown;
    volatile LONG closed;
    HRESULT close_result;
    /* the last answer */
    IShellItemArray *results;
    IShellItem *folder;
    WCHAR *name;
    BOOL renamed;                   /* SetFileName called since name was set */
    /* each table is preceded by its owner, see owner_of */
    struct { struct dialog *owner; IFileDialog2Vtbl v; } base;
    struct { struct dialog *owner; union { IFileDialogVtbl common; IFileOpenDialogVtbl open; IFileSaveDialogVtbl save; } v; } kind;
    struct { struct dialog *owner; IFileDialogCustomizeVtbl v; } custom;
};

static struct dialog *owner_of(void *iface) { return (*(struct dialog ***)iface)[-1]; }

/* --- what Wine cannot be asked later ---------------------------------------------------------- */

static void set_text(WCHAR **where, const WCHAR *s)
{
    release(*where);
    *where = s ? copy_text(s, lstrlenW(s)) : NULL;
}

static HRESULT WINAPI SetTitle_(IFileDialog *iface, const WCHAR *s)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->SetTitle(d->object, s);
    if (SUCCEEDED(hr)) set_text(&d->title, s);
    return hr;
}

static HRESULT WINAPI SetOkButtonLabel_(IFileDialog *iface, const WCHAR *s)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->SetOkButtonLabel(d->object, s);
    if (SUCCEEDED(hr)) set_text(&d->accept, s);
    return hr;
}

static HRESULT WINAPI SetDefaultExtension_(IFileDialog *iface, const WCHAR *s)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->SetDefaultExtension(d->object, s);
    if (SUCCEEDED(hr)) set_text(&d->defext, s);
    return hr;
}

static HRESULT WINAPI SetFileTypes_(IFileDialog *iface, UINT count, const COMDLG_FILTERSPEC *list)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->SetFileTypes(d->object, count, list);
    UINT i;

    if (FAILED(hr) || !count) return hr;
    if (d->filters || count > MAX_FILTERS || !(d->filters = alloc(count * sizeof(*d->filters)))) { d->wine_only = TRUE; return hr; }
    for (i = 0; i < count; i++)
    {
        set_text(&d->filters[i].label, list[i].pszName);
        set_text(&d->filters[i].patterns, list[i].pszSpec);
    }
    d->filter_count = count;
    return hr;
}

static HRESULT WINAPI SetFolder_(IFileDialog *iface, IShellItem *item)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->SetFolder(d->object, item);
    if (SUCCEEDED(hr)) d->folder_set = item != NULL;
    return hr;
}

static HRESULT WINAPI SetDefaultFolder_(IFileDialog *iface, IShellItem *item)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->SetDefaultFolder(d->object, item);
    if (SUCCEEDED(hr)) d->default_folder_set = item != NULL;
    return hr;
}

static HRESULT WINAPI SetFileName_(IFileDialog *iface, const WCHAR *s)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->SetFileName(d->object, s);
    if (SUCCEEDED(hr)) { set_text(&d->name, NULL); d->renamed = TRUE; }
    return hr;
}

static HRESULT WINAPI Advise_(IFileDialog *iface, IFileDialogEvents *events, DWORD *cookie)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->Advise(d->object, events, cookie);
    int i;

    if (FAILED(hr)) return hr;
    for (i = 0; i < MAX_SINKS && d->sinks[i].events; i++) ;
    if (i == MAX_SINKS) { d->wine_only = TRUE; return hr; }
    IFileDialogEvents_AddRef(events);
    d->sinks[i].events = events;
    d->sinks[i].cookie = *cookie;
    return hr;
}

static HRESULT WINAPI Unadvise_(IFileDialog *iface, DWORD cookie)
{
    struct dialog *d = owner_of(iface);
    HRESULT hr = d->wine->Unadvise(d->object, cookie);
    IFileDialogEvents *events;
    int i;

    if (FAILED(hr)) return hr;
    for (i = 0; i < MAX_SINKS; i++)
        if (d->sinks[i].events && d->sinks[i].cookie == cookie)
        {
            events = d->sinks[i].events;
            for (; i < MAX_SINKS - 1; i++) d->sinks[i] = d->sinks[i + 1];  /* keeps the order */
            d->sinks[i].events = NULL;
            IFileDialogEvents_Release(events);
            break;
        }
    return hr;
}

/* Wine implements none of these today. A version that does must show its own dialog. */
#define SPECIAL(name, params, args) \
    static HRESULT WINAPI name##_ params { struct dialog *d = owner_of(iface); HRESULT hr = d->wine->name args; \
        d->wine_only |= SUCCEEDED(hr); return hr; }
SPECIAL(SetFilter, (IFileDialog *iface, IShellItemFilter *f), (d->object, f))
SPECIAL(SetNavigationRoot, (IFileDialog2 *iface, IShellItem *i), (d->object, i))

/* Same for custom controls: a dialog without them would be a different dialog. */
static const IFileDialogCustomizeVtbl *wine_custom;
#define CONTROL(name, params, args) \
    static HRESULT WINAPI name##_ params { struct dialog *d = owner_of(iface); HRESULT hr = wine_custom->name args; \
        d->wine_only |= SUCCEEDED(hr); return hr; }
CONTROL(EnableOpenDropDown, (IFileDialogCustomize *iface, DWORD id), (iface, id))
CONTROL(AddMenu, (IFileDialogCustomize *iface, DWORD id, const WCHAR *s), (iface, id, s))
CONTROL(AddPushButton, (IFileDialogCustomize *iface, DWORD id, const WCHAR *s), (iface, id, s))
CONTROL(AddComboBox, (IFileDialogCustomize *iface, DWORD id), (iface, id))
CONTROL(AddRadioButtonList, (IFileDialogCustomize *iface, DWORD id), (iface, id))
CONTROL(AddCheckButton, (IFileDialogCustomize *iface, DWORD id, const WCHAR *s, BOOL b), (iface, id, s, b))
CONTROL(AddEditBox, (IFileDialogCustomize *iface, DWORD id, const WCHAR *s), (iface, id, s))
CONTROL(AddSeparator, (IFileDialogCustomize *iface, DWORD id), (iface, id))
CONTROL(AddText, (IFileDialogCustomize *iface, DWORD id, const WCHAR *s), (iface, id, s))
CONTROL(StartVisualGroup, (IFileDialogCustomize *iface, DWORD id, const WCHAR *s), (iface, id, s))

static const IFileSaveDialogVtbl *wine_save;
static const IFileOpenDialogVtbl *wine_open;
#define SAVING(name, params, args) \
    static HRESULT WINAPI name##_ params { struct dialog *d = owner_of(iface); HRESULT hr = wine_save->name args; \
        d->wine_only |= SUCCEEDED(hr); return hr; }
SAVING(SetSaveAsItem, (IFileSaveDialog *iface, IShellItem *i), (iface, i))
SAVING(SetProperties, (IFileSaveDialog *iface, IPropertyStore *p), (iface, p))
SAVING(SetCollectedProperties, (IFileSaveDialog *iface, IPropertyDescriptionList *p, BOOL b), (iface, p, b))

/* --- the last answer --------------------------------------------------------------------------- */

static void forget_answer(struct dialog *d)
{
    if (d->results) IShellItemArray_Release(d->results);
    if (d->folder) IShellItem_Release(d->folder);
    d->results = NULL;
    d->folder = NULL;
    set_text(&d->name, NULL);
}

static HRESULT WINAPI GetResult_(IFileDialog *iface, IShellItem **item)
{
    struct dialog *d = owner_of(iface);
    DWORD count;
    HRESULT hr;

    if (!d->results || !item) return d->wine->GetResult(d->object, item);
    *item = NULL;
    if (FAILED(hr = IShellItemArray_GetCount(d->results, &count))) return hr;
    return count == 1 ? IShellItemArray_GetItemAt(d->results, 0, item) : E_FAIL;
}

static HRESULT WINAPI GetCurrentSelection_(IFileDialog *iface, IShellItem **item)
{
    struct dialog *d = owner_of(iface);
    if (!d->results || !item) return d->wine->GetCurrentSelection(d->object, item);
    return IShellItemArray_GetItemAt(d->results, 0, item);
}

static HRESULT WINAPI GetFolder_(IFileDialog *iface, IShellItem **item)
{
    struct dialog *d = owner_of(iface);
    if (!d->folder || !item) return d->wine->GetFolder(d->object, item);
    *item = d->folder;
    IShellItem_AddRef(d->folder);
    return S_OK;
}

static HRESULT WINAPI GetFileName_(IFileDialog *iface, WCHAR **name)
{
    struct dialog *d = owner_of(iface);
    if (!d->name || !name) return d->wine->GetFileName(d->object, name);
    if (!(*name = shell.mem_alloc((lstrlenW(d->name) + 1) * sizeof(WCHAR)))) return E_OUTOFMEMORY;
    lstrcpyW(*name, d->name);
    return S_OK;
}

static HRESULT WINAPI GetResults_(IFileOpenDialog *iface, IShellItemArray **items)
{
    struct dialog *d = owner_of(iface);
    if (!d->results || !items) return wine_open->GetResults(iface, items);
    *items = d->results;
    IShellItemArray_AddRef(d->results);
    return S_OK;
}

static HRESULT WINAPI GetSelectedItems_(IFileOpenDialog *iface, IShellItemArray **items)
{
    struct dialog *d = owner_of(iface);
    if (!d->results || !items) return wine_open->GetSelectedItems(iface, items);
    *items = d->results;
    IShellItemArray_AddRef(d->results);
    return S_OK;
}

static WCHAR *path_of(IShellItem *item)
{
    WCHAR *s = NULL, *ret;
    if (FAILED(IShellItem_GetDisplayName(item, SIGDN_FILESYSPATH, &s)) || !s) return NULL;
    ret = copy_text(s, lstrlenW(s));
    shell.mem_free(s);
    return ret;
}

static BOOL same_text(const WCHAR *a, const WCHAR *b) { return CompareStringOrdinal(a, -1, b, -1, TRUE) == CSTR_EQUAL; }

static IShellItem *item_of(const WCHAR *path)
{
    LPITEMIDLIST list = shell.simple_list(path);
    IShellItem *item = NULL;
    if (list && FAILED(shell.make_item(list, &IID_IShellItem, (void **)&item))) item = NULL;
    shell.free_list(list);
    return item;
}

/* Built like Wine's, then read back: the program must get exactly the chosen files. */
static IShellItemArray *items_of(struct answer *a)
{
    LPITEMIDLIST *lists = alloc(a->count * sizeof(*lists));
    IShellItemArray *items = NULL;
    IShellFolder *desktop = NULL;
    BOOL ok = lists && SUCCEEDED(shell.desktop(&desktop));
    DWORD i, count;

    for (i = 0; ok && i < a->count; i++) ok = (lists[i] = shell.simple_list(a->paths[i])) != NULL;
    ok = ok && SUCCEEDED(shell.make_array(NULL, desktop, a->count, (PCUITEMID_CHILD_ARRAY)lists, &items)) && items &&
         SUCCEEDED(IShellItemArray_GetCount(items, &count)) && count == a->count;
    for (i = 0; ok && i < a->count; i++)
    {
        IShellItem *item;
        WCHAR *path = NULL;
        if ((ok = SUCCEEDED(IShellItemArray_GetItemAt(items, i, &item))))
        {
            path = path_of(item);
            IShellItem_Release(item);
        }
        ok = ok && path && same_text(path, a->paths[i]);
        release(path);
    }
    if (!ok && items) { IShellItemArray_Release(items); items = NULL; }
    for (i = 0; lists && i < a->count; i++) shell.free_list(lists[i]);
    if (desktop) IShellFolder_Release(desktop);
    release(lists);
    return items;
}

/* --- events --------------------------------------------------------------------------------------- */

/* Calls every sink as Wine does: until one fails; the last one's answer counts. The program
 * may add, remove or release anything from there. */
#define EACH_SINK(d, hr, call) do { \
    IFileDialogEvents *sink_, *list_[MAX_SINKS]; int i_, n_ = 0; BOOL on_ = TRUE; \
    hr = S_OK; \
    for (; n_ < MAX_SINKS && (d)->sinks[n_].events; n_++) { list_[n_] = (d)->sinks[n_].events; IFileDialogEvents_AddRef(list_[n_]); } \
    for (i_ = 0; i_ < n_; i_++) { sink_ = list_[i_]; \
        if (on_) { hr = call; if (FAILED(hr) && hr != E_NOTIMPL) on_ = FALSE; } \
        IFileDialogEvents_Release(sink_); } \
    if (hr == E_NOTIMPL) hr = S_OK; } while (0)

/* FALSE if the program does not want this folder. */
static BOOL enter_folder(struct dialog *d, const WCHAR *path)
{
    IShellItem *item = item_of(path);
    HRESULT hr;

    if (!item) return TRUE;
    EACH_SINK(d, hr, IFileDialogEvents_OnFolderChanging(sink_, (IFileDialog *)d->object, item));
    if (hr != S_OK) { IShellItem_Release(item); return FALSE; }
    if (d->folder) IShellItem_Release(d->folder);
    d->folder = item;
    EACH_SINK(d, hr, IFileDialogEvents_OnFolderChange(sink_, (IFileDialog *)d->object));
    return TRUE;
}

/* --- the request ------------------------------------------------------------------------------------ */

static BOOL supported(struct dialog *d, FILEOPENDIALOGOPTIONS *options)
{
    return !d->wine_only && SUCCEEDED(d->wine->GetOptions(d->object, options)) && !(*options & ~SUPPORTED_OPTIONS) &&
           !(d->save && (*options & (FOS_PICKFOLDERS | FOS_ALLOWMULTISELECT)));
}

/* The folder of GetFolder, unless the program did not choose it. A place that is not a
 * directory ("This PC") is unknown to the desktop: it then decides. */
static WCHAR *suggested_folder(struct dialog *d)
{
    IShellItem *item = NULL;
    WCHAR *path = NULL, *ret = NULL;

    if (!d->folder_set && (ret = last_directory())) return ret;
    if (!d->folder_set && !d->default_folder_set) return NULL;
    if (FAILED(d->wine->GetFolder(d->object, &item)) || !item) return NULL;
    if ((path = path_of(item)) && is_directory(path)) ret = full_directory(path);
    release(path);
    IShellItem_Release(item);
    return ret;
}

static struct request *read_item_request(struct dialog *d)
{
    FILEOPENDIALOGOPTIONS options;
    struct request *r;
    WCHAR *name = NULL, text[128] = L"";
    UINT i;

    if (!supported(d, &options) || !(r = alloc(sizeof(*r)))) return NULL;
    r->wine_dll = d->wine_dll;
    r->kind = d->save ? SAVE : options & FOS_PICKFOLDERS ? FOLDER : OPEN;
    r->multiple = (options & FOS_ALLOWMULTISELECT) != 0;
    r->overwrite = (options & FOS_OVERWRITEPROMPT) != 0;
    r->close = &d->closed;
    if (r->kind != FOLDER)
    {
        for (i = 0; i < d->filter_count; i++)
        {
            WCHAR *label = d->filters[i].label, *patterns = d->filters[i].patterns;
            if (!label || !patterns || !add_filter(r, copy_text(label, lstrlenW(label)), copy_text(patterns, lstrlenW(patterns)))) goto failed;
        }
        if (d->filter_count && (FAILED(d->wine->GetFileTypeIndex(d->object, &i)) || !i || i > d->filter_count)) goto failed;
        r->filter_index = d->filter_count ? i : 0;
    }
    if (d->title) r->title = copy_text(d->title, lstrlenW(d->title));
    else
    {
        if (d->save) LoadStringW(d->wine_dll, WINE_SAVE_AS_STRING, text, ARRAYSIZE(text));
        r->title = copy_text(text, lstrlenW(text));
    }
    if (!r->title || (d->accept && !(r->accept = copy_text(d->accept, lstrlenW(d->accept))))) goto failed;
    if (d->defext && find_any(d->defext, L"*?<>|\"/\\:")) goto failed;
    if (SUCCEEDED(d->wine->GetFileName(d->object, &name)) && name)
    {
        BOOL ok = set_name(r, name);
        shell.mem_free(name);
        if (!ok) goto failed;
    }
    if (!r->folder) r->folder = suggested_folder(d);
    return r;
failed:
    free_request(r);
    return NULL;
}

/* --- the answer --------------------------------------------------------------------------------------- */

/* The extension of a list of patterns: 1 if one of them accepts ext, -1 if none does, 0 if
 * they tell nothing about it. *first: the first extension without wildcards. */
static int accepts(const WCHAR *patterns, const WCHAR *ext, const WCHAR **first, int *first_len)
{
    const WCHAR *p, *start, *dot;
    int found = -1;

    *first = NULL;
    for (p = patterns; *p; )
    {
        while (*p == ' ' || *p == ';') p++;
        for (start = p, dot = NULL; *p && *p != ';'; p++) if (*p == '.') dot = p;
        if (start == p) break;
        if (!dot) { if (found < 0) found = 0; continue; }
        {
            const WCHAR *end = p, *c;
            while (end > dot && end[-1] == ' ') end--;
            for (c = dot; c < end && *c != '*' && *c != '?'; c++) ;
            if (c < end) { if (found < 0) found = 0; continue; }
            if (!*first) { *first = dot; *first_len = end - dot; }
            if (*ext && CompareStringOrdinal(ext, -1, dot, end - dot, TRUE) == CSTR_EQUAL) found = 1;
        }
    }
    return found;
}

/* As Wine does, a name gets the extension of the chosen filter, else the default one. Unlike
 * Wine, a name that already has a suitable extension keeps it. */
static BOOL complete_name(struct dialog *d, struct request *r, WCHAR **path, DWORD filter)
{
    const WCHAR *ext = extension(*path), *first = NULL, *other, *defext = d->defext;
    FILEOPENDIALOGOPTIONS options = 0;
    int len = 0, n, fits = 0;
    WCHAR *suffix, *with;
    DWORD i;

    if (filter && filter <= r->filter_count) fits = accepts(r->filters[filter - 1].patterns, ext, &first, &len);
    if (fits > 0 || (*ext && !fits)) return TRUE;
    if (defext && *defext == '.') defext++;
    if (*ext)
    {
        d->wine->GetOptions(d->object, &options);
        if (!(options & FOS_STRICTFILETYPES))
        {
            if (defext && same_text(ext + 1, defext)) return TRUE;
            for (i = 0; i < r->filter_count; i++) if (accepts(r->filters[i].patterns, ext, &other, &n) > 0) return TRUE;
        }
    }
    if (first) suffix = copy_text(first, len);
    else if (defext && *defext) suffix = join(L".", defext, L"");
    else return TRUE;
    with = suffix ? join(*path, suffix, L"") : NULL;
    release(suffix);
    if (!with) return FALSE;
    release(*path);
    *path = with;
    return TRUE;
}

static WCHAR *folder_of(WCHAR *path)
{
    int len = file_part(path) - path;
    if (!len) return copy_text(path, lstrlenW(path));  /* a root has no parent */
    return copy_text(path, len > 3 ? len - 1 : len);
}

enum verdict { ACCEPT, AGAIN, GIVE_UP };

/* Goes through what a user does in Wine's dialog, so that the program hears of it: move to the
 * folder, pick the type, select, confirm. The program may refuse, as it could there. */
static enum verdict conclude(struct dialog *d, struct request *r, HWND owner, struct answer *a, HRESULT *result)
{
    FDE_OVERWRITE_RESPONSE response = FDEOR_DEFAULT;
    enum verdict verdict = GIVE_UP;
    IShellItemArray *items = NULL, *old;
    IShellItem *item;
    WCHAR *folder = folder_of(a->paths[0]), *before = NULL, *path;
    BOOL moved = TRUE;
    HRESULT hr;

    if (!folder) goto done;
    if (d->folder) { before = path_of(d->folder); moved = !before || !same_text(before, folder); }
    if (moved && !enter_folder(d, folder)) { verdict = AGAIN; goto done; }

    set_text(&d->name, r->kind == FOLDER ? a->paths[0] : file_part(a->paths[0]));
    if (r->kind == SAVE && a->filter && a->filter != r->filter_index)
    {
        /* Programs react by changing the extension of the name, or the default one. */
        if (!complete_name(d, r, &a->paths[0], a->filter)) goto done;
        set_text(&d->name, file_part(a->paths[0]));
    }
    if (a->filter && a->filter != r->filter_index)
    {
        d->wine->SetFileTypeIndex(d->object, a->filter);
        r->filter_index = a->filter;
        d->renamed = FALSE;
        EACH_SINK(d, hr, IFileDialogEvents_OnTypeChange(sink_, (IFileDialog *)d->object));
        if (d->renamed && r->kind == SAVE && SUCCEEDED(d->wine->GetFileName(d->object, &path)) && path)
        {
            WCHAR *with = *path && !find_any(path, L"*?<>|\":/\\") ? join(folder, folder[lstrlenW(folder) - 1] == '\\' ? L"" : L"\\", path) : NULL;
            shell.mem_free(path);
            if (with) { release(a->paths[0]); a->paths[0] = with; }
        }
    }
    if (r->kind == SAVE)
    {
        if (!complete_name(d, r, &a->paths[0], r->filter_index) || !usable(a->paths[0], SAVE)) goto done;
    }
    set_text(&d->name, r->kind == FOLDER ? a->paths[0] : file_part(a->paths[0]));

    if (!(items = items_of(a))) goto done;
    old = d->results;
    d->results = items;
    if (old) IShellItemArray_Release(old);
    EACH_SINK(d, hr, IFileDialogEvents_OnSelectionChange(sink_, (IFileDialog *)d->object));

    if (r->kind == SAVE && r->overwrite && GetFileAttributesW(a->paths[0]) != INVALID_FILE_ATTRIBUTES)
    {
        if (FAILED(hr = IShellItemArray_GetItemAt(d->results, 0, &item))) goto done;
        EACH_SINK(d, hr, IFileDialogEvents_OnOverwrite(sink_, (IFileDialog *)d->object, item, &response));
        IShellItem_Release(item);
        if (FAILED(hr) || response == FDEOR_REFUSE || (response != FDEOR_ACCEPT && !may_replace(r, owner, a->paths[0]))) { verdict = AGAIN; goto done; }
    }
    EACH_SINK(d, hr, IFileDialogEvents_OnFileOk(sink_, (IFileDialog *)d->object));
    if (hr != S_OK) { verdict = AGAIN; goto done; }
    remember_directory(r->kind == FOLDER ? a->paths[0] : folder);
    *result = S_OK;
    verdict = ACCEPT;
done:
    release(folder);
    release(before);
    return verdict;
}

/* --- Show ------------------------------------------------------------------------------------------------ */

/* FALSE: Wine's dialog has to be used. */
static BOOL show(struct dialog *d, HWND owner, HRESULT *result)
{
    FILEOPENDIALOGOPTIONS options;
    struct answer a = { 0 };
    struct request *r;
    enum outcome outcome;
    BOOL done = FALSE;
    HRESULT hr;

    if (!supported(d, &options) || !chooser_ready(d->helper) || !(r = read_item_request(d))) return FALSE;
    /* what the program hears when Wine's dialog opens; it may still change its settings */
    if (d->sinks[0].events)
    {
        if (r->folder) enter_folder(d, r->folder);
        if (d->filter_count) EACH_SINK(d, hr, IFileDialogEvents_OnTypeChange(sink_, (IFileDialog *)d->object));
        free_request(r);
        if (!d->closed && !(r = read_item_request(d))) return FALSE;
        if (d->closed) { *result = d->close_result; return TRUE; }
    }
    owner = top_window(owner);
    for (;;)
    {
        outcome = ask(r, owner, d->helper, &a);
        if (d->closed) { *result = d->close_result; done = TRUE; break; }
        if (outcome == CANCELLED) { *result = E_CANCELLED; done = TRUE; break; }
        if (outcome == FAILED) break;
        switch (conclude(d, r, owner, &a, result))
        {
        case ACCEPT: done = TRUE; goto out;
        case GIVE_UP: goto out;
        case AGAIN: break;
        }
        if (d->closed) { *result = d->close_result; done = TRUE; break; }
        if (!ask_again(r, &a)) break;
    }
out:
    free_answer(&a);
    free_request(r);
    return done;
}

static HRESULT WINAPI Show_(IFileDialog *iface, HWND owner)
{
    struct dialog *d = owner_of(iface);
    IFileDialog2 *object = d->object;
    HRESULT hr;

    if (InterlockedExchange(&d->shown, TRUE)) return E_UNEXPECTED;  /* Wine's answer too */
    IFileDialog2_AddRef(object);
    d->closed = FALSE;
    if (!show(d, owner, &hr))
    {
        forget_answer(d);
        hr = d->wine->Show(d->object, owner);
    }
    else if (hr != S_OK && !d->closed) forget_answer(d);
    d->shown = FALSE;
    IFileDialog2_Release(object);
    return hr;
}

/* Meant to be called from the events, or from a timer while the dialog is open. */
static HRESULT WINAPI Close_(IFileDialog *iface, HRESULT hr)
{
    struct dialog *d = owner_of(iface);
    if (d->shown) { d->close_result = hr; d->closed = TRUE; }
    return d->wine->Close(d->object, hr);
}

/* --- taking charge ------------------------------------------------------------------------------------------ */

static ULONG WINAPI Release_(IFileDialog *iface)
{
    struct dialog *d = owner_of(iface);
    ULONG refs = d->wine->Release(d->object);
    UINT i;

    /* every interface of the object ends up here for its last reference */
    if (refs) return refs;
    forget_answer(d);
    release(d->title); release(d->accept); release(d->defext);
    for (i = 0; i < d->filter_count; i++) { release(d->filters[i].label); release(d->filters[i].patterns); }
    release(d->filters);
    for (i = 0; i < MAX_SINKS; i++) if (d->sinks[i].events) IFileDialogEvents_Release(d->sinks[i].events);
    release(d);
    return 0;
}

static BOOL find_shell(void)
{
    HMODULE ole = GetModuleHandleW(L"ole32.dll"), dll = GetModuleHandleW(L"shell32.dll");
    if (shell.free_list) return TRUE;
    if (!ole || !dll) return FALSE;
    if (!(shell.mem_free = (void *)GetProcAddress(ole, "CoTaskMemFree")) ||
        !(shell.mem_alloc = (void *)GetProcAddress(ole, "CoTaskMemAlloc")) ||
        !(shell.simple_list = (void *)GetProcAddress(dll, "SHSimpleIDListFromPath")) ||
        !(shell.make_array = (void *)GetProcAddress(dll, "SHCreateShellItemArray")) ||
        !(shell.make_item = (void *)GetProcAddress(dll, "SHCreateItemFromIDList")) ||
        !(shell.desktop = (void *)GetProcAddress(dll, "SHGetDesktopFolder"))) return FALSE;
    return (shell.free_list = (void *)GetProcAddress(dll, "ILFree")) != NULL;
}

/* A method table belonging to Wine's DLL, in an object that can be written to. */
static BOOL familiar(void *iface, HMODULE wine_dll)
{
    MEMORY_BASIC_INFORMATION info;
    HMODULE module;
    return iface && VirtualQuery(iface, &info, sizeof(info)) && info.State == MEM_COMMIT && (info.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)) &&
           GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, *(const WCHAR **)iface, &module) &&
           module == wine_dll;
}

void adopt_item_dialog(IUnknown *object, BOOL save, HMODULE wine_dll, const char *helper)
{
    IFileDialog2 *base = NULL;
    IFileDialogCustomize *custom = NULL;
    IFileDialog *kind = NULL;           /* IFileOpenDialog or IFileSaveDialog, which begin the same */
    struct dialog *d = NULL;
    IFileDialogVtbl *tables[2];
    int i;

    IUnknown_QueryInterface(object, &IID_IFileDialog2, (void **)&base);
    IUnknown_QueryInterface(object, save ? &IID_IFileSaveDialog : &IID_IFileOpenDialog, (void **)&kind);
    IUnknown_QueryInterface(object, &IID_IFileDialogCustomize, (void **)&custom);
    if (!familiar(base, wine_dll) || !familiar(kind, wine_dll) || !familiar(custom, wine_dll) ||
        (void *)base == (void *)kind || !find_shell() || !(d = alloc(sizeof(*d)))) goto done;

    d->object = base;
    d->wine = base->lpVtbl;
    d->wine_dll = wine_dll;
    d->helper = helper;
    d->save = save;
    d->base.owner = d->kind.owner = d->custom.owner = d;
    d->base.v = *base->lpVtbl;
    if (save) { wine_save = ((IFileSaveDialog *)kind)->lpVtbl; d->kind.v.save = *wine_save; }
    else { wine_open = ((IFileOpenDialog *)kind)->lpVtbl; d->kind.v.open = *wine_open; }
    wine_custom = custom->lpVtbl;
    d->custom.v = *wine_custom;

    /* IFileDialog2, IFileOpenDialog and IFileSaveDialog all begin with IFileDialog */
    tables[0] = (IFileDialogVtbl *)&d->base.v;
    tables[1] = &d->kind.v.common;
    for (i = 0; i < 2; i++)
    {
#define OURS(name) tables[i]->name = name##_
        OURS(Release); OURS(Show); OURS(SetFileTypes); OURS(Advise); OURS(Unadvise); OURS(SetDefaultFolder); OURS(SetFolder);
        OURS(GetFolder); OURS(GetCurrentSelection); OURS(SetFileName); OURS(GetFileName); OURS(SetTitle); OURS(SetOkButtonLabel);
        OURS(GetResult); OURS(SetDefaultExtension); OURS(Close); OURS(SetFilter);
#undef OURS
    }
    d->base.v.SetNavigationRoot = SetNavigationRoot_;
    if (save)
    {
        d->kind.v.save.SetSaveAsItem = SetSaveAsItem_;
        d->kind.v.save.SetProperties = SetProperties_;
        d->kind.v.save.SetCollectedProperties = SetCollectedProperties_;
    }
    else
    {
        d->kind.v.open.GetResults = GetResults_;
        d->kind.v.open.GetSelectedItems = GetSelectedItems_;
    }
#define OURS(name) d->custom.v.name = name##_
    OURS(EnableOpenDropDown); OURS(AddMenu); OURS(AddPushButton); OURS(AddComboBox); OURS(AddRadioButtonList);
    OURS(AddCheckButton); OURS(AddEditBox); OURS(AddSeparator); OURS(AddText); OURS(StartVisualGroup);
#undef OURS
    /* no other thread knows the object yet */
    base->lpVtbl = &d->base.v;
    kind->lpVtbl = &d->kind.v.common;
    custom->lpVtbl = &d->custom.v;
done:
    if (custom) IFileDialogCustomize_Release(custom);
    if (kind) IFileDialog_Release(kind);
    if (base) IFileDialog2_Release(base);
}
