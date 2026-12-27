/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#include <windows.h>

/* Whether this process is Wine's own explorer.exe, which also runs the desktop of every
 * program: extra care there. Another program of that name is a program like any other. */
BOOL is_wine_explorer(void);

/* For Wine's explorer.exe: has the desktop's file manager open the folder that the command line
 * asks for. Returns FALSE, having done nothing, if explorer.exe has to go on as usual.
 * May be called while DLLs are being loaded; may wait for the portal. */
BOOL portal_open_folder(const char *helper);
