/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * What the file dialogs share: a request, run through bin/portal-file-chooser while the
 * program keeps handling its messages, and its answer.
 */
#include "chooser.h"

#define MAX_RESULT (4 << 20)
#define HELPER_CHOSEN 0             /* exit statuses of bin/portal-file-chooser */
#define HELPER_CANCELLED 10
#define WINE_OVERWRITE_STRING 119   /* Wine's own translated text */

static NTSTATUS (WINAPI *unix_spawn)(char *const *argv, int wait);
static char *(CDECL *unix_name)(const WCHAR *);
static WCHAR *(CDECL *dos_name)(const char *);

/* --- small tools: this DLL has no C runtime ------------------------------------------- */

/* what RtlMoveMemory becomes */
void *memmove(void *dest, const void *src, size_t n)
{
    char *d = dest;
    const char *s = src;
    if (d < s) while (n--) *d++ = *s++;
    else while (n--) d[n] = s[n];
    return dest;
}

/* what IsEqualGUID becomes */
int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    for (; n; n--, x++, y++) if (*x != *y) return *x - *y;
    return 0;
}

void *alloc(SIZE_T size) { return HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, size); }
void release(void *p) { if (p) HeapFree(GetProcessHeap(), 0, p); }

WCHAR *copy_text(const WCHAR *s, int len)
{
    WCHAR *ret = alloc((len + 1) * sizeof(WCHAR));
    if (ret) RtlMoveMemory(ret, s, len * sizeof(WCHAR));
    return ret;
}

WCHAR *join(const WCHAR *a, const WCHAR *b, const WCHAR *c)
{
    WCHAR *ret = alloc((lstrlenW(a) + lstrlenW(b) + lstrlenW(c) + 1) * sizeof(WCHAR));
    if (ret) { lstrcpyW(ret, a); lstrcatW(ret, b); lstrcatW(ret, c); }
    return ret;
}

const WCHAR *find_any(const WCHAR *s, const WCHAR *set)
{
    const WCHAR *p;
    for (; *s; s++) for (p = set; *p; p++) if (*s == *p) return s;
    return NULL;
}

WCHAR *file_part(WCHAR *path)
{
    WCHAR *p, *ret = path;
    /* a root, "C:\\", is its own name */
    for (p = path; *p; p++) if ((*p == '\\' || *p == '/' || (*p == ':' && p[1] != '\\')) && p[1]) ret = p + 1;
    return ret;
}

/* Same meaning as PathFindExtension: the last dot, unless a space follows; else the end. */
WCHAR *extension(WCHAR *path)
{
    WCHAR *p, *ret = NULL;
    for (p = path; *p; p++)
        if (*p == '\\' || *p == ' ') ret = NULL;
        else if (*p == '.') ret = p;
    return ret ? ret : p;
}

BOOL is_directory(const WCHAR *path)
{
    DWORD attr = GetFileAttributesW(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

/* --- arguments of the helper ------------------------------------------------------------ */

struct args { char *v[MAX_FILTERS + 24]; int n; BOOL bad; };

/* Always "--option=value", so that no value can be mistaken for an option. */
static void add_bytes(struct args *args, const char *option, const char *value)
{
    char *s = alloc(lstrlenA(option) + lstrlenA(value) + 1);
    if (!s || args->n >= ARRAYSIZE(args->v) - 1) { args->bad = TRUE; release(s); return; }
    lstrcpyA(s, option);
    lstrcatA(s, value);
    args->v[args->n++] = s;
}

static void add_text(struct args *args, const char *option, const WCHAR *value)
{
    int len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, -1, NULL, 0, NULL, NULL);
    char *s = len ? alloc(len) : NULL;
    if (!s) { args->bad = TRUE; return; }
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, -1, s, len, NULL, NULL);
    add_bytes(args, option, s);
    release(s);
}

static void add_path(struct args *args, const char *option, const WCHAR *path)
{
    char *s = unix_name(path);
    if (s) add_bytes(args, option, s);
    else args->bad = TRUE;
    release(s);
}

static void free_args(struct args *args)
{
    while (args->n) release(args->v[--args->n]);
}

/* --- the request ------------------------------------------------------------------------- */

/* r may be the first member of a larger allocation. */
void free_request(struct request *r)
{
    DWORD i;
    for (i = 0; i < r->filter_count; i++) { release(r->filters[i].label); release(r->filters[i].patterns); }
    release(r->title); release(r->folder); release(r->name); release(r->accept);
    release(r);
}

/* One line of the filter list. Patterns whose meaning would change are refused. Takes over
 * both strings, which may be NULL. */
