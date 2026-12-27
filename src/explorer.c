/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
/*
 * Folders for the desktop's file manager. Programs ask for them, directly or through
 * ShellExecute, by starting explorer.exe: this looks at its command line before it runs.
 * Whatever is not plainly one existing folder, or one existing file to select, is left to Wine.
 */
#include "explorer.h"
#include "chooser.h"

#define HELPER_SHOWN 0              /* exit statuses of "bin/portal-file-chooser show" */
#define HELPER_DECLINED 10          /* the user was asked, and wants no window */

static BOOL same_text(const WCHAR *a, const WCHAR *b, int len)
{
    return CompareStringOrdinal(a, len, b, len, TRUE) == CSTR_EQUAL;
}

/* Like wcsnicmp(p, option, lstrlenW(option)) == 0 */
static BOOL starts(const WCHAR *p, const WCHAR *option)
{
    int i, len = lstrlenW(option);
    for (i = 0; i < len; i++) if (!p[i]) return FALSE;
    return same_text(p, option, len);
}

BOOL is_wine_explorer(void)
{
    static const WCHAR *const places[] = { L"\\explorer.exe", L"\\system32\\explorer.exe", L"\\syswow64\\explorer.exe" };
    WCHAR me[MAX_PATH], windows[MAX_PATH];
    DWORD i, len = GetModuleFileNameW(NULL, me, MAX_PATH), start = GetSystemWindowsDirectoryW(windows, MAX_PATH);

    if (!len || len >= MAX_PATH || !start || start >= len || !same_text(me, windows, start)) return FALSE;
    for (i = 0; i < ARRAYSIZE(places); i++)
        if (len - start == (DWORD)lstrlenW(places[i]) && same_text(me + start, places[i], len - start)) return TRUE;
    return FALSE;
}

static WCHAR *skip_spaces(WCHAR *p)
{
    while (*p == ' ' || (*p >= '\t' && *p <= '\r')) p++;
    return p;
}

/* The one path of the command line, or NULL. Reads what parse_command_line in Wine's
 * programs/explorer/explorer.c reads, and refuses what that would open differently. */
static WCHAR *requested(BOOL *select)
{
    WCHAR *p = GetCommandLineW(), *path, *end;

    if (*p == '"') { for (p++; *p && *p != '"'; p++) {} if (*p) p++; }
    else while (*p && *p != ' ' && *p != '\t') p++;
    for (;;)
    {
        p = skip_spaces(p);
        if (starts(p, L"/n")) { p += 2; if (*p == ',') p++; }
        else if (starts(p, L"/e,")) p += 3;
        else break;
    }
    if ((*select = starts(p, L"/select,"))) p = skip_spaces(p + 8);
    /* above all /desktop, once seen in quotes; also /root and /cd */
    else if (*p == '/' || (*p == '"' && p[1] == '/')) return NULL;
    if (*p == '"') { for (end = ++p; *end && *end != '"'; end++) {} }
    else for (end = p; *end && *end != ','; end++) {}
    if (end == p || *skip_spaces(*end == '"' ? end + 1 : end)) return NULL;  /* nothing, or more than one thing */
    if ((path = copy_text(p, end - p))) path[end - p] = 0;
    return path;
}

/* The existing folder to open, in full, or NULL. */
static WCHAR *folder_to_open(void)
{
    BOOL select;
    WCHAR *asked = requested(&select), *full = NULL, *name;
    DWORD len = asked ? GetFullPathNameW(asked, 0, NULL, NULL) : 0, got, attr;

    if (len && (full = alloc(len * sizeof(WCHAR))) && (got = GetFullPathNameW(asked, len, full, NULL)) && got < len &&
        full[1] == ':' && full[2] == '\\')
    {
        while (got > 3 && full[got - 1] == '\\') full[--got] = 0;
        attr = GetFileAttributesW(full);
        if (attr != INVALID_FILE_ATTRIBUTES && (select || (attr & FILE_ATTRIBUTE_DIRECTORY)))
        {
            /* No portable way to select a file in the default file manager: its folder will do. */
            if (select && got > 3 && (name = file_part(full)) > full + 2) *name = 0;
            release(asked);
            return full;
        }
    }
    release(asked);
    release(full);
    return NULL;
}

BOOL portal_open_folder(const char *helper)
{
    NTSTATUS (WINAPI *unix_spawn)(char *const *, int) = (void *)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "__wine_unix_spawnvp");
    char *(CDECL *unix_name)(const WCHAR *) = (void *)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "wine_get_unix_file_name");
    WCHAR *folder;
    char *path, *argv[5];
    NTSTATUS status = -1;

    if (!unix_spawn || !unix_name || !*helper || !(folder = folder_to_open())) return FALSE;
    if ((path = unix_name(folder)) && *path == '/')
    {
        argv[0] = (char *)helper;
        argv[1] = (char *)"show";
        argv[2] = (char *)"--folder";
        argv[3] = path;
        argv[4] = NULL;
        status = unix_spawn(argv, TRUE);  /* the exit status, or why the helper did not run */
    }
    release(path);
    release(folder);
    return status == HELPER_SHOWN || status == HELPER_DECLINED;
}
