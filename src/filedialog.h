/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#include <windows.h>
#include <commdlg.h>

/* Shows the desktop's file dialog for GetOpenFileName/GetSaveFileName. OPENFILENAMEA and
 * OPENFILENAMEW have the same layout; "ansi" tells which one ofn really is.
 * Returns FALSE, leaving *ofn untouched, if Wine's own dialog has to be used instead.
 * Otherwise *result and *error are what the API returns and CommDlgExtendedError reports. */
BOOL portal_file_dialog(OPENFILENAMEW *ofn, BOOL ansi, BOOL save, HMODULE wine_dll,
                        const char *helper, BOOL *result, DWORD *error);
