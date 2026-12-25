/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
#include <windows.h>

/* Takes charge of an IFileOpenDialog or IFileSaveDialog just created by Wine's DLL: its Show
 * will use the desktop's dialog whenever possible. Leaves the object alone if anything about
 * it is unfamiliar. helper must stay valid. */
void adopt_item_dialog(IUnknown *object, BOOL save, HMODULE wine_dll, const char *helper);