BOOL add_filter(struct request *r, WCHAR *label, WCHAR *patterns)
{
    const WCHAR *p, *start;

    if (r->filter_count == MAX_FILTERS) { release(label); release(patterns); return FALSE; }
    r->filters[r->filter_count].label = label;
    r->filters[r->filter_count++].patterns = patterns;
    if (!label || !patterns || !*patterns || find_any(patterns, L"|\\/:<>\"")) return FALSE;
    for (p = start = patterns;; p++)
    {
        if (*p && *p != ';') continue;
        /* "*." means "no extension", which a portal cannot express */
        if (p > start && p[-1] == '.') return FALSE;
        if (!*p) return TRUE;
        start = p + 1;
    }
}

static SRWLOCK last_lock = SRWLOCK_INIT;
static WCHAR last_folder[MAX_PATH];  /* where this program last chose something */

WCHAR *full_directory(const WCHAR *path)
{
    WCHAR *full, *expanded = alloc(MAX_TEXT * sizeof(WCHAR));
    DWORD len = expanded ? ExpandEnvironmentStringsW(path, expanded, MAX_TEXT) : 0;

    if (!len || len > MAX_TEXT || !*expanded || !(full = alloc(MAX_TEXT * sizeof(WCHAR)))) { release(expanded); return NULL; }
    len = GetFullPathNameW(expanded, MAX_TEXT, full, NULL);
    release(expanded);
    if (!len || len >= MAX_TEXT) { release(full); return NULL; }
    if (!is_directory(full))  /* the folder of an existing file will do, as with Wine */
    {
        if (GetFileAttributesW(full) == INVALID_FILE_ATTRIBUTES) { release(full); return NULL; }
        *file_part(full) = 0;
    }
    return full;
}

WCHAR *last_directory(void)
{
    WCHAR last[MAX_PATH];
    AcquireSRWLockShared(&last_lock);
    lstrcpyW(last, last_folder);
    ReleaseSRWLockShared(&last_lock);
    return *last ? full_directory(last) : NULL;
}

void remember_directory(const WCHAR *path)
{
    if (lstrlenW(path) >= MAX_PATH) return;
    AcquireSRWLockExclusive(&last_lock);
    lstrcpyW(last_folder, path);
    ReleaseSRWLockExclusive(&last_lock);
}

/* Splits what the program suggests as file name into r->folder and r->name. */
BOOL set_name(struct request *r, WCHAR *file)
{
    WCHAR *name = file, *end;

    if (find_any(file, L"*?<>|\"")) return FALSE;  /* wildcards here act as a filter in Wine's dialog */
    if (find_any(file, L"\\/"))
    {
        /* a previous multiple selection starts with its folder */
        if (is_directory(file)) { r->folder = full_directory(file); name = file + lstrlenW(file); }
        else
        {
            WCHAR c;
            name = file_part(file);
            c = *name; *name = 0;
            r->folder = full_directory(file);
            *name = c;
        }
    }
    for (end = name + lstrlenW(name); end > name && (end[-1] == '\\' || end[-1] == '/'); ) *--end = 0;
    if (find_any(name, L":")) return FALSE;
    return (r->name = copy_text(name, lstrlenW(name))) != NULL;
}

/* --- running the helper while the program keeps handling its messages ---------------------- */

struct job { struct args args; LONG state, refs; DWORD status; };
enum { WAITING, RUNNING, ABANDONED };

static void drop_job(struct job *job)
{
    if (!InterlockedDecrement(&job->refs)) { free_args(&job->args); release(job); }
}

static DWORD WINAPI helper_thread(void *arg)
{
    struct job *job = arg;
    if (InterlockedCompareExchange(&job->state, RUNNING, WAITING) == WAITING)
        job->status = unix_spawn(job->args.v, 1);
    drop_job(job);
    return 0;
}

/* Returns FALSE if the helper could not run. *stopped: the program is quitting, or destroyed
 * the owner window, or set *close; a modal dialog would have vanished without an answer. */
