/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * GetOpenFileName and GetSaveFileName through bin/portal-file-chooser.
 *
 * Rule: whatever this file does not fully understand is left to Wine's own dialog, except a
 * dialog the user cancelled. The caller's structure is written only once the outcome is known.
 */
#include "filedialog.h"
#include "chooser.h"
#include <cderr.h>

/* Not listed, hence left to Wine: hooks, templates, help button, OFN_NOVALIDATE,
 * OFN_CREATEPROMPT, old 8.3 names and any flag unknown here. */
#define SUPPORTED_FLAGS (OFN_READONLY | OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | \
    OFN_ALLOWMULTISELECT | OFN_EXTENSIONDIFFERENT | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | \
    OFN_SHAREAWARE | OFN_NOREADONLYRETURN | OFN_NOTESTFILECREATE | OFN_NONETWORKBUTTON | \
    OFN_EXPLORER | OFN_NODEREFERENCELINKS | OFN_LONGNAMES | OFN_ENABLESIZING | \
    OFN_DONTADDTORECENT | OFN_FORCESHOWHIDDEN)

/* A string of the caller, at most max characters with its end, as WCHARs. NULL if unusable. */
static WCHAR *caller_text(const void *s, BOOL ansi, DWORD max)
{
    const char *a = s;
    const WCHAR *w = s;
    WCHAR *ret;
    DWORD n = 0;
    int len;

    while (n < max && (ansi ? a[n] : w[n])) n++;
    if (n == max) return NULL;
    if (!ansi) return copy_text(w, n);
    if (!n) return alloc(sizeof(WCHAR));
    if (!(len = MultiByteToWideChar(CP_ACP, 0, a, n, NULL, 0)) || !(ret = alloc((len + 1) * sizeof(WCHAR)))) return NULL;
    MultiByteToWideChar(CP_ACP, 0, a, n, ret, len);
    return ret;
}

/* --- the request ------------------------------------------------------------------------- */

struct ofn_request { struct request r; OPENFILENAMEW *ofn; BOOL ansi, save; WCHAR *defext; };

/* "label\0*.a;*.b\0...\0" */
static BOOL read_filters(struct ofn_request *q, const void *list)
{
    const char *at = list;
    SIZE_T unit = q->ansi ? 1 : sizeof(WCHAR);
    WCHAR *text[2];
    int i;

    while (q->ansi ? *at : *(const WCHAR *)at)
    {
        for (i = 0; i < 2; i++)
        {
            text[i] = caller_text(at, q->ansi, MAX_TEXT);
            at += unit * ((q->ansi ? lstrlenA(at) : lstrlenW((const WCHAR *)at)) + 1);
        }
        if (!add_filter(&q->r, text[0], text[1])) return FALSE;
    }
    return TRUE;
}

static BOOL current_directory_matches(const struct request *r)
{
    WIN32_FIND_DATAW data;
    WCHAR one[MAX_PATH];
    HANDLE find;
    DWORD i, n;
    const WCHAR *p;

    for (i = 0; i < r->filter_count; i++)
        for (p = r->filters[i].patterns, n = 0;; p++)
        {
            if (*p && *p != ';') { if (n < MAX_PATH - 1 && (n || *p != ' ')) one[n++] = *p; continue; }
            one[n] = 0;
            n = 0;
            if (*one && (find = FindFirstFileW(one, &data)) != INVALID_HANDLE_VALUE) { FindClose(find); return TRUE; }
            if (!*p) break;
        }
    return FALSE;
}

/* The starting folder, in Wine's order: path in lpstrFile, lpstrInitialDir, last one used,
 * current directory if it holds matching files. Otherwise the desktop decides. */
static BOOL read_location(struct ofn_request *q)
{
    WCHAR *file, *initial;
    BOOL ok;

    if (!(file = caller_text(q->ofn->lpstrFile, q->ansi, min(q->ofn->nMaxFile, MAX_TEXT)))) return FALSE;
    ok = set_name(&q->r, file);
    release(file);
    if (!ok) return FALSE;
    if (!q->r.folder && q->ofn->lpstrInitialDir)
    {
        if (!(initial = caller_text(q->ofn->lpstrInitialDir, q->ansi, MAX_TEXT))) return FALSE;
        if (*initial) q->r.folder = full_directory(initial);
        release(initial);
    }
    if (!q->r.folder) q->r.folder = last_directory();
    if (!q->r.folder && current_directory_matches(&q->r)) q->r.folder = full_directory(L".");
    return TRUE;
}

static void free_ofn_request(struct ofn_request *q) { release(q->defext); free_request(&q->r); }

static struct ofn_request *read_request(OPENFILENAMEW *ofn, BOOL ansi, BOOL save, HMODULE wine_dll)
{
    struct ofn_request *q;
    DWORD flags;

