/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
/* Shared by filedialog.c (GetOpenFileName...) and itemdialog.c (IFileDialog). */
#include <windows.h>

#define MAX_FILTERS 200
#define MAX_TEXT 0x8000             /* characters in any one string of the request */
#define WINE_SAVE_AS_STRING 1204    /* Wine's own translated text */

enum kind { OPEN, SAVE, FOLDER };
enum outcome { CHOSEN, CANCELLED, FAILED };

struct filter { WCHAR *label, *patterns; };

struct request
{
    HMODULE wine_dll;
    enum kind kind;
    BOOL multiple, overwrite;       /* overwrite: ask before giving an existing file */
    WCHAR *title, *folder, *name, *accept;
    struct filter filters[MAX_FILTERS];
    DWORD filter_count, filter_index;
    const volatile LONG *close;     /* if not NULL: closes the dialog once set */
};

struct answer { WCHAR **paths; DWORD count, filter; };

void *alloc(SIZE_T size);           /* zeroed */
void release(void *p);
WCHAR *copy_text(const WCHAR *s, int len);
WCHAR *join(const WCHAR *a, const WCHAR *b, const WCHAR *c);
const WCHAR *find_any(const WCHAR *s, const WCHAR *set);
WCHAR *file_part(WCHAR *path);
WCHAR *extension(WCHAR *path);
BOOL is_directory(const WCHAR *path);
WCHAR *full_directory(const WCHAR *path);
WCHAR *last_directory(void);        /* where this program last chose something, or NULL */
void remember_directory(const WCHAR *path);

BOOL add_filter(struct request *r, WCHAR *label, WCHAR *patterns);
BOOL set_name(struct request *r, WCHAR *file);
void free_request(struct request *r);
void free_answer(struct answer *a);

BOOL chooser_ready(const char *helper);
HWND top_window(HWND hwnd);
enum outcome ask(struct request *r, HWND owner, const char *helper, struct answer *a);
BOOL usable(const WCHAR *path, enum kind kind);
BOOL may_replace(struct request *r, HWND owner, const WCHAR *path);
BOOL ask_again(struct request *r, struct answer *a);