static BOOL run_helper(struct job *job, HWND owner, char *const *stop, const volatile LONG *close, DWORD *status, BOOL *stopped)
{
    DWORD start = GetTickCount(), ret;
    BOOL disabled = FALSE, active = FALSE, quit = FALSE;
    WPARAM quit_code = 0;
    HWND focus = NULL;
    HANDLE thread;
    MSG msg;

    *stopped = FALSE;
    job->status = ~0u;
    job->refs = 2;
    if (!(thread = CreateThread(NULL, 0, helper_thread, job, 0, NULL))) { job->refs = 1; return FALSE; }
    if (owner)
    {
        active = GetForegroundWindow() == owner;
        disabled = IsWindowEnabled(owner);
        focus = GetFocus();
        if (disabled) EnableWindow(owner, FALSE);
    }
    for (;;)
    {
        ret = MsgWaitForMultipleObjectsEx(1, &thread, 250, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        if (ret == WAIT_OBJECT_0 || ret == WAIT_FAILED) break;
        /* a thread cannot start while the caller holds the loader lock */
        if (GetTickCount() - start > 5000 && InterlockedCompareExchange(&job->state, ABANDONED, WAITING) == WAITING) break;
        if ((owner && !IsWindow(owner)) || (close && *close)) *stopped = TRUE;
        /* one message at a time, so that a busy queue cannot hide the end of the helper */
        else if (ret == WAIT_OBJECT_0 + 1 && PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT) { quit = *stopped = TRUE; quit_code = msg.wParam; }
            else if (!CallMsgFilterW(&msg, MSGF_DIALOGBOX)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
        }
        if (*stopped)
        {
            unix_spawn(stop, 1);
            WaitForSingleObject(thread, 3000);
            break;
        }
    }
    if (disabled && IsWindow(owner))
    {
        EnableWindow(owner, TRUE);
        if (active && !*stopped)
        {
            /* With X11 the desktop grants this later. A window opened meanwhile, such as a question,
             * would lose the keyboard to the owner: wait, without taking any message. */
            SetForegroundWindow(owner);
            for (start = GetTickCount(); GetForegroundWindow() != owner && GetTickCount() - start < 500; Sleep(5))
                PeekMessageW(&msg, NULL, 0, 0, PM_NOREMOVE);
        }
        /* disabling took the keyboard away; if the window never lost its place in front,
         * no activation message will give it back */
        if (focus && IsWindow(focus) && GetForegroundWindow() == owner && !GetFocus()) SetFocus(focus);
    }
    ret = WaitForSingleObject(thread, 0);
    CloseHandle(thread);
    if (quit) PostQuitMessage(quit_code);
    if (ret == WAIT_OBJECT_0) *status = job->status;
    return ret == WAIT_OBJECT_0;
}

/* --- the answer ----------------------------------------------------------------------------- */

void free_answer(struct answer *a)
{
    while (a->count) release(a->paths[--a->count]);
    release(a->paths);
    a->paths = NULL;
}

static char *read_and_delete(const WCHAR *path, DWORD *size)
{
    HANDLE file = CreateFileW(path, GENERIC_READ | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING,
                              FILE_FLAG_DELETE_ON_CLOSE, NULL);
    char *data = NULL;
    DWORD len, got = 0;

    if (file == INVALID_HANDLE_VALUE) return NULL;
    len = GetFileSize(file, NULL);
    if (len && len < MAX_RESULT && (data = alloc(len + 1)) &&
        (!ReadFile(file, data, len, &got, NULL) || got != len || data[len - 1])) { release(data); data = NULL; }
    CloseHandle(file);
    *size = len;
    return data;
}

/* Only what Windows programs can open: a drive letter and a valid name. Wine shows other
 * files under a short alias, which its own dialog can offer. */
BOOL usable(const WCHAR *path, enum kind kind)
{
    WCHAR *copy, *name;
    BOOL ok = FALSE;
    int len = lstrlenW(path);
    DWORD attr;

    if (len < (kind == FOLDER ? 3 : 4) || path[1] != ':' || path[2] != '\\' || find_any(path + 3, L"*?<>|\":/")) return FALSE;
    if (path[len - 1] == '.' || path[len - 1] == ' ' || (len > 3 && path[len - 1] == '\\')) return FALSE;
    attr = GetFileAttributesW(path);
    if (attr != INVALID_FILE_ATTRIBUTES) return !(attr & FILE_ATTRIBUTE_DIRECTORY) == (kind != FOLDER);
    if (kind != SAVE || !(copy = copy_text(path, len))) return FALSE;
    name = file_part(copy);
    *name = 0;
    ok = is_directory(copy);
    release(copy);
    return ok;
}

/* "filter\0path\0path\0" */
static BOOL read_answer(const WCHAR *file, BOOL multiple, enum kind kind, struct answer *a)
{
    DWORD size = 0, count = 0;
    char *data = read_and_delete(file, &size), *p;
    BOOL ok = FALSE;

    if (!data) return FALSE;
    for (p = data; p < data + size; p++) if (!*p) count++;
    if (count < 2 || (count > 2 && !multiple) || !(a->paths = alloc(count * sizeof(*a->paths)))) goto done;
    for (p = data; *p >= '0' && *p <= '9'; p++) a->filter = a->filter * 10 + *p - '0';
    if (*p) goto done;
    for (p++; p < data + size; p += lstrlenA(p) + 1)
    {
        WCHAR *path = *p ? dos_name(p) : NULL;
        if (!path) goto done;
        a->paths[a->count++] = path;
        if (kind == FOLDER && lstrlenW(path) > 3 && path[lstrlenW(path) - 1] == '\\') path[lstrlenW(path) - 1] = 0;
        if (!usable(path, kind)) goto done;
    }
    ok = TRUE;
done:
    release(data);
    return ok;
}

/* --- one dialog ------------------------------------------------------------------------------ */

static void new_token(WCHAR *token)
{
    static LONG count;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    wsprintfW(token, L"%08x%08x%08x%08x%08x", GetCurrentProcessId(), GetCurrentThreadId(),
              InterlockedIncrement(&count), now.HighPart, now.LowPart);
}

enum outcome ask(struct request *r, HWND owner, const char *helper, struct answer *a)
{
    WCHAR token[48], number[16], temp[MAX_PATH], *out = NULL, *text;
    struct job *job = alloc(sizeof(*job));
    struct args stop = { { 0 } };
    enum outcome outcome = FAILED;
    BOOL stopped;
    DWORD i, status, xid;

    if (!job) return FAILED;
    job->refs = 1;
    new_token(token);
    i = GetTempPathW(MAX_PATH, temp);
    if (!i || i >= MAX_PATH || !(out = join(temp, L"file-chooser-", token))) goto done;

    add_bytes(&job->args, helper, "");
    add_bytes(&job->args, r->kind == SAVE ? "save" : r->kind == FOLDER ? "directory" : "open", "");
    add_text(&job->args, "--token=", token);
    add_path(&job->args, "--out=", out);
    add_text(&job->args, "--title=", r->title);
    if (r->accept && *r->accept) add_text(&job->args, "--accept-label=", r->accept);
    if (r->multiple) add_bytes(&job->args, "--multiple", "");
    if (r->folder) add_path(&job->args, "--folder=", r->folder);
    if (r->kind == SAVE && r->name && *r->name) add_text(&job->args, "--name=", r->name);
    for (i = 0; i < r->filter_count; i++)
    {
        if ((text = join(r->filters[i].label, L"|", r->filters[i].patterns))) add_text(&job->args, "--filter=", text);
        else job->args.bad = TRUE;
        release(text);
    }
    wsprintfW(number, L"%u", r->filter_index);
    add_text(&job->args, "--filter-index=", number);
    /* the X11 window behind the owner, if the display driver tells */
    if (owner && (xid = (DWORD)(DWORD_PTR)GetPropA(owner, "__wine_x11_whole_window")))
    {
        wsprintfW(number, L"x11:%x", xid);
        add_text(&job->args, "--parent=", number);
    }
    add_bytes(&stop, helper, "");
    add_bytes(&stop, "stop", "");
    add_text(&stop, "--token=", token);
    if (job->args.bad || stop.bad) goto done;

    if (run_helper(job, owner, stop.v, r->close, &status, &stopped))
    {
        if (status == HELPER_CHOSEN && !stopped) outcome = read_answer(out, r->multiple, r->kind, a) ? CHOSEN : FAILED;
        else if (status == HELPER_CANCELLED) outcome = CANCELLED;
    }
    if (stopped) { outcome = CANCELLED; DeleteFileW(out); }
done:
    free_args(&stop);
    drop_job(job);
    release(out);
    return outcome;
}

/* The desktop may have asked already, but the portal does not promise it, and it never saw
 * the extension added here. */
BOOL may_replace(struct request *r, HWND owner, const WCHAR *path)
{
    WCHAR text[256];
    if (!r->overwrite || GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return TRUE;
    if (!LoadStringW(r->wine_dll, WINE_OVERWRITE_STRING, text, ARRAYSIZE(text))) lstrcpyW(text, L"File already exists.\nDo you want to replace it?");
    return MessageBoxW(owner, text, r->title, MB_YESNO | MB_ICONEXCLAMATION) == IDYES;
}

/* Back to the dialog, where the user left it. */
BOOL ask_again(struct request *r, struct answer *a)
{
    WCHAR *path = a->paths[0], *name = file_part(path);

    release(r->name);
    release(r->folder);
    r->name = copy_text(name, name == path ? 0 : lstrlenW(name));
    if (name != path) *name = 0;
    r->folder = copy_text(path, lstrlenW(path));
    if (a->filter) r->filter_index = a->filter;
    free_answer(a);
    a->filter = 0;
    return r->name && r->folder;
}

/* Not GetAncestor(GA_ROOT), which returns NULL for ordinary windows in some Proton versions. */
HWND top_window(HWND hwnd)
{
    HWND parent;
    if (!hwnd || !IsWindow(hwnd)) return NULL;
    while ((GetWindowLongW(hwnd, GWL_STYLE) & WS_CHILD) && (parent = GetAncestor(hwnd, GA_PARENT)) &&
           parent != GetDesktopWindow()) hwnd = parent;
    return hwnd;
}

BOOL chooser_ready(const char *helper)
{
    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    unix_spawn = (void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "__wine_unix_spawnvp");
    unix_name = (void *)GetProcAddress(kernel, "wine_get_unix_file_name");
    dos_name = (void *)GetProcAddress(kernel, "wine_get_dos_file_name");
    return unix_spawn && unix_name && dos_name && *helper;
}