    if (ofn->lStructSize != sizeof(*ofn) && ofn->lStructSize != OPENFILENAME_SIZE_VERSION_400W) return NULL;
    flags = ofn->Flags;
    if (flags & ~SUPPORTED_FLAGS) return NULL;
    if ((flags & OFN_ALLOWMULTISELECT) && (!(flags & OFN_EXPLORER) || save)) return NULL;
    /* a ticked "read-only" box that the user could not untick */
    if (!save && (flags & (OFN_READONLY | OFN_HIDEREADONLY)) == OFN_READONLY) return NULL;
    if (ofn->lStructSize == sizeof(*ofn) && (ofn->FlagsEx & ~OFN_EX_NOPLACESBAR)) return NULL;
    if (!ofn->lpstrFile || ofn->nMaxFile < 2 || ofn->lpstrCustomFilter) return NULL;

    if (!(q = alloc(sizeof(*q)))) return NULL;
    q->ofn = ofn; q->ansi = ansi; q->save = save;
    q->r.wine_dll = wine_dll;
    q->r.kind = save ? SAVE : OPEN;
    q->r.overwrite = (flags & OFN_OVERWRITEPROMPT) != 0;
    q->r.multiple = (flags & OFN_ALLOWMULTISELECT) != 0;
    if (ofn->lpstrFilter && !read_filters(q, ofn->lpstrFilter)) goto failed;
    if (q->r.filter_count) q->r.filter_index = ofn->nFilterIndex && ofn->nFilterIndex <= q->r.filter_count ? ofn->nFilterIndex : 1;
    if (ofn->lpstrDefExt)
    {
        if (!(q->defext = caller_text(ofn->lpstrDefExt, ansi, MAX_PATH))) goto failed;
        if (find_any(q->defext, L"*?<>|\"/\\:") || *q->defext == '.') goto failed;
    }
    if (ofn->lpstrTitle) q->r.title = caller_text(ofn->lpstrTitle, ansi, MAX_TEXT);
    else
    {
        WCHAR text[128] = L"";
        if (save) LoadStringW(wine_dll, WINE_SAVE_AS_STRING, text, ARRAYSIZE(text));
        q->r.title = copy_text(text, lstrlenW(text));
    }
    if (!q->r.title || !read_location(q)) goto failed;
    return q;
failed:
    free_ofn_request(q);
    return NULL;
}

/* --- the answer ----------------------------------------------------------------------------- */

/* Extension of the selected filter, or lpstrDefExt, for a name typed without one. */
static BOOL add_extension(struct ofn_request *q, WCHAR **path, DWORD filter)
{
    WCHAR *p, *end, *with;

    if (!q->defext || *extension(*path)) return TRUE;
    p = q->defext;
    if (filter && filter <= q->r.filter_count)
    {
        WCHAR *dot = q->r.filters[filter - 1].patterns;
        for (end = dot; *end && *end != ';'; end++) ;
        while (end > dot && end[-1] == ' ') end--;
        while (dot < end && *dot != '.') dot++;
        if (dot < end)
        {
            if (!(p = copy_text(dot + 1, end - dot - 1))) return FALSE;
            if (find_any(p, L"*?")) { release(p); p = q->defext; }
        }
    }
    with = *p ? join(*path, L".", p) : NULL;
    if (*p && !with) { if (p != q->defext) release(p); return FALSE; }
    if (p != q->defext) release(p);
    if (with) { release(*path); *path = with; }
    return TRUE;
}

/* Characters of s for the caller, end included. 0 if s cannot be written in its code page. */
static DWORD caller_length(const WCHAR *s, BOOL ansi)
{
    BOOL lossy = FALSE;
    DWORD len;
    if (!ansi) return lstrlenW(s) + 1;
    /* CP_UTF8 as ANSI code page accepts neither the flag nor the pointer */
    if (GetACP() == CP_UTF8) return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, s, -1, NULL, 0, NULL, NULL);
    len = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, s, -1, NULL, 0, NULL, &lossy);
    return lossy ? 0 : len;
}

static void put(void *dest, DWORD at, const WCHAR *s, DWORD len, BOOL ansi)
{
    if (ansi) WideCharToMultiByte(CP_ACP, 0, s, -1, (char *)dest + at, len, NULL, NULL);
    else RtlMoveMemory((WCHAR *)dest + at, s, len * sizeof(WCHAR));
}

/* A name outside the ANSI code page is given by its short alias, which opens the same file.
 * (Wine's dialog would return question marks.) */
static BOOL make_representable(struct ofn_request *q, struct answer *a)
{
    BOOL lossy = FALSE;
    DWORD i, len;

    for (i = 0; i < a->count; i++) if (!caller_length(a->paths[i], q->ansi)) lossy = TRUE;
    if (!lossy) return TRUE;
    for (i = 0; i < a->count; i++)
    {
        WCHAR *alias = (len = GetShortPathNameW(a->paths[i], NULL, 0)) ? alloc((len + 1) * sizeof(WCHAR)) : NULL;
        if (!alias) return FALSE;
        if (!GetShortPathNameW(a->paths[i], alias, len + 1) || !caller_length(alias, q->ansi) || !usable(alias, OPEN))
        {
            release(alias);
            return FALSE;
        }
        release(a->paths[i]);
        a->paths[i] = alias;
    }
    return TRUE;
}

