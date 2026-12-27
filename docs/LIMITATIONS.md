# Limitations and risks

This is beta software. When a request is not fully understood, the program gets Wine's own dialog or Explorer, as if the tool were not there. Start with `WINE_NATIVE_PICKER_DEBUG=1` to see why.

## Do not use it with anti-cheat

**Do not add it to a game protected by an anti-cheat (Easy Anti-Cheat, BattlEye, VAC, or any other), nor to a competitive online game.**

The launcher makes the program see a different `comdlg32.dll` and `explorer.exe` in place of Wine's. An anti-cheat may treat that as tampering, and the result could be a refused start or a ban. This has never been tested.

As a precaution, the launcher looks for the files and folders of known anti-cheats, by name, in the game's folder. If it finds one, it lays nothing, says so, and starts the game normally. It does the same if its first three levels are too large to be searched (two seconds, or 100,000 entries). There is no option to force it. **Do not rely on it:**

- The list will never be complete, and a very deep folder is not searched to the end.
- VAC and the protections of a single game may leave no trace in the folder.
- Finding nothing proves nothing. The rule above stays the same.

## When Wine's dialogs remain

- First start of a game, or first start after its Wine or Proton changed: the tool stays out while a prefix is created or updated.
- The prefix is already in use by another program, even one started with the tool.
- The program customises its dialog: hooks, templates, help button, controls added through `IFileDialogCustomize`.
- The old folder dialog, `SHBrowseForFolder`. It is part of `shell32`, which nearly every program loads, and its contract needs a real window. It is not replaced.
- Wine or Proton versions whose `comdlg32` exports other functions than Wine 10 and 11, for example UMU-Proton 9.
- `umu-run` without `PROTONPATH` set to the name or path of an installed Proton.
- A compatibility tool that is only a script calling another Proton.
- No working portal, a backend that cannot open its file chooser on your desktop, or a portal older than FileChooser version 3 when a folder is asked for.
- User namespaces are disabled on the system or, with Proton, do not work one inside another. This is expected on Ubuntu 24.04 and later, see [Dependencies](DEPENDENCIES.md#ubuntu-2404-and-later).
- bubblewrap is older than 0.11, or installed setuid, and the Proton copies its DLLs into the prefix, such as GE-Proton 10.

If the portal itself crashes while a chooser is open, the program goes on with Wine's dialog, but the chooser's window may stay on the screen. Seen with the Folio and GTK backends, with other portal clients too: the tool can no longer reach that window. Close it by hand; what you choose in it is ignored.

## Folders in your file manager

On by default since v0.2.0-beta. `WINE_NATIVE_PICKER_FOLDERS=0` turns it off and keeps the file picker.

These stay with Wine's Explorer:

- everything listed above that keeps the tool out of a prefix;
- files, virtual folders (*My Computer*, `shell:`), network paths (`\\server\share`), folders that do not exist or that you cannot read, and Explorer started without a folder;
- a portal without `OpenURI`. It needs a backend that provides `AppChooser`: GTK, KDE and GNOME do, LXQt and COSMIC do not;
- any Proton, if bubblewrap is older than 0.11 or installed setuid.

What to expect:

- **The file is not selected.** When a program asks to show a file, its folder opens. There is no common way to select a file in the default file manager.
- **Real folders only.** The virtual `Data` folder of Mod Organizer 2, for example, exists only for the programs it starts. Your file manager shows the real folder, without the merged mods.
- **No window at all** if your file manager fails as it starts: the portal reports a success, and the tool cannot tell. Repair the file manager, or turn folders off.
- **A slow portal** can make a program look frozen while it waits. After about 10 seconds without an answer, Wine's Explorer opens. If the portal asks you which application to use, it waits for your choice; closing that question opens nothing.
- In rare cases, such as the portal crashing at that very moment, both windows may open.

To do this, the launcher lays a copy of Wine's `explorer.exe`, adapted in memory, over the original. A program that copies `explorer.exe` elsewhere while it runs copies the adapted one.

## Repair of a prefix

Apart from the temporary file of an answer (see [Security and privacy](#security-and-privacy)), the tool writes only one thing in a prefix: it puts Wine's own `comdlg32.dll` or `explorer.exe` back where one of its files was left. With v0.1.1-alpha and earlier, this could happen when a program updated the prefix while it ran (`wineboot -u`). In our tests Wine did not run that file, but the tool no longer recognised the prefix and left Wine's dialogs there.

- v0.2.0-beta prevents this. One case remains: in a prefix made of links, a Linux command removes these links while the program runs, then the prefix is updated.
- The repair happens at the next start with `wnfp`, if no program uses the prefix.
- Only a file that is the tool's own, to the last byte, is replaced. Yours, a changed one or an unknown one is left alone, and the program keeps Wine's dialogs or Explorer.
- **Known defect:** if WNFP itself is stopped, or the computer loses power, while it writes the repaired file, an incomplete `comdlg32.dll.wnfp-new` or `explorer.exe.wnfp-new` can stay in the prefix. WNFP does not recognise it and makes no further repair of that file. The program still starts, but may keep Wine's dialogs or Explorer. With `WINE_NATIVE_PICKER_DEBUG=1`, a line ends with `.wnfp-new is in the way`. Close every program of that prefix, then delete the file named in that line, and only that one. This should be corrected in a later version.

## Differences from Wine's dialogs

- The question before replacing a file may appear twice: once from the desktop, once from Wine. The portal does not promise to ask, so the second one is kept to protect your files.
- The "read-only" box is not offered.
- Opening returns existing files only.
- The program learns the folder and selection once you have chosen, not while you browse.
- Labels for the name field and the Cancel button, and places added by the program, are not shown.
- The drives of the prefix (`C:`, `Z:`) are not among the chooser's shortcuts: the portal has no way to add places. `C:` can still be reached by browsing to the prefix, see [Finding the C: drive](#finding-the-c-drive).
- Native Wayland windows: the chooser is not attached to the program's window.
- **Keyboard on KDE Plasma:** an [independent test](COMPATIBILITY.md#independent-tests) of v0.1.0-alpha reports that programs stopped accepting keyboard input after opening a file, until one switches to another window and back. The project has not reproduced this, and has not corrected it. Whether v0.2.0-beta has it too is not known.

### Finding the C: drive

`C:` is an ordinary folder inside the prefix. Typical locations:

| Started with | `C:` is in |
|---|---|
| Wine | `~/.wine/drive_c/` |
| Steam Proton | `<SteamLibrary>/steamapps/compatdata/<AppID>/pfx/drive_c/` |

These paths depend on your setup, for example on `WINEPREFIX` or on where your Steam library is. Folders whose name starts with a dot, such as `.wine`, are hidden: show hidden files in the picker to see them.

## Security and privacy

- **This is not a sandbox.** The program keeps all the access it had.
- **`sudo` and other setuid programs do not work** in what is started with the tool. bubblewrap forbids gaining privileges. Steam's own container does the same.
- **Shared computers:** the title, starting folder and suggested name, or the folder to open, are passed on the helper's command line, which other users can read. The helper blanks them as it starts, so they are visible for a few milliseconds (about 8 ms when measured), and for as long as the dialog is open if the kernel refuses the blanking.
- The answer goes through one temporary file in the prefix, readable by you only and deleted once read.

## What was tested

The results are kept elsewhere. What they do not list may or may not work.

- [Compatibility](../README.md#compatibility): overview, in the README.
- [Compatibility register](COMPATIBILITY.md): the [community reports](COMPATIBILITY.md#community-reports), the [independent tests](COMPATIBILITY.md#independent-tests), the [project's own tests](COMPATIBILITY.md#project-tests) and what is [not tested yet](COMPATIBILITY.md#not-tested-yet).
