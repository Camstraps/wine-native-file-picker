# Compatibility register

Four kinds of results, never mixed:

- [Community reports](#community-reports): sent by users about their own systems. The project has not reproduced them.
- [Independent tests](#independent-tests): published by others, on their own initiative. The project has not reproduced them.
- [Project tests, by hand](#by-hand): the project's author used WNFP on a real desktop.
- [Project tests, automated](#automated-simulated-portal): run on one Arch Linux machine, without a complete desktop.

**Only Arch Linux was tested**, by the project as well as in every report and test listed here.

For an overview, see [Compatibility](../README.md#compatibility) in the README. To add your system, send a [compatibility report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml), whether it works or not.

## Community reports

One line per report, newest first.

✅ reported as working · ❌ reported as not working · – not tested by the reporter

| Report | WNFP | Desktop | Distribution | Portal backend | Wine or Proton | Started with | Application | Open | Several files | Save | Folder | Cancel | File manager | Problems and remarks |
|---|---|---|---|---|---|---|---|:---:|:---:|:---:|:---:|:---:|:---:|---|
| [#2](https://github.com/Camstraps/wine-native-file-picker/issues/2)<br>2026-12-26<br>[Silver-3](https://github.com/Silver-3) | 0.1.0-alpha | KDE Plasma 6.8.4, Wayland | Arch Linux | `xdg-desktop-portal-kde` | Wine 11.23 (Staging) | `wine` | `write` | ✅ | – | ✅ | – | ✅ | – | None reported |
| [#1](https://github.com/Camstraps/wine-native-file-picker/issues/1)<br>2026-12-26<br>[Silver-3](https://github.com/Silver-3) | 0.1.0-alpha | KDE Plasma 6.8.4, Wayland | Arch Linux | `xdg-desktop-portal-kde` | Proton-CachyOS 11.0-20261204 | Steam, native | Wallpaper Engine | ✅ | ✅ | – | – | ✅ | – | Steam found `wnfp` only by its full path: see [Steam does not find wnfp](TROUBLESHOOTING.md#steam-does-not-find-wnfp) |

**How to read it**

- A line is about that system, those versions and that application only.
- "–" stays "–", even if the report concludes "Fully working".
- "File manager" is about folders that open in the Linux file manager. It exists since v0.2.0-beta.
- A line is positive if it has no ❌, partial if it has both ✅ and ❌, and negative if it has no ✅. So far: 2 positive, 0 partial, 0 negative.
- **A positive report does not mean that every feature works.** No report has tested choosing a folder yet, for example.
- The form does not ask about replacing an existing file, nor about the folder the picker starts in. A report says nothing of them unless its remarks do.

## Independent tests

### Linux und Ich, 27 December 2026

Christoph Langner tested WNFP for the blog Linux und Ich: [Wine Native File Picker: Linux File Dialogs for Wine and Proton](https://linuxundich.de/en/wine-proton-native-file-dialogs/). These are his results, **about v0.1.0-alpha**, the version the article presents. Opening folders in the file manager did not exist yet.

| | Details |
|---|---|
| System | Arch Linux, Wine 11.23 |
| Desktops | GNOME and KDE Plasma. The article does not give their versions, nor the portal backends |
| Applications | Notepad++ and Wine's WordPad |
| Tried | Opening one file, opening two at once, choosing a folder, overwriting a file, cancelling |
| Result | "Every time, the desktop's dialog appeared, and the result arrived correctly in the program" |
| Not part of the test | Proton |

Problems he observed:

- **KDE Plasma, keyboard:** after opening a file, both programs stopped accepting keyboard input, while the mouse kept working. Typing worked again after switching to another window and back. He did not see this on GNOME, nor with Notepad++ started without WNFP.
- **Overwriting is asked twice:** first by the desktop, then by Wine. This one is [on purpose](LIMITATIONS.md#differences-from-wines-dialogs).
- **Notepad++ keeps Wine's dialog for *Save As*,** because it adds a checkbox of its own. See [When Wine's dialogs remain](LIMITATIONS.md#when-wines-dialogs-remain).
- **`C:` is missing from the sidebar.** See [Finding the C: drive](LIMITATIONS.md#finding-the-c-drive).

The project has not reproduced the keyboard problem, and has not corrected it. Whether v0.2.0-beta has it too is not known.

## Project tests

### Overview

#### Wine and Proton

| Version | Used by hand | Automated tests |
|---|:---:|:---:|
| wine-staging 11.23 | Test application, Mod Organizer 2.5.2 (development version) | ✅ |
| GE-Proton 11-9 | One game, opening files only (v0.1.0-alpha) | ✅ |
| GE-Proton 11-3, 11-5 to 11-8, 11-12, 11-14, 11-19 | – | ✅ |
| GE-Proton 10-14, 10-28, 10-29, 10-32 to 10-34 | – | ✅ |
| Proton Experimental 11.0-100 | Wallpaper Engine (development version) | ✅ |
| Proton 10.0, 11.0, Hotfix | – | ✅ |
| Proton-CachyOS 11.0-20261125 | – | ✅ |
| UMU-Proton 10.0-4 | – | ✅ |
| UMU-Proton 9.0-4e | – | ❌ Not supported, keeps Wine's dialogs |

- **24 Proton builds passed the automated tests.** They are 21 versions; GE-Proton 10-33, GE-Proton 11-14 and Proton-CachyOS were each tested a second time with another vkd3d.
- Experimental and Hotfix were tested as installed on 27 December 2026.

#### File picker backends

A backend is only the part that shows the picker. **None of these results covers a complete KDE, LXQt or COSMIC desktop.** For KDE Plasma, see the [community reports](#community-reports) and the [independent test](#independent-tests).

**By hand, on Hyprland**

| | Folio | GTK | KDE | LXQt | COSMIC | GNOME |
|---|:---:|:---:|:---:|:---:|:---:|:---:|
| Open a file ¹ | ✅ | ✅ | ✅ | ✅ | ✅ | ❌ ² |
| Several files, folder, save | ✅ ³ | – | – | – | – | – |

**Automated, on an invisible Sway screen** ⁴

| | Folio | GTK | KDE | LXQt | COSMIC |
|---|:---:|:---:|:---:|:---:|:---:|
| Open a file | ✅ | ✅ | ✅ | ✅ | ✅ |
| Select several files | ✅ | ✅ | ✅ | ✅ | ✅ |
| Choose a folder | ✅ | ✅ | ✅ | ✅ | ✅ |
| Save under a new name | ✅ | ✅ | ✅ | ✅ | ✅ |
| Save over an existing file | ✅ | ✅ | ✅ | ✅ | ✅ |
| Cancel | ✅ | ✅ | ✅ | ✅ | ✅ |
| Start in the requested folder | ✅ | ✅ | ✅ ⁵ | ✅ | ✅ |
| Close the picker's window | ✅ | ✅ | ✅ | ✅ | ⚠️ ⁶ |

✅ works · ⚠️ see the note · ❌ unavailable or failed on the tested setup · – not tested

1. A Windows application really imported the chosen file. WNFP v0.1.0-alpha and GE-Proton 11-9, through Steam.
2. **GNOME:** its backend reported `Non-compatible display server, exposing settings only`, and Firefox could not open its picker either. WNFP correctly fell back to Wine's dialog. Not part of the automated tests.
3. With a test application.
4. With Wine 11.23 (Staging) and a test application, which logs the paths it receives. It writes no file, so "save" means that it got the right path. Versions and date: [real file choosers](#automated-real-file-choosers).
5. **KDE:** its backend asks the desktop's document service before it accepts a starting folder. That service cannot run in the test environment, so a minimal stand-in answered in its place.
6. **COSMIC:** the picker ignored a request from the window manager to close it, and the application kept waiting. Its Cancel button and the Escape key work. Seen on Sway; not checked on Hyprland.

#### File managers

| File manager | By hand, on Hyprland | Automated, on an invisible Sway screen |
|---|:---:|:---:|
| Folio | ✅ In Mod Organizer 2.5.2 with Wine 11.23 (Staging), and in Wallpaper Engine with Proton Experimental | ✅ |
| Thunar | – | ✅ |
| Dolphin | – | ✅ |

WNFP names no file manager: the portal starts your default one. Others may or may not work.

#### Desktop environments

| Desktop | Used by hand, by the project |
|---|:---:|
| Hyprland, with Omarchy on Arch Linux | ✅ |
| KDE Plasma, GNOME, LXQt, COSMIC | Not tested by the project |

#### Ways to start

| Method | Used by hand | Automated tests |
|---|:---:|:---:|
| `wine` | ✅ | ✅ |
| Steam, native package | ✅ Wallpaper Engine; one game with v0.1.0-alpha | Containers only (Steam Linux Runtime 4, sniper) |
| `umu-run` | – | ✅ GE-Proton 11-19 |

### By hand

On Hyprland with the Folio file chooser: a test application (open, several files, folder, save, cancel, close), and one real game started from Steam with GE-Proton 11-9 (opening files only).

On 26 December 2026, with the public v0.1.0-alpha on Arch Linux, Omarchy and Hyprland, in a Windows application run with GE-Proton 11-9 through Steam: opening and really importing a file worked with the Folio, GTK, KDE, LXQt and COSMIC backends. Saving, folders and several files were not tried by hand with the GTK, KDE, LXQt and COSMIC backends. The GNOME backend was unavailable on this Hyprland setup, for Firefox too, and the tool fell back to Wine's dialog.

On 27 December 2026, with v0.1.1-alpha, in Mod Organizer 2.5.2 with Wine 11.23 (Staging), on Omarchy, Hyprland and Folio:

| Action | Result |
|---|---|
| Choose the folder of Fallout: New Vegas | ✅ Mod Organizer recognised the game and its DLC |
| Open the archive picker | ✅ The picker opened. Installing an archive was not checked |
| *Open Game Folder* | Opens Wine's Explorer, as without WNFP: it asks for a file manager, not for a file picker, and this version does not handle that |

On 27 December 2026, with the development version of v0.2.0-beta, in Mod Organizer 2.5.2 with Wine 11.23 (Staging), on Omarchy, Hyprland and Folio:

| Action | Result |
|---|---|
| Install a mod (EVE) from an archive chosen in the picker | ✅ The mod was really installed |
| *Open in Explorer* | ✅ The right folder opened in Folio |
| Turn off folders alone | ✅ Works independently of the file picker |
| Wine's `comdlg32.dll` and `explorer.exe` in the prefixes, checked afterwards | ✅ Wine's own files, in the test prefix and in `~/.wine` |

Folders were still off by default in that version, and turned on with a variable. The present switch, `WINE_NATIVE_PICKER_FOLDERS=0`, came later and was tried in the next test.

On 27 December 2026, with a later development version of v0.2.0-beta, in Wallpaper Engine 2.9.74 started from Steam with Proton Experimental 11.0-100, on Omarchy, Hyprland and Folio:

| Action | Result |
|---|---|
| Default settings | ✅ The native file picker and the native file manager both worked |
| Import a JPG and a PNG image chosen in the picker | ✅ Recognised by Wallpaper Engine |
| Open the folder of a Workshop item | ✅ The right folder opened in Folio |
| `WINE_NATIVE_PICKER_FOLDERS=0` | ✅ Native file picker, Wine's Explorer for folders |
| `WINE_NATIVE_PICKER_DISABLE=1` | ✅ Wine's own windows for both |
| Wine's `comdlg32.dll` and `explorer.exe` in the prefix, checked before and after | ✅ Identical, and no file of WNFP left there |

Two rare cases of the launcher were corrected after this test: a program that did not start if messages could not be written, and an anti-cheat search that could skip a second folder. The automated tests were run again, except the complete set of the file dialogs, whose code did not change.

This covers one application, one Proton version and one desktop. Not tried by hand with this version: a real game, saving or choosing a folder in a program started from Steam, another file manager, another desktop.

### Automated, simulated portal

On one Arch Linux machine, 32 and 64-bit, without a real file chooser: Wine 11.23, Proton 10.0, 11.0, Experimental and Hotfix, several GE-Proton 10 and 11, Proton-CachyOS 11, UMU-Proton 10. The complete set, 9,300 checks of the file dialogs for Wine and for each Proton build, was run again with all of them for v0.2.0-beta, on 27 December 2026. The exact versions are [listed above](#wine-and-proton).

### Automated, real file choosers

On 26 December 2026, with Wine 11.23 (Staging) on an invisible Sway screen, a virtual mouse and keyboard, and a test application that logs what it receives: the Folio 0.8.7, GTK 1.15.3, KDE 6.8.3, LXQt 1.5.0 and COSMIC 1.12.0 backends. Opening a file, selecting two files, choosing a folder, saving under a new name, saving over an existing file and cancelling returned the right result with all five, and Wine's dialog never opened. The test application writes no file. Reservations:

- KDE: its backend asks `org.freedesktop.portal.Documents` before it accepts a starting folder. That service needs FUSE and cannot run in the test environment, so a minimal stand-in answered in its place.
- COSMIC: the picker ignored the compositor's request to close its window, and the application kept waiting. Cancel and Escape work. Not checked on Hyprland.
- GTK: cancelling was tested with the button only, not with Escape.

### Automated, opening folders

On 27 December 2026, with development versions of v0.2.0-beta, for a test program and for Mod Organizer 2.5.2:

- **Real file managers**, on an invisible Sway screen, with Wine 11.23 (Staging): Folio, Thunar and Dolphin, each set as the default in turn, opened the right folder.
- **Simulated file manager:** Mod Organizer 2.5.2 with Proton 10.0, Proton 11.0 and GE-Proton 10-34. Its twelve requests led to the right folder.
- **28 ways to open something**, by a test program: Wine 11.23, Proton 10.0, 11.0, Experimental and Hotfix, GE-Proton 10-34 and 11-19. With each, 18 led to the file manager and the 10 others stayed with Wine, as intended.
- **Prefixes:** created, updated, interrupted and moved to another Proton, with Wine 11.23 and nine Protons. No file of WNFP stayed in them, except in the case described in [Limitations](LIMITATIONS.md#repair-of-a-prefix).
- **Anti-cheat precaution:** made-up folders with the known names, and similar ones that must not match. No anti-cheat and no protected game was started.
- **Refusals and failures:** virtual folders, missing paths, no portal, a portal that fails or does not answer. Wine's Explorer took over.

These automated tests were not started by Steam itself.

### Automated, finding wnfp by its name

On 26 December 2026, for `install.sh --fix-path` and `--undo-path`, in throwaway home folders without access to the real ones. Three levels, from the strongest to the weakest:

| Level | What was real | What was not | Covers |
|---|---|---|---|
| Real desktop on an invisible screen | Sway 1.12 and `startplasma-wayland` 6.8.3 with KWin, started by SDDM's session script. A program they start does not find `wnfp`, makes the correction, finds `wnfp` in the next session, undoes it, and no longer finds it in the third | SDDM itself, the login screen, systemd, the graphics card. Plasma's panel is replaced by a stand-in | Plasma 6; Sway with fish |
| Real login script | SDDM's session script, with a real fish | The desktop: only a command that looks for `wnfp` | The file for fish |
| Simulation | The script and the files it writes | The session: processes that only have the right names | Refusals, conflicts, updating, undoing, and personal files left untouched with bash, zsh and dash |

**No complete graphical login was tested**: not from a login screen, nor with Steam started from the corrected session. GDM, greetd, GNOME, Hyprland, `uwsm`, Plasma on X11, and Sway with another shell than fish are not offered the correction. Hyprland could not start in the test environment, which has no graphics card.

## Not tested yet

Neither by the project, nor in a report or an independent test. These may or may not work:

- **With v0.2.0-beta:** a real game started from Steam; saving or choosing a folder in a program started from Steam; opening folders on a complete desktop other than Hyprland; complete GNOME and KDE Plasma desktops, tested with earlier versions only.
- **With any version:** distributions other than Arch Linux, complete LXQt and COSMIC desktops, KDE Plasma on X11, Wine without the staging patches (the independent test does not say which one it used), other Wine and Proton versions, Lutris, Heroic, Bottles, Steam as a Flatpak or Snap, the Steam Deck, gamescope, the `PATH` correction after a complete graphical login, .NET programs, most real programs.
