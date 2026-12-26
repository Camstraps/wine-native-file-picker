<div align="center">

<img src="assets/logo.svg" alt="Wine Native File Picker logo" width="150">

# Wine Native File Picker

**Native Linux file dialogs for Wine and Proton**

![Status: alpha](https://img.shields.io/badge/status-alpha-d79921?style=flat-square&labelColor=3c3836)
[![License: LGPL-2.1-or-later](https://img.shields.io/badge/license-LGPL--2.1--or--later-d79921?style=flat-square&labelColor=3c3836)](LICENSE)
![Platform: Linux](https://img.shields.io/badge/platform-Linux-d79921?style=flat-square&labelColor=3c3836)

[Overview](#overview) ·
[Features](#features) ·
[Installation](#installation) ·
[Usage](#usage) ·
[Compatibility](#compatibility) ·
[How it works](#how-it-works)
<br>
[Known limitations](#known-limitations) ·
[Troubleshooting](#troubleshooting) ·
[Updating & Uninstalling](#updating--uninstalling) ·
[Contributing](#contributing) ·
[License](#license)

</div>

## Overview

Windows programs started with Wine or Proton normally show Wine's own file dialogs. With this tool, they open **your desktop's file chooser** instead, through [XDG Desktop Portal](https://flatpak.github.io/xdg-desktop-portal/).

Wine, Proton, Steam and your prefixes are not modified. When a request is not fully understood, the program simply gets Wine's dialog, as if the tool were not there.

<div align="center">
<table>
  <tr>
    <th align="center">Before: Wine</th>
    <th align="center">After: native chooser</th>
  </tr>
  <tr>
    <td align="center" valign="middle"><img src="assets/before.png" alt="Wine's file dialog showing a Documents folder" width="290"></td>
    <td align="center" valign="middle"><img src="assets/after.png" alt="The Folio file chooser showing the same folder, with a file selected and previewed" width="452"></td>
  </tr>
</table>
<sub>Same program, same folder, same scale. Shown here: Folio with a Gruvbox theme. Yours will look like your own desktop.</sub>
</div>

<br>

<details>
<summary><b>See it in action</b></summary>
<br>
<div align="center">
<img src="assets/demo.gif" alt="Browsing a folder in the Folio file chooser and selecting Meeting notes.txt" width="875">
<br>
<sub>Folio, opened by a Windows program running in Wine.</sub>
</div>
</details>

## Features

- **Open, save, choose a folder:** one or several files, in the classic and the modern Windows dialogs.
- **Context is kept:** title, file filters, starting folder and suggested name reach your chooser.
- **Programs stay responsive** while the chooser is open.
- **Cancel means cancel:** Wine's dialog never pops up afterwards.
- **32-bit and 64-bit** programs, including inside Steam's containers.
- **Nothing permanent:** the change exists in memory, for that program only, and disappears with it.

> [!WARNING]
> **Do not use this tool with games protected by an anti-cheat, nor with competitive online games.**
> The program sees a replaced `comdlg32.dll`, which an anti-cheat may treat as tampering. This could lead to a refused start or a **ban**. It has never been tested, and the tool neither detects anti-cheats nor stops you.

## Installation

Installs for the current user only. No root needed.

**Requirements**

- bubblewrap, with unprivileged user namespaces allowed
- Python 3.9 or later, as `/usr/bin/python3`
- xdg-desktop-portal, with a backend that provides a file chooser
- a supported Wine or Proton, see [Compatibility](#compatibility)

**From a release archive**

```sh
sha256sum -c wine-native-file-picker-0.1.0-alpha.tar.gz.sha256
tar -xzf wine-native-file-picker-0.1.0-alpha.tar.gz
cd wine-native-file-picker-0.1.0-alpha
./install.sh
```

**From source**, with mingw-w64 GCC (x86_64 and i686) and `winebuild`:

```sh
./build.sh
./install.sh
```

`~/.local/bin` must be in your `PATH`, and in the one Steam sees. Otherwise, use the full path: `/home/YOU/.local/bin/wnfp`.

## Usage

Put `wnfp` in front of the command. It is short for `wine-native-picker`; both are the same.

| Where | Command |
|---|---|
| Steam launch options | `wnfp %command%` |
| Wine | `wnfp wine application.exe` |
| umu | `PROTONPATH=GE-Proton11-19-x86_64 wnfp umu-run application.exe` |

For umu, `PROTONPATH` must be the name or full path of a Proton that is already installed.

> [!NOTE]
> The first start of a game, and the first one after changing Proton, keeps Wine's dialogs. Close it and start again.

To turn the tool off for one start:

```sh
WINE_NATIVE_PICKER_DISABLE=1 wnfp %command%
```

## Compatibility

This is alpha software, so the two kinds of evidence are kept apart:

- **Used by hand:** a person used it on a real desktop.
- **Automated tests:** run on one Arch Linux machine. For each Wine and Proton version, 9,300 checks against a *simulated* portal, without a real file chooser.

### Wine and Proton

| Version | Used by hand | Automated tests |
|---|:---:|:---:|
| wine-staging 11.23 | Test application | ✅ |
| GE-Proton 11-9 | One game, opening files only | ✅ |
| GE-Proton 11-3, 11-5 to 11-8, 11-12, 11-14, 11-19 | – | ✅ |
| GE-Proton 10-14, 10-28, 10-29, 10-32 to 10-34 | – | ✅ |
| Proton 10.0, 11.0, Experimental, Hotfix | – | ✅ |
| Proton-CachyOS 11.0-20261125 | – | ✅ |
| UMU-Proton 10.0-4 | – | ✅ |
| UMU-Proton 9.0-4e | – | ❌ Not supported, keeps Wine's dialogs |

Experimental and Hotfix were tested as installed on 25 December 2026.

### Desktops and file choosers

| Environment | Used by hand | Automated tests |
|---|:---:|:---:|
| Folio on Hyprland | ✅ Open, several files, folder, save, cancel | – |
| Folio on an invisible Sway screen | – | ✅ |
| xdg-desktop-portal-gtk 1.15.3, same screen | – | ⚠️ Opens and cancels; confirming a choice not demonstrated |

### Ways to start

| Method | Used by hand | Automated tests |
|---|:---:|:---:|
| `wine` | ✅ | ✅ |
| Steam, native package | ✅ | Containers only (Steam Linux Runtime 4, sniper) |
| `umu-run` | – | ✅ GE-Proton 11-19 |

The files installed by v0.1.0-alpha were also used by hand on the same machine, successfully.

**Not tested, may or may not work:** KDE, GNOME and COSMIC, distributions other than Arch, Wine without the staging patches, other Wine and Proton versions, Lutris, Heroic, Bottles, Steam as a Flatpak or Snap, Steam Deck, gamescope, .NET programs.

**Tried it on your system?** Whether it works or not, please send a [compatibility report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml).

## How it works

<div align="center">
<img src="assets/architecture.svg" alt="A Windows application asks WNFP for a file. Supported requests open the native file picker; all others fall back to the Wine file dialog." width="640">
</div>

<br>

WNFP places a small relay in front of Wine's file dialogs, in memory and for that program only. Requests it fully understands go to your desktop's file picker through XDG Desktop Portal, and your choice is handed back to the application. Anything else falls back to Wine's own dialog.

Learn more in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Known limitations

- **Wine's dialog remains** in a prefix already in use, for programs that customise their dialogs, and for the old folder dialog (`SHBrowseForFolder`).
- **Replacing a file** may be asked twice, on purpose, to protect your files.
- **Windows drives** such as `C:` are not listed in the chooser: the portal has no way to add places.
- **`sudo`** and other setuid programs do not work in what is started with the tool.
- **It is not a sandbox.** The program keeps all the access it had.

Full list, with security and privacy notes: [docs/LIMITATIONS.md](docs/LIMITATIONS.md).

## Troubleshooting

Ask the tool what it does:

```sh
WINE_NATIVE_PICKER_DEBUG=1 wnfp wine application.exe
```

In Steam, use `WINE_NATIVE_PICKER_DEBUG=1 wnfp %command%`, then look in `~/.local/share/Steam/logs/console-linux.txt`.

| Message | What to do |
|---|---|
| `the prefix is not created yet` | First start: close the program and start again |
| `the prefix is about to be updated`<br>`the prefix belongs to another Proton version` | Start once, close, start again |
| `the prefix is already in use` | Close every program of that prefix, wait a few seconds, start again |
| `unknown exports` | This Wine or Proton is not supported yet |
| `bubblewrap is not installed` | Install bubblewrap |
| `bwrap: …` | bubblewrap failed, often because user namespaces are disabled |
| `umu-run without the name or path…` | Set `PROTONPATH` to an installed Proton |
| `no single Wine or Proton in the command` | Not a Wine or Proton command, or a script that hides it |
| `relay active`, but Wine's dialog opens | Look for a `portal-file-chooser: …` line, which gives the reason. If there is none, this kind of dialog is left to Wine |

<details>
<summary><b>Check the portal</b></summary>
<br>

```sh
busctl --user get-property org.freedesktop.portal.Desktop /org/freedesktop/portal/desktop org.freedesktop.portal.FileChooser version
```

Choosing folders needs version 3 or later.

</details>

**The game does not start, or `wnfp: command not found`:** `~/.local/bin` is not in Steam's `PATH`, or the tool was removed while `wnfp` is still in the launch options.

**Still not working?** Open a [bug report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=bug_report.yml), and remove personal information from your logs first.

## Updating & Uninstalling

Close the programs started with the tool first.

| Action | Command |
|---|---|
| Update | `./install.sh` from the new version |
| Go back to the previous version | `~/.local/share/wine-native-picker.previous/install.sh` |
| Uninstall | `~/.local/share/wine-native-picker/uninstall.sh` |

> [!IMPORTANT]
> Before uninstalling, take `wnfp` out of your Steam launch options, or those games will not start. The script lists the ones it finds, but never edits Steam's settings.

## Contributing

Reports from **KDE, GNOME and distributions other than Arch** help the most. Please include:

- the output with `WINE_NATIVE_PICKER_DEBUG=1`, with personal paths removed
- your Wine or Proton version, and how you start the program
- your distribution, desktop and portal backend

Please do not attach Wine or Windows DLLs. For code changes, start with [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## License

[LGPL-2.1-or-later](LICENSE). Copyright © 2026 Camstraps. Third-party material is listed in [NOTICE](NOTICE).

An independent project, not affiliated with or endorsed by the Wine project, CodeWeavers, Valve or any desktop environment.
