# Limitations and risks

This is alpha software. When a request is not fully understood, the program gets Wine's own dialog, as if the tool were not there. Start with `WINE_NATIVE_PICKER_DEBUG=1` to see why.

## Do not use it with anti-cheat

**Do not add it to a game protected by an anti-cheat (Easy Anti-Cheat, BattlEye, VAC, or any other), nor to a competitive online game.**

The launcher makes the program see a different `comdlg32.dll` in place of Wine's. An anti-cheat may treat that as tampering, and the result could be a refused start or a ban. This has never been tested. The tool **does not detect anti-cheats and does not stop you**: it acts on every program you add it to, and on no other.

## When Wine's dialogs remain

- First start of a game, or first start after its Wine or Proton changed: the tool stays out while a prefix is created or updated.
- The prefix is already in use by a program started without the tool.
- The program customises its dialog: hooks, templates, help button, controls added through `IFileDialogCustomize`.
- The old folder dialog, `SHBrowseForFolder`. It is part of `shell32`, which nearly every program loads, and its contract needs a real window. It is not replaced.
- Wine or Proton versions whose `comdlg32` exports other functions than Wine 10 and 11, for example UMU-Proton 9.
- `umu-run` without `PROTONPATH` set to the name or path of an installed Proton.
- A compatibility tool that is only a script calling another Proton.
- No working portal, or a portal older than FileChooser version 3 when a folder is asked for.
- User namespaces are disabled on the system.

## Differences from Wine's dialogs

- The question before replacing a file may appear twice: once from the desktop, once from Wine. The portal does not promise to ask, so the second one is kept to protect your files.
- The "read-only" box is not offered.
- Opening returns existing files only.
- The program learns the folder and selection once you have chosen, not while you browse.
- Labels for the name field and the Cancel button, and places added by the program, are not shown.
- The drives of the prefix (`C:`, `Z:`) are not listed. The portal has no way to add places to a file chooser.
- Native Wayland windows: the chooser is not attached to the program's window.

## Security and privacy

- **This is not a sandbox.** The program keeps all the access it had.
- **`sudo` and other setuid programs do not work** in what is started with the tool. bubblewrap forbids gaining privileges. Steam's own container does the same.
- **Shared computers:** the title, starting folder and suggested name are passed on the helper's command line, which other users can read. The helper blanks them as it starts, so they are visible for a few milliseconds (about 8 ms when measured), and for as long as the dialog is open if the kernel refuses the blanking.
- The answer goes through one temporary file in the prefix, readable by you only and deleted once read.

## What was tested

By automated tests on one Arch Linux machine, 32 and 64-bit, against a simulated portal: Wine 11.23, Proton 10.0, 11.0, Experimental and Hotfix, several GE-Proton 10 and 11, Proton-CachyOS 11, UMU-Proton 10.

By hand, on Hyprland with the Folio file chooser: a test application (open, several files, folder, save, cancel, close), and one real game started from Steam with GE-Proton11-9 (opening files only).

Not tested: other distributions, KDE, GNOME and COSMIC desktops, gamescope and the Steam Deck, Steam as a Flatpak or Snap, .NET programs, most real programs. With `xdg-desktop-portal-gtk` 1.15.3 on the invisible test screen, the dialog opens and cancelling works, but confirming a choice could not be demonstrated.
