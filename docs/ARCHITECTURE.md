# Architecture

Goal: Windows programs started with Wine or Proton use the desktop's file chooser, without changing Wine, Proton or the prefixes.

```
Windows program ─ GetOpenFileName, GetSaveFileName, IFileOpenDialog, IFileSaveDialog
   └ relay comdlg32.dll (src/)          laid in memory by bin/wine-native-picker, in a private mount namespace
        ├ understood ─ bin/portal-file-chooser ─ D-Bus ─ XDG Desktop Portal ─ the desktop's file chooser
        └ otherwise ── Wine's own comdlg32
```

| File | Role |
|---|---|
| `bin/wine-native-picker` | Checks Wine and the prefix, lays the relay, starts the command. At the slightest doubt, starts it unchanged. |
| `bin/portal-file-chooser` | Portal client. Python standard library only; knows neither Wine nor any desktop. |
| `src/relay.c` | Passes every function on to Wine, except those of the file dialogs. |
| `src/chooser.c` | Common part: runs the portal client while the program keeps handling its messages, reads the answer. |
| `src/filedialog.c` | Contract of `GetOpenFileName` and `GetSaveFileName`, A and W. |
| `src/itemdialog.c` | Contract of `IFileOpenDialog` and `IFileSaveDialog`, folders included. |

No code names a desktop, a distribution or a file chooser. Which chooser appears is up to the portal's configuration.

## Rules

1. A request that is not fully understood: Wine's dialog, without asking the portal.
2. No portal, a failing one, or an answer no Windows program can use: Wine's dialog.
3. Cancelled or closed by the user: cancelled for the program too, never followed by Wine's dialog.

The program's structure is written only once the outcome is known.

The portal answers "2, ended in some other way" both for a failure and, on some desktops, for a closed window. It counts as a failure if an `org.freedesktop.impl.portal.*` service left the bus, if there is none, or if the answer came within 0.5 s. Otherwise it is a cancellation.

## The launcher

- It finds the Wine in the command and accepts its `comdlg32.dll` only if it is a Wine builtin with exactly the known exports.
- It lays the relay over that file with bubblewrap, from memory. The mounts vanish with the program and are invisible to others.
- Wine's DLL stays available to the relay under another name, `comdlgwo.dll`, from a copy changed in memory. `private/` holds the files these mounts cover.
- It stays out while a prefix is missing, about to be updated, or in use. Otherwise Wine could copy the relay into the prefix, or programs sharing its `wineserver` could be affected.

## IFileDialog

Windows gets these objects from `DllGetClassObject` in `comdlg32`, so no other DLL has to be replaced. The object remains Wine's, with its reference count and COM identity. Only its method tables are replaced, by copies in which a few methods lead to `itemdialog.c`. That code passes every call on to Wine and notes what Wine cannot be asked later: title, filters, event sinks. Wine's dialog is therefore always ready to take over. If a table does not belong to Wine's DLL, the object is left alone.

Events the program receives:

- on opening, as with Wine: `OnFolderChanging`, `OnFolderChange`, `OnTypeChange`;
- after the choice: folder and type changes if any, `OnSelectionChange`, `OnOverwrite`, `OnFileOk`;
- a refusal (`S_FALSE` from `OnFileOk`, folder or replacement refused) opens the chooser again at the same place;
- `Close` closes the chooser, and `Show` returns the requested code.

After a dialog was shown, `GetFolder` keeps returning its folder even if `SetFolder` names another. Wine does the same.

## Requests left to Wine

`IFileDialog`:

- any control added through `IFileDialogCustomize`;
- `FOS_NOVALIDATE`, `FOS_CREATEPROMPT`, `FOS_ALLNONSTORAGEITEMS` or an unknown option; folders or multiple selection when saving;
- `SetFilter`, `SetNavigationRoot`, `SetSaveAsItem`, `SetProperties`, should Wine accept them one day;
- more than 16 event sinks.

`GetOpenFileName` and `GetSaveFileName`:

- `OFN_ENABLEHOOK`, `OFN_ENABLETEMPLATE(HANDLE)`, `OFN_ENABLEINCLUDENOTIFY`, `OFN_SHOWHELP`: the program customises the dialog;
- `OFN_NOVALIDATE`, `OFN_CREATEPROMPT`: names a portal cannot return;
- `OFN_ALLOWMULTISELECT` without `OFN_EXPLORER` (old format), or when saving;
- `OFN_READONLY` ticked without `OFN_HIDEREADONLY`; any unknown flag, in `FlagsEx` too;
- `lpstrCustomFilter`, a malformed filter, the filter `*.` ("no extension"), wildcards in `lpstrFile`;
- no `lpstrFile`; `lpstrDefExt` starting with a dot or holding a forbidden character.

After the choice: a name Windows forbids, files from different folders, a path that cannot be written in the program's ANSI code page.

For an ANSI program, a name outside its code page is given by its short alias where Wine's dialog would return question marks.

Limits visible to users are in [LIMITATIONS.md](LIMITATIONS.md).

## Installing

- `install.sh` prepares the new version next to the old one, checks it, then swaps them by renaming. If a step fails, the installed version is put back. The version before stays in `wine-native-picker.previous`, whose own `install.sh` goes back to it.
- It ends by telling whether `wnfp` is found by its name, in the terminal and by Steam, and `install.sh --check-path` does only that. It reads the `PATH` of the running Steam in `/proc`. Steam's client may run in a container with another `PATH`, but starts games outside of it, so the process outside is the one read. Without Steam running, the `PATH` of the systemd user session only gives a hint. `--check-path` only reads and prints.
- `path-setup.py` does `--fix-path` and `--undo-path`. All it can do is create one small file of its own, or remove it. It never edits a file of the user, and proposes a file only where that was tested:
  - **Plasma 6 on Wayland**, recognised by `startplasma-wayland` and `KDE_SESSION_VERSION`: `~/.config/plasma-workspace/env/wnfp.sh`, which Plasma reads whatever the login manager and shell.
  - **Sway started directly by SDDM, with fish as login shell**, recognised by its parent processes and by the checksum of SDDM's session script: `~/.config/fish/conf.d/wnfp.fish`.
  - bash, zsh and dash have no such folder, so there it only gives the full path and a line to add oneself.
  - It does not use `~/.config/environment.d`: Plasma replaces the `PATH` set there, and SDDM's script does not read it.
- It writes only after a "y" typed in a terminal, never over an existing file, and not through symbolic links. It never runs the user's startup files. It removes its file only if nobody edited it.
- `MANIFEST` lists the installed files and their checksums. `uninstall.sh` deletes those files and no others. It asks separately about the file of `--fix-path`, even with `--yes`, and keeps it by default.
- Both refuse to act while a program uses the relay: deleting `private/` would take Wine's DLL away from it.
- `package.sh VERSION` makes the archive and its checksum in `dist/`, or nothing if a file is missing, outdated or unexpected. The archive contains the built relay, so users need no compiler. The build is reproducible with the same tools.

## Tests

The automated tests are development tools and are not part of this repository or of the release archive. What they covered is summarised in the [README](../README.md#compatibility) and in [LIMITATIONS.md](LIMITATIONS.md). Building and installing do not need them.
