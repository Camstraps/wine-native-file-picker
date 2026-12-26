# Compatibility register

Two kinds of results, never mixed:

- [Community reports](#community-reports): sent by users about their own systems. The project has not reproduced them.
- [Project tests](#project-tests): made by the project's author, by hand or automatically.

For an overview, see [Compatibility](../README.md#compatibility) in the README. To add your system, send a [compatibility report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml), whether it works or not.

## Community reports

One line per report, newest first.

✅ reported as working · ❌ reported as not working · – not tested by the reporter

| Report | WNFP | Desktop | Distribution | Portal backend | Wine or Proton | Started with | Application | Open | Several files | Save | Folder | Cancel | Problems and remarks |
|---|---|---|---|---|---|---|---|:---:|:---:|:---:|:---:|:---:|---|
| [#2](https://github.com/Camstraps/wine-native-file-picker/issues/2)<br>2026-12-26<br>[Silver-3](https://github.com/Silver-3) | 0.1.0-alpha | KDE Plasma 6.8.4, Wayland | Arch Linux | `xdg-desktop-portal-kde` | Wine 11.23 (Staging) | `wine` | `write` | ✅ | – | ✅ | – | ✅ | None reported |
| [#1](https://github.com/Camstraps/wine-native-file-picker/issues/1)<br>2026-12-26<br>[Silver-3](https://github.com/Silver-3) | 0.1.0-alpha | KDE Plasma 6.8.4, Wayland | Arch Linux | `xdg-desktop-portal-kde` | Proton-CachyOS 11.0-20261204 | Steam, native | Wallpaper Engine | ✅ | ✅ | – | – | ✅ | Steam found `wnfp` only by its full path: see [Steam does not find wnfp](../README.md#steam-does-not-find-wnfp) |

**How to read it**

- A line is about that system, those versions and that application only.
- "–" stays "–", even if the report concludes "Fully working".
- The README counts a line as positive if it has no ❌, partial if it has both ✅ and ❌, and negative if it has no ✅.
- The form does not ask about replacing an existing file, nor about the folder the picker starts in. A report says nothing of them unless its remarks do.

## Project tests

### By hand

On Hyprland with the Folio file chooser: a test application (open, several files, folder, save, cancel, close), and one real game started from Steam with GE-Proton 11-9 (opening files only).

On 26 December 2026, with the public v0.1.0-alpha on Arch Linux, Omarchy and Hyprland, in a Windows application run with GE-Proton 11-9 through Steam: opening and really importing a file worked with the Folio, GTK, KDE, LXQt and COSMIC backends. Saving, folders and several files were not tried by hand with the GTK, KDE, LXQt and COSMIC backends. The GNOME backend was unavailable on this Hyprland setup, for Firefox too, and the tool fell back to Wine's dialog.

### Automated, simulated portal

On one Arch Linux machine, 32 and 64-bit, without a real file chooser: Wine 11.23, Proton 10.0, 11.0, Experimental and Hotfix, several GE-Proton 10 and 11, Proton-CachyOS 11, UMU-Proton 10. The [README](../README.md#wine-and-proton) lists the exact versions.

### Automated, real file choosers

On 26 December 2026, with Wine 11.23 (Staging) on an invisible Sway screen, a virtual mouse and keyboard, and a test application that logs what it receives: the Folio 0.8.7, GTK 1.15.3, KDE 6.8.3, LXQt 1.5.0 and COSMIC 1.12.0 backends. Opening a file, selecting two files, choosing a folder, saving under a new name, saving over an existing file and cancelling returned the right result with all five, and Wine's dialog never opened. The test application writes no file. Reservations:

- KDE: its backend asks `org.freedesktop.portal.Documents` before it accepts a starting folder. That service needs FUSE and cannot run in the test environment, so a minimal stand-in answered in its place.
- COSMIC: the picker ignored the compositor's request to close its window, and the application kept waiting. Cancel and Escape work. Not checked on Hyprland.
- GTK: cancelling was tested with the button only, not with Escape.

### Automated, finding wnfp by its name

On 26 December 2026, for `install.sh --fix-path` and `--undo-path`, in throwaway home folders without access to the real ones. Three levels, from the strongest to the weakest:

| Level | What was real | What was not | Covers |
|---|---|---|---|
| Real desktop on an invisible screen | Sway 1.12 and `startplasma-wayland` 6.8.3 with KWin, started by SDDM's session script. A program they start does not find `wnfp`, makes the correction, finds `wnfp` in the next session, undoes it, and no longer finds it in the third | SDDM itself, the login screen, systemd, the graphics card. Plasma's panel is replaced by a stand-in | Plasma 6; Sway with fish |
| Real login script | SDDM's session script, with a real fish | The desktop: only a command that looks for `wnfp` | The file for fish |
| Simulation | The script and the files it writes | The session: processes that only have the right names | Refusals, conflicts, updating, undoing, and personal files left untouched with bash, zsh and dash |

**No complete graphical login was tested**: not from a login screen, nor with Steam started from the corrected session. GDM, greetd, GNOME, Hyprland, `uwsm`, Plasma on X11, and Sway with another shell than fish are not offered the correction. Hyprland could not start in the test environment, which has no graphics card.

## Not tested yet

Neither by the project nor in a report: distributions other than Arch, complete GNOME, LXQt and COSMIC desktops, KDE Plasma on X11, the `PATH` correction after a complete graphical login, choosing a folder on a complete KDE Plasma desktop, gamescope and the Steam Deck, Steam as a Flatpak or Snap, .NET programs, most real programs.
