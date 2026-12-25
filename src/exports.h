/* SPDX-FileCopyrightText: 2026 Camstraps
 * SPDX-License-Identifier: LGPL-2.1-or-later */
/* JUMP: passed on as is; OURS: has a C version in relay.c.
 * Names and ordinals of comdlg32 in Wine 10 and 11, from its comdlg32.spec. The launcher refuses any other set. */
#define EXPORT_LIST \
    OURS(ChooseColorA, 1, 1, 0) \
    OURS(ChooseColorW, 2, 1, 0) \
    OURS(ChooseFontA, 3, 1, 0) \
    OURS(ChooseFontW, 4, 1, 0) \
    OURS(CommDlgExtendedError, 5, 0, 0) \
    OURS(DllGetClassObject, 6, 3, 0x80040111) \
    JUMP(DllRegisterServer, 7, 0, 0x80004005) \
    JUMP(DllUnregisterServer, 8, 0, 0x80004005) \
    OURS(FindTextA, 9, 1, 0) \
    OURS(FindTextW, 10, 1, 0) \
    JUMP(GetFileTitleA, 11, 3, -1) \
    JUMP(GetFileTitleW, 12, 3, -1) \
    OURS(GetOpenFileNameA, 13, 1, 0) \
    OURS(GetOpenFileNameW, 14, 1, 0) \
    OURS(GetSaveFileNameA, 15, 1, 0) \
    OURS(GetSaveFileNameW, 16, 1, 0) \
    JUMP(LoadAlterBitmap, 17, 0, 0) \
    OURS(PageSetupDlgA, 18, 1, 0) \
    OURS(PageSetupDlgW, 19, 1, 0) \
    OURS(PrintDlgA, 20, 1, 0) \
    OURS(PrintDlgExA, 21, 1, 0x80004005) \
    OURS(PrintDlgExW, 22, 1, 0x80004005) \
    OURS(PrintDlgW, 23, 1, 0) \
    OURS(ReplaceTextA, 24, 1, 0) \
    OURS(ReplaceTextW, 25, 1, 0) \
    JUMP(WantArrows, 26, 0, 0) \
    JUMP(dwLBSubclass, 27, 0, 0) \
    JUMP(dwOKSubclass, 28, 0, 0)

/* Other dialogs that set what CommDlgExtendedError reports. */
#define DIALOG_LIST \
    DIALOG(ChooseColorA) \
    DIALOG(ChooseColorW) \
    DIALOG(ChooseFontA) \
    DIALOG(ChooseFontW) \
    DIALOG(FindTextA) \
    DIALOG(FindTextW) \
    DIALOG(PageSetupDlgA) \
    DIALOG(PageSetupDlgW) \
    DIALOG(PrintDlgA) \
    DIALOG(PrintDlgExA) \
    DIALOG(PrintDlgExW) \
    DIALOG(PrintDlgW) \
    DIALOG(ReplaceTextA) \
    DIALOG(ReplaceTextW)
