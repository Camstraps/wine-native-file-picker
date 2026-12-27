<div align="center">

<img src="assets/logo.svg" alt="Wine Native File Picker logo" width="150">

# Wine Native File Picker

**Native Linux file dialogs and file manager integration for Wine and Proton**

<p>
<img src="assets/badges/version.svg" alt="Version: v0.2.0-beta" height="24">
<img src="assets/badges/status.svg" alt="Status: beta" height="24">
<img src="assets/badges/platform.svg" alt="Platform: Linux" height="24">
<a href="LICENSE"><img src="assets/badges/license.svg" alt="License: LGPL-2.1-or-later" height="24"></a>
</p>

<a href="https://github.com/Camstraps/wine-native-file-picker/releases"><img src="assets/badges/download.svg" alt="Download" width="230"></a>
<a href="https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml"><img src="assets/badges/report.svg" alt="Send a compatibility report" width="230"></a>

**Help improve WNFP!**

Tried WNFP on your system? Please share your experience, even if everything works. Every compatibility report helps.

[Overview](#overview) ·
[Features](#features) ·
[Installation](#installation) ·
[Usage](#usage) ·
[File picker](#choosing-your-file-picker) ·
[Compatibility](#compatibility) ·
[How it works](#how-it-works)
<br>
[Limitations](#known-limitations) ·
[Troubleshooting](#troubleshooting) ·
[Update & uninstall](#updating--uninstalling) ·
[Contributing](#contributing) ·
[License](#license)

</div>

## Overview

Windows programs started with Wine or Proton normally show Wine's own windows when they ask for a file or show a folder. With Wine Native File Picker (WNFP), they use your desktop instead:

- **File dialogs:** open, save and choose a folder in your desktop's own file picker.
- **Folders:** "Open in Explorer" opens your default Linux file manager.

Put `wnfp` in front of the command of an application:

```bash
wnfp wine application.exe
```

Or, in the launch options of a Steam game:

```bash
wnfp %command%
```

Both features are on by default, only for the applications you start this way. WNFP goes through [XDG Desktop Portal](https://flatpak.github.io/xdg-desktop-portal/), so it follows the settings of your desktop.

**File dialogs**

<div align="center">
<table>
  <tr>
    <th align="center">Before: Wine</th>
    <th align="center">After: native file picker</th>
  </tr>
  <tr>
    <td align="center" valign="middle"><img src="assets/before.png" alt="Wine's file dialog showing a Documents folder" width="290"></td>
    <td align="center" valign="middle"><img src="assets/after.png" alt="The Folio file picker showing the same folder, with a file selected and previewed" width="452"></td>
  </tr>
</table>
<sub>Same program, same folder, same scale. Shown here: Folio with a Gruvbox theme. Yours will look like your own desktop.</sub>
</div>

<details>
<summary><strong>See the five file pickers: Folio, GTK, KDE, LXQt and COSMIC</strong></summary>

<br>

<div align="center">
<table>
  <tr>
    <td align="center"><strong>Folio</strong><br><img src="assets/pickers/folio.png" alt="The Folio file picker showing a Documents folder, with Meeting notes.txt selected" width="376"></td>
    <td align="center"><strong>GTK</strong><br><img src="assets/pickers/gtk.png" alt="The GTK file picker showing a Documents folder, with Meeting notes.txt selected" width="387"></td>
  </tr>
  <tr>
    <td align="center"><strong>KDE</strong><br><img src="assets/pickers/kde.png" alt="The KDE file picker showing a Documents folder, with Meeting notes.txt selected" width="387"></td>
    <td align="center"><strong>LXQt</strong><br><img src="assets/pickers/lxqt.png" alt="The LXQt file picker showing a Documents folder, with Meeting notes.txt selected" width="387"></td>
  </tr>
  <tr>
    <td align="center" colspan="2"><strong>COSMIC</strong><br><img src="assets/pickers/cosmic.png" alt="The COSMIC file picker showing a Documents folder, with Meeting notes.txt selected" width="440"></td>
  </tr>
</table>
<sub>Same Windows program, same folder, same scale. These are the pickers alone, not complete desktops.<br>Folio: Gruvbox colors. GTK: Adwaita dark. KDE: Breeze Dark. LXQt: Graphite. COSMIC: default look.</sub>
</div>

</details>

**Folders**

<div align="center">
<table>
  <tr>
    <th align="center">Before: Wine's Explorer</th>
    <th align="center">After: native file manager</th>
  </tr>
  <tr>
    <td align="center" valign="middle"><img src="assets/folder-before.png" alt="Wine's Explorer showing the folder of Mod Organizer 2" width="380"></td>
    <td align="center" valign="middle"><img src="assets/folder-after.png" alt="The Folio file manager showing the same folder, with a file selected and previewed" width="380"></td>
  </tr>
</table>
<sub>The same folder, opened from Mod Organizer 2, at the same scale. Shown here: Folio. Yours will be your default file manager.</sub>
</div>

## Features

- **Native file dialogs:** open one or several files, save, and choose a folder, in the classic and the modern Windows dialogs.
- **Native file manager integration:** folders open in your default Linux file manager.
- **Preserved dialog context:** title, file filters, starting folder and suggested name reach your file picker.
- **Wine and Proton, 32-bit and 64-bit,** including inside Steam's containers.
- **Per-application activation:** other programs are not affected.
- **Temporary integration:** the files of Wine and Proton never change.
- **Automatic fallback:** a request that WNFP does not support gets Wine's own window.
- **Cancel means cancel:** Wine's dialog does not open afterwards.
- **Responsive programs:** they keep running while the file picker is open.

> [!WARNING]
> **Do not use WNFP with games protected by an anti-cheat, nor with competitive online games.**
> The game sees a replaced `comdlg32.dll` and a changed `explorer.exe`. An anti-cheat may treat this as tampering, which could lead to a refused start or a **ban**. This has never been tested.
>
> If WNFP finds traces of a known anti-cheat in the game's folder, it stays out and the game starts normally. **This is a precaution, not a guarantee.** It only knows some anti-cheats, and others, such as VAC, may leave no trace there. If WNFP does not refuse a game, that does not mean the game is safe to use with it.

## Installation

WNFP installs for the current user only, without root. `install.sh` never installs packages.

### What you need to run it

| Need | Version |
|---|---|
| [Bubblewrap](https://github.com/containers/bubblewrap) | With Proton, 0.11 or later, not setuid |
| Python, as `/usr/bin/python3` | 3.9 or later |
| XDG Desktop Portal, with a backend for your desktop | FileChooser version 3 or later, to choose folders |
| Wine or Proton | A [supported version](docs/COMPATIBILITY.md#wine-and-proton) |

**What is Bubblewrap for?** It gives one application its own temporary view of a few files. WNFP uses it to place its files over Wine's, for that application only. Nothing changes in your Wine or Proton installation, and the mounts disappear when the application closes. WNFP is **not a security sandbox**: the application keeps all the access it had.

Check your versions:

```sh
bwrap --version
/usr/bin/python3 --version
```

Install what is missing. **Only Arch Linux was tested by the project.** The other package names come from the package databases of each distribution.

<details>
<summary><b>Arch Linux, CachyOS, Omarchy</b></summary>

```sh
sudo pacman -S --needed python bubblewrap xdg-desktop-portal
```

</details>

<details>
<summary><b>Debian, Ubuntu, Linux Mint</b> (not tested)</summary>

```sh
sudo apt install python3 bubblewrap xdg-desktop-portal
```

- **Ubuntu 26.04 and later:** Proton is expected to keep Wine's windows, because Ubuntu restricts user namespaces.
- **Ubuntu 24.04, Linux Mint 22:** WNFP is expected to stay out, for the same reason. Bubblewrap is also too old for some features.
- **Debian 12:** install the security updates, or Bubblewrap is too old for some features.

[Details for Ubuntu](docs/DEPENDENCIES.md#ubuntu-2404-and-later)

</details>

<details>
<summary><b>Fedora</b> (not tested)</summary>

```sh
sudo dnf install python3 bubblewrap xdg-desktop-portal
```

</details>

<details>
<summary><b>openSUSE</b> (not tested)</summary>

```sh
sudo zypper install python3 bubblewrap xdg-desktop-portal
```

</details>

**Good to know**

- **Portal backend:** most desktops already have one. If yours has none, install [the one made for it](docs/DEPENDENCIES.md#portal-backend).
- **Folders in your file manager** need a backend that provides `AppChooser`. GTK, KDE and GNOME do; LXQt, COSMIC and Folio do not, but another installed backend can. Without it, folders open in Wine's Explorer and the file picker still works.
- **User namespaces** must be allowed for normal users. Otherwise, WNFP stays out.
- **An older or setuid Bubblewrap:** with Proton, folders stay with Wine's Explorer. With a Proton that copies its DLLs into the prefix, such as GE-Proton 10, Wine's file dialogs remain too.

[Dependencies](docs/DEPENDENCIES.md) has the versions of each distribution and commands to check your whole system.

### Install from a release (recommended)

Nothing to compile. Download the `.tar.gz` and its `.sha256` from the [v0.2.0-beta release](https://github.com/Camstraps/wine-native-file-picker/releases/tag/v0.2.0-beta), then, in the download folder:

```sh
sha256sum -c wine-native-file-picker-0.2.0-beta.tar.gz.sha256
tar -xzf wine-native-file-picker-0.2.0-beta.tar.gz
cd wine-native-file-picker-0.2.0-beta
./install.sh
```

If the first command reports a mismatch, stop and download the files again.

### Build from source

**Only to build it,** you also need Git, mingw-w64 GCC for x86_64 and i686, and `winebuild` from Wine. See [the packages](docs/DEPENDENCIES.md#packages-to-build-it).

```sh
git clone https://github.com/Camstraps/wine-native-file-picker.git
cd wine-native-file-picker
./build.sh
./install.sh
```

> [!NOTE]
> Both methods put `wnfp` in `~/.local/bin`. If Steam does not find it, use the full path: see [Steam does not find wnfp](#steam-does-not-find-wnfp).

## Usage

Installing changes nothing by itself. You turn WNFP on for one application at a time, by putting `wnfp` in front of its command. Remove it, and the application is back to Wine's windows.

**Steam and Proton,** in *Properties > Launch Options* of the game:

```sh
wnfp %command%
```

**Wine:**

```sh
wnfp wine application.exe
```

**UMU:**

```sh
PROTONPATH=GE-Proton11-19-x86_64 wnfp umu-run application.exe
```

`PROTONPATH` must be the name or full path of a Proton that is already installed.

`wnfp` is short for `wine-native-picker`; both are the same.

> [!NOTE]
> **Start twice the first time.** While a prefix is created, or updated after changing Proton, WNFP stays out. Close the application and start it again.

### Settings

Add a setting in front of `wnfp`. It lasts as long as you leave it there.

| Setting | Effect |
|---|---|
| `WINE_NATIVE_PICKER_FOLDERS=0` | Folders open in Wine's Explorer. The file picker stays native |
| `WINE_NATIVE_PICKER_DISABLE=1` | Turns WNFP off completely |
| `WINE_NATIVE_PICKER_DEBUG=1` | Tells what WNFP does, see [Troubleshooting](#troubleshooting) |

For example, in Steam:

```sh
WINE_NATIVE_PICKER_FOLDERS=0 wnfp %command%
```

## Choosing your file picker

Two different settings of your desktop decide what opens:

| | What it is | Chosen by |
|---|---|---|
| **File picker** | The window an application opens to ask for a file | XDG Desktop Portal |
| **File manager** | The application you browse your files with | Your default applications |

They can be two different programs. **Folio is not required:** it is simply the one shown in the screenshots.

To see which file manager opens your folders:

```bash
xdg-mime query default inode/directory
```

To use another file picker, follow **[Choosing your file picker](docs/FILE-PICKER.md)**. WNFP never changes this setting itself.

## Compatibility

Results come from different sources, so they are kept apart. Each one covers only what was tried, with the versions named. The full tables are in the [compatibility register](docs/COMPATIBILITY.md).

### Tests by hand

By the project's author, on Arch Linux with Omarchy, Hyprland and Folio, **with development versions of this beta**:

| Application | Environment | What worked |
|---|---|---|
| Mod Organizer 2.5.2 | Wine 11.23 (Staging) | Installing a mod from an archive chosen in the picker. *Open in Explorer* opened the right folder in Folio |
| Wallpaper Engine 2.9.74 | Steam, Proton Experimental 11.0-100 | Importing JPG and PNG images. The right Workshop folder opened in Folio |

With both, folders could be turned off alone. Not tried this way: a real game with this beta, or saving and choosing a folder in a program started from Steam.

### Automated tests

On one Arch Linux machine, without a complete desktop:

- **24 Proton builds and Wine 11.23 (Staging)** passed the 9,300 checks of the file dialogs, against a *simulated* portal. They are 21 versions of Proton 10 and 11, GE-Proton 10 and 11, Proton-CachyOS 11 and UMU-Proton 10, three of them tested twice, with another vkd3d. UMU-Proton 9 is not supported.
- **Five real file pickers** passed with Wine 11.23: Folio, GTK, KDE, LXQt and COSMIC. One exception: COSMIC's picker ignored a request to close its window.
- **Three real file managers** opened the right folder with Wine 11.23: Folio, Thunar and Dolphin.

### Community reports

Thank you to the first contributors! These reports are about v0.1.0-alpha, on Arch Linux with KDE Plasma 6.8.4 (Wayland).

| Contributor | Tested with | Result | Report |
|---|---|---|---|
| [Silver-3](https://github.com/Silver-3) | Wallpaper Engine, Steam, Proton-CachyOS 11.0-20261204 | ✅ Opening one and several files, cancelling. Steam needed the [full path](#steam-does-not-find-wnfp) of `wnfp` | [#1](https://github.com/Camstraps/wine-native-file-picker/issues/1) |
| [Silver-3](https://github.com/Silver-3) | `write`, Wine 11.23 (Staging) | ✅ Opening, saving, cancelling | [#2](https://github.com/Camstraps/wine-native-file-picker/issues/2) |

### Independent test

Christoph Langner tested WNFP for [Linux und Ich](https://linuxundich.de/en/wine-proton-native-file-dialogs/) (27 December 2026), with Notepad++ and WordPad, on Arch Linux with Wine 11.23. The article is about **v0.1.0-alpha**, not about this beta.

- **GNOME and KDE Plasma:** opening one and two files, choosing a folder, overwriting and cancelling all used the desktop's dialog, and the program received the right result.
- **Problem on KDE Plasma:** after opening a file, programs stopped accepting keyboard input until he switched to another window and back.
- **Also noted:** overwriting is asked twice, and Notepad++ keeps Wine's dialog for *Save As*.

The project has not reproduced the keyboard problem, and does not know whether this beta has it. [Details](docs/COMPATIBILITY.md#independent-tests)

### Not tested yet

Distributions other than Arch Linux, complete LXQt and COSMIC desktops, Lutris, Heroic, Bottles, Steam as a Flatpak or Snap, and the Steam Deck. [Full list](docs/COMPATIBILITY.md#not-tested-yet)

<div align="center">

**Tried it on your system? Your report helps, even when everything works.**

<a href="https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml"><img src="assets/badges/report.svg" alt="Send a compatibility report" width="230"></a>

</div>

## How it works

<div align="center">
<img src="assets/architecture.svg" alt="WNFP starts a Windows application with private mounts. comdlg32.dll, the WNFP relay, sends supported file dialogs through XDG Desktop Portal to the native file picker. explorer.exe, adapted to load the relay, sends folders to the default file manager. Anything else goes to Wine's file dialog or to Wine's Explorer." width="760">
</div>

<br>

WNFP starts the application with temporary, private mounts that cover two files of Wine:

- **`comdlg32.dll`,** which shows the file dialogs, is covered by a small relay. It sends the requests it fully understands to your file picker, and hands your choice back to the application.
- **`explorer.exe`,** which programs start to show a folder, is covered by a copy of Wine's own, adapted in memory to load the same relay. The relay hands the folder to your file manager.

Both go through XDG Desktop Portal. Anything else goes on to Wine's own dialog or Explorer. Other programs do not see these mounts, and they disappear when the application closes.

Learn more in [Architecture](docs/ARCHITECTURE.md).

## Known limitations

- **Anti-cheats:** do not use WNFP with protected or competitive online games. Its detection is only a precaution.
- **Some dialogs stay with Wine:** those a program customises, such as *Save As* in Notepad++, the old folder dialog (`SHBrowseForFolder`), and all dialogs in a prefix that was already in use.
- **Showing a file** opens its folder, but does not select the file.
- **Wine's Explorer remains** for files, virtual folders such as *My Computer*, and network paths.
- **Windows drives** such as `C:` are not among the picker's shortcuts, but you can [browse to them](docs/LIMITATIONS.md#finding-the-c-drive).
- **Replacing a file** may be asked twice, on purpose, to protect your files.
- **KDE Plasma:** a loss of keyboard input after opening a file was [reported with v0.1.0-alpha](docs/COMPATIBILITY.md#independent-tests). It has not been reproduced or corrected.
- **Distributions other than Arch Linux** are not tested. Ubuntu's restrictions are expected to [keep WNFP out](docs/DEPENDENCIES.md#ubuntu-2404-and-later) in some cases.
- **Prefixes:** WNFP writes nothing permanent in them, except to put Wine's own file back where one of its files was left. In rare cases, that [repair can be blocked](docs/LIMITATIONS.md#repair-of-a-prefix); the program still starts.
- **`sudo`** and other setuid programs do not work in what WNFP starts.

Full list, with security and privacy notes: [Limitations and risks](docs/LIMITATIONS.md).

## Troubleshooting

See what WNFP does:

```sh
WINE_NATIVE_PICKER_DEBUG=1 wnfp wine application.exe
```

In Steam, use these launch options, then look in `~/.local/share/Steam/logs/console-linux.txt`:

```sh
WINE_NATIVE_PICKER_DEBUG=1 wnfp %command%
```

| Problem or message | What to do |
|---|---|
| Wine's dialog on the first start, or after changing Proton | Close the application and start it again |
| `the prefix is already in use` | Close every program of that prefix, wait a few seconds, start again |
| `relay not used: bwrap: …` | Bubblewrap failed: [check your system](docs/DEPENDENCIES.md#check-your-system) |
| `traces of an anti-cheat: …` | WNFP stays out on purpose. Take `wnfp` out of the launch options of this game |
| `relay active`, but a Wine window opens | Look for a `portal-file-chooser: …` line. If there is none, this request is left to Wine |

**[All messages, portal checks and `PATH` guide](docs/TROUBLESHOOTING.md)**

### Steam does not find wnfp

The game does not start, or the log says `wnfp: command not found`. Write the full path in the launch options, with your user name:

```sh
/home/YOU/.local/bin/wnfp %command%
```

To make the short name work, see [Steam does not find wnfp](docs/TROUBLESHOOTING.md#steam-does-not-find-wnfp).

<div align="center">

**Still not working?** Remove personal information from your logs, then:

<a href="https://github.com/Camstraps/wine-native-file-picker/issues/new?template=bug_report.yml"><img src="assets/badges/bug.svg" alt="Report a bug" width="230"></a>

</div>

## Updating & Uninstalling

Close the programs started with WNFP first.

| Action | Command |
|---|---|
| Update | `./install.sh` from the new version |
| Go back to the previous version | `~/.local/share/wine-native-picker.previous/install.sh` |
| Uninstall | `~/.local/share/wine-native-picker/uninstall.sh`. It asks whether to remove the file of [`--fix-path`](docs/TROUBLESHOOTING.md#use-the-short-name) too |

> [!IMPORTANT]
> Before uninstalling, take `wnfp` out of your Steam launch options, or those games will not start. The script lists the ones it finds, but never edits Steam's settings.

## Contributing

<div align="center">

<a href="https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml"><img src="assets/badges/report.svg" alt="Send a compatibility report" width="230"></a>
<a href="https://github.com/Camstraps/wine-native-file-picker/issues/new?template=bug_report.yml"><img src="assets/badges/bug.svg" alt="Report a bug" width="230"></a>

</div>

### Compatibility reports

**A report that everything works is as useful as a problem.** It is the only way to know about desktops, distributions and applications the project cannot test. These help the most:

- distributions other than Arch Linux;
- complete GNOME, KDE Plasma, LXQt and COSMIC desktops with this beta;
- folders opening in another file manager than Folio.

### Bug reports

Something does not work as expected? Describe the steps, and add the output with `WINE_NATIVE_PICKER_DEBUG=1`.

> [!IMPORTANT]
> Reports are public. Remove personal information from your logs first: user names, `/home/...` paths, file names, account identifiers. Please do not attach Wine or Windows DLLs.

### Code contributions

Start with [Architecture](docs/ARCHITECTURE.md), which explains the design and its rules.

## AI-assisted development

I developed this project with the help of Claude (AI).
I direct its development, perform compatibility testing,
and take responsibility for the published releases.

## License

[LGPL-2.1-or-later](LICENSE). Copyright © 2026 Camstraps. Third-party material is listed in [NOTICE](NOTICE).

An independent project, not affiliated with or endorsed by the Wine project, CodeWeavers, Valve or any desktop environment.