/* Writes the caller's structure. FALSE: impossible to express, nothing was written. */
static BOOL deliver(struct ofn_request *q, struct answer *a, BOOL *result, DWORD *error)
{
    OPENFILENAMEW *ofn = q->ofn;
    WCHAR *path = a->paths[0], *name = file_part(path), *ext, saved, *folder;
    DWORD i, need, offset, folder_len = name - path, flags;

    /* the folder, without its last backslash unless it is a root */
    if (!(folder = copy_text(path, folder_len > 3 ? folder_len - 1 : folder_len))) return FALSE;

    if (a->count == 1)
    {
        saved = *name; *name = 0;
        offset = caller_length(path, q->ansi) - 1;
        *name = saved;
        need = caller_length(path, q->ansi) + (q->r.multiple ? 1 : 0);
    }
    else
    {
        need = offset = caller_length(folder, q->ansi);
        for (i = 0; i < a->count; i++)
        {
            WCHAR *n = file_part(a->paths[i]);
            /* one folder and names: nothing else fits the format */
            if ((DWORD)(n - a->paths[i]) != folder_len ||
                CompareStringOrdinal(a->paths[i], folder_len, path, folder_len, FALSE) != CSTR_EQUAL) { release(folder); return FALSE; }
            need += caller_length(n, q->ansi);
        }
        need++;
    }
    if (offset > 0xffff) { release(folder); return FALSE; }

    if (need > ofn->nMaxFile)
    {
        /* the caller finds the size it needs in the first two bytes */
        *(WORD *)ofn->lpstrFile = min(need, 0xffff);
        *result = FALSE;
        *error = FNERR_BUFFERTOOSMALL;
        release(folder);
        return TRUE;
    }

    flags = ofn->Flags & ~OFN_EXTENSIONDIFFERENT;
    if (!q->save && (flags & OFN_FILEMUSTEXIST)) flags |= OFN_PATHMUSTEXIST;
    ext = extension(name);
    if (a->count == 1)
    {
        put(ofn->lpstrFile, 0, path, caller_length(path, q->ansi), q->ansi);
        if (q->r.multiple) put(ofn->lpstrFile, need - 1, L"", 1, q->ansi);
        ofn->nFileExtension = 0;
        if (*ext)
        {
            saved = ext[1]; ext[1] = 0;
            i = caller_length(path, q->ansi) - 1;
            ext[1] = saved;
            if (i <= 0xffff) ofn->nFileExtension = i;
            if (q->defext && ext[1] && lstrcmpiW(ext + 1, q->defext)) flags |= OFN_EXTENSIONDIFFERENT;
        }
        if (ofn->lpstrFileTitle && ofn->nMaxFileTitle)
        {
            WCHAR *title = copy_text(name, lstrlenW(name));
            int len = lstrlenW(name);
            while (title && len && caller_length(title, q->ansi) > ofn->nMaxFileTitle) title[--len] = 0;
            put(ofn->lpstrFileTitle, 0, title ? title : L"", title ? caller_length(title, q->ansi) : 1, q->ansi);
            release(title);
        }
    }
    else
    {
        DWORD at = offset;
        put(ofn->lpstrFile, 0, folder, offset, q->ansi);
        for (i = 0; i < a->count; i++)
        {
            WCHAR *n = file_part(a->paths[i]);
            DWORD len = caller_length(n, q->ansi);
            put(ofn->lpstrFile, at, n, len, q->ansi);
            at += len;
        }
        put(ofn->lpstrFile, at, L"", 1, q->ansi);
        ofn->nFileExtension = 0;
    }
    ofn->nFileOffset = offset;
    ofn->Flags = flags;
    ofn->nFilterIndex = !q->r.filter_count ? 0 : a->filter && a->filter <= q->r.filter_count ? a->filter : q->r.filter_index;

    if (!(flags & OFN_NOCHANGEDIR)) SetCurrentDirectoryW(folder);
    remember_directory(folder);
    release(folder);
    *result = TRUE;
    *error = 0;
    return TRUE;
}

BOOL portal_file_dialog(OPENFILENAMEW *ofn, BOOL ansi, BOOL save, HMODULE wine_dll,
                        const char *helper, BOOL *result, DWORD *error)
{
    struct answer a = { 0 };
    struct ofn_request *q;
    enum outcome outcome;
    BOOL done = FALSE;
    HWND owner;

    if (!ofn || !chooser_ready(helper) || !(q = read_request(ofn, ansi, save, wine_dll))) return FALSE;
    owner = top_window(ofn->hwndOwner);

    while ((outcome = ask(&q->r, owner, helper, &a)) == CHOSEN && save)
    {
        if (!add_extension(q, &a.paths[0], a.filter ? a.filter : q->r.filter_index) || !usable(a.paths[0], SAVE)) { outcome = FAILED; break; }
        if (may_replace(&q->r, owner, a.paths[0])) break;
        if (!ask_again(&q->r, &a)) { outcome = FAILED; break; }
    }
    if (outcome == CANCELLED)
    {
        *result = FALSE;
        *error = 0;
        done = TRUE;
    }
    else if (outcome == CHOSEN) done = make_representable(q, &a) && deliver(q, &a, result, error);
    free_answer(&a);
    free_ofn_request(q);
    return done;
}
