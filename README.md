<div align="center">

<img src="assets/logo.svg" alt="Wine Native File Picker logo" width="150">

# Wine Native File Picker

**Native Linux file dialogs for Wine and Proton**

![Status: alpha](https://img.shields.io/badge/status-alpha-d79921?style=flat-square&labelColor=3c3836)
[![License: LGPL-2.1-or-later](https://img.shields.io/badge/license-LGPL--2.1--or--later-d79921?style=flat-square&labelColor=3c3836)](LICENSE)
![Platform: Linux](https://img.shields.io/badge/platform-Linux-d79921?style=flat-square&labelColor=3c3836)

[![Send a Compatibility Report](https://img.shields.io/badge/Send_a-Compatibility_Report-d79921?style=for-the-badge&labelColor=3c3836)](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml)

[Overview](#overview) ·
[Features](#features) ·
[Installation](#installation) ·
[Usage](#usage) ·
[File picker](#choosing-your-file-picker) ·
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

It is optional and works application by application: only the ones you start with `wnfp` use it. Wine, Proton, Steam and your prefixes are not modified. When a request is not fully understood, the program simply gets Wine's dialog, as if the tool were not there.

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

## Features

- **Open, save, choose a folder:** one or several files, in the classic and the modern Windows dialogs.
- **Context is kept:** title, file filters, starting folder and suggested name reach your chooser.
- **Programs stay responsive** while the chooser is open.
- **Cancel means cancel:** Wine's dialog never pops up afterwards.
- **32-bit and 64-bit** programs, including inside Steam's containers.
- **Nothing permanent:** a temporary mount, private to the application, covers one Wine file while it runs. The files of Wine and Proton never change.

> [!WARNING]
> **Do not use this tool with games protected by an anti-cheat, nor with competitive online games.**
> The program sees a replaced `comdlg32.dll`, which an anti-cheat may treat as tampering. This could lead to a refused start or a **ban**. It has never been tested, and the tool neither detects anti-cheats nor stops you.

## Installation

WNFP installs for the current user only. No root needed.

**To run it, you need:**

- bubblewrap, with unprivileged user namespaces allowed
- Python 3.9 or later, as `/usr/bin/python3`
- xdg-desktop-portal, with a [backend that provides a file chooser](#choosing-your-file-picker)
- a supported Wine or Proton, see [Compatibility](#compatibility)

### Install from a release (recommended)

Nothing to compile. Download the `.tar.gz` and its `.sha256` from the [v0.1.1-alpha release](https://github.com/Camstraps/wine-native-file-picker/releases/tag/v0.1.1-alpha), then, in the download folder:

```sh
sha256sum -c wine-native-file-picker-0.1.1-alpha.tar.gz.sha256
tar -xzf wine-native-file-picker-0.1.1-alpha.tar.gz
cd wine-native-file-picker-0.1.1-alpha
./install.sh
```

If the first command reports a mismatch, stop and download the files again.

### Build from source

**Only to build it, you also need:**

- Git
- mingw-w64 GCC, for x86_64 and i686
- `winebuild`, from Wine

```sh
git clone https://github.com/Camstraps/wine-native-file-picker.git
cd wine-native-file-picker
./build.sh
./install.sh
```

> [!NOTE]
> Both methods put `wnfp` in `~/.local/bin`. If that folder is not in the `PATH` that Steam sees, use the full path instead: `/home/YOU/.local/bin/wnfp`. A terminal that finds `wnfp` does not prove that Steam does, see [Steam does not find wnfp](#steam-does-not-find-wnfp).

## Usage

Installing changes nothing by itself. You turn WNFP on for one application at a time, by putting `wnfp` in front of its command. Remove it, and the application is back to Wine's dialogs.

### Steam — Launch options

```sh
wnfp %command%
```

### Wine

```sh
wnfp wine application.exe
```

### UMU

```sh
PROTONPATH=GE-Proton11-19-x86_64 wnfp umu-run application.exe
```

`PROTONPATH` must be the name or full path of a Proton that is already installed.

### Good to know

`wnfp` is short for `wine-native-picker`; both are the same.

> [!NOTE]
> The first start of a game, and the first one after changing Proton, keeps Wine's dialogs. Close it and start again.

To turn WNFP off for one start, add `WINE_NATIVE_PICKER_DISABLE=1`. For example, in Steam:

```sh
WINE_NATIVE_PICKER_DISABLE=1 wnfp %command%
```

## Choosing your file picker

**Folio is not required.** It is simply the file picker shown in the screenshots. WNFP opens the one set up in **XDG Desktop Portal**, which may differ from your default file manager. It follows your system's configuration and never changes it.

| | What it is | Chosen by |
|---|---|---|
| **File manager** | The application you browse your files with | Your default applications |
| **File picker** | The window an application opens to ask for a file | The portal *backend* set for `FileChooser` |

<details>
<summary><b>How to choose another file picker</b></summary>
<br>

> [!IMPORTANT]
> This setting is not specific to WNFP. It also changes the picker of the Linux applications that use the portal, such as Firefox when it is set up to do so.

**Main backends**

| Backend | Name to use | Package on Arch Linux |
|---|---|---|
| GTK | `gtk` | `xdg-desktop-portal-gtk` |
| KDE | `kde` | `xdg-desktop-portal-kde` |
| GNOME | `gnome` | `xdg-desktop-portal-gnome` |
| LXQt | `lxqt` | `xdg-desktop-portal-lxqt` |
| COSMIC | `cosmic` | `xdg-desktop-portal-cosmic` |
| [Folio](https://github.com/omacom/folio) | `folio` | `folio`, from the Omarchy repository |

A backend may not work outside its own desktop. See [what was tested](#file-picker-backends).

**1. Identify your desktop**

```sh
echo $XDG_CURRENT_DESKTOP
```

The answer, in lower case, gives the name of your configuration file: `Hyprland` means `hyprland-portals.conf`. If it lists several names separated by colons, they are tried in that order.

**2. List the installed backends that provide a file picker**

```sh
grep -l FileChooser /usr/share/xdg-desktop-portal/portals/*.portal
```

`kde.portal` means that the name to use is `kde`.

**3. Find the configuration in use**

```sh
ls ~/.config/xdg-desktop-portal/ \
   /etc/xdg/xdg-desktop-portal/ \
   /etc/xdg-desktop-portal/ \
   /usr/share/xdg-desktop-portal/
```

These are the usual locations. They can differ if variables such as `XDG_CONFIG_HOME`, `XDG_CONFIG_DIRS` or `XDG_DATA_DIRS` are set. Folders that do not exist are normal. They are searched in the order written in the command, and the first one that holds a file for your desktop takes priority. In each folder, a plain `portals.conf` is used if there is no file named after your desktop.

**4. Back up, or make your own copy.** Example for Hyprland; adapt the file name to your desktop.

If the file is already in `~/.config`, back it up:

```sh
cd ~/.config/xdg-desktop-portal
cp hyprland-portals.conf hyprland-portals.conf.backup
```

Otherwise, copy **the file actually in use**, found in step 3, and leave the original alone. It may be in `/etc` rather than `/usr/share`, and copying the right one keeps its custom settings. Replace the first path with yours:

```sh
mkdir -p ~/.config/xdg-desktop-portal
cp /usr/share/xdg-desktop-portal/hyprland-portals.conf ~/.config/xdg-desktop-portal/
```

**5. Change only the file picker.** Open the file in `~/.config/xdg-desktop-portal/` with a text editor. Under `[preferred]`, edit the `FileChooser` line, or add it if there is none. Leave every other line as it is. To use KDE's picker on Hyprland:

```ini
[preferred]
default=hyprland;gtk
org.freedesktop.impl.portal.FileChooser=kde;gtk
```

Here, `gtk` is used if the `kde` backend is not installed. Screen sharing and the rest still follow `default`.

**6. Restart the portal**

> [!WARNING]
> This may interrupt screen sharing and recording in progress. Finish them first.

```sh
systemctl --user restart xdg-desktop-portal.service
```

Then open a file in an application. One that was already running may have to be restarted.

**Go back to your initial configuration**

If you made a backup:

```sh
cd ~/.config/xdg-desktop-portal
mv hyprland-portals.conf.backup hyprland-portals.conf
```

If you made a copy of a system file, remove that copy instead:

```sh
rm ~/.config/xdg-desktop-portal/hyprland-portals.conf
```

Then restart the portal as in step 6.

Official documentation: [portals.conf](https://flatpak.github.io/xdg-desktop-portal/docs/portals.conf.html) and [XDG Desktop Portal](https://flatpak.github.io/xdg-desktop-portal/).

</details>

## Compatibility

This is alpha software, so the three kinds of evidence are kept apart:

- **Community reports:** sent by users about their own systems, and not reproduced by the project. They have [their own section](#community-reports) and are not counted in the other tables.
- **Used by hand:** the project's author used it on a real desktop.
- **Automated tests:** run on one Arch Linux machine. For each Wine and Proton version, 9,300 checks against a *simulated* portal, without a real file chooser.

### Community reports

| Desktop | Distribution | Wine / Proton | Community reports |
|---|---|---|---|
| KDE Plasma 6.8.4, Wayland | Arch Linux | Proton-CachyOS 11.0-20261204<br>Wine 11.23 (Staging) | 2 positive, 0 partial, 0 negative ([#1](https://github.com/Camstraps/wine-native-file-picker/issues/1), [#2](https://github.com/Camstraps/wine-native-file-picker/issues/2)) |

- **Positive:** everything the reporter tried worked. **Partial:** some of it did. **Negative:** none of it did.
- A report covers only what its author tried, with one Wine or Proton version. **A positive report does not mean that every feature works:** no report has tested choosing a folder yet, for example.

**[View detailed compatibility results](docs/COMPATIBILITY.md)**

### Wine and Proton

These are the project's own tests.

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

### File picker backends

A backend is only the part that shows the picker. **None of these results covers a complete KDE, LXQt or COSMIC desktop.** For KDE Plasma, see the [community reports](#community-reports).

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
4. With Wine 11.23 (Staging) and a test application, which logs the paths it receives. It writes no file, so "save" means that it got the right path.
5. **KDE:** its backend asks the desktop's document service before it accepts a starting folder. That service cannot run in the test environment, so a minimal stand-in answered in its place.
6. **COSMIC:** the picker ignored a request from the window manager to close it, and the application kept waiting. Its Cancel button and the Escape key work. Seen on Sway; not checked on Hyprland.

Detailed results and dates: [docs/COMPATIBILITY.md](docs/COMPATIBILITY.md#project-tests).

### Desktop environments

The project's own use, on complete desktops. For the others, see the [community reports](#community-reports).

| Desktop | Used by hand |
|---|:---:|
| Hyprland, with Omarchy on Arch Linux | ✅ |
| KDE Plasma, GNOME, LXQt, COSMIC | Not tested by the project |

### Ways to start

| Method | Used by hand | Automated tests |
|---|:---:|:---:|
| `wine` | ✅ | ✅ |
| Steam, native package | ✅ | Containers only (Steam Linux Runtime 4, sniper) |
| `umu-run` | – | ✅ GE-Proton 11-19 |

**Not tested by anyone yet, may or may not work:** complete GNOME, LXQt and COSMIC desktops, KDE Plasma on X11, choosing a folder on a complete KDE Plasma desktop, distributions other than Arch, Wine without the staging patches, other Wine and Proton versions, Lutris, Heroic, Bottles, Steam as a Flatpak or Snap, Steam Deck, gamescope, .NET programs.

**Tried it on your system?** Whether it works or not, please send a [compatibility report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml).

## How it works

<div align="center">
<img src="assets/architecture.svg" alt="A Windows application asks WNFP for a file. Supported requests open the native file picker; all others fall back to the Wine file dialog." width="640">
</div>

<br>

WNFP starts the application with a temporary, private mount: a small relay covers Wine's `comdlg32.dll`, for that application and what it starts. Other programs do not see it, nothing is permanently changed in Wine or Proton, and the mount disappears once the application is closed.

Requests the relay fully understands go to your desktop's file picker through XDG Desktop Portal, and your choice is handed back to the application. Anything else falls back to Wine's own dialog.

Learn more in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Known limitations

- **Wine's dialog remains** in a prefix already in use, for programs that customise their dialogs, and for the old folder dialog (`SHBrowseForFolder`).
- **Replacing a file** may be asked twice, on purpose, to protect your files.
- **Windows drives** such as `C:` are not among the picker's shortcuts, but you can [browse to them](#finding-the-c-drive).
- **`sudo`** and other setuid programs do not work in what is started with the tool.
- **It is not a sandbox.** The program keeps all the access it had.

Full list, with security and privacy notes: [docs/LIMITATIONS.md](docs/LIMITATIONS.md).

### Finding the C: drive

`C:` is an ordinary folder inside the prefix. Typical locations:

| Started with | `C:` is in |
|---|---|
| Wine | `~/.wine/drive_c/` |
| Steam Proton | `<SteamLibrary>/steamapps/compatdata/<AppID>/pfx/drive_c/` |

These paths depend on your setup, for example on `WINEPREFIX` or on where your Steam library is. Folders whose name starts with a dot, such as `.wine`, are hidden: show hidden files in the picker to see them.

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

### Steam does not find wnfp

The game does not start, or the log says `wnfp: command not found`. Either the tool was removed while `wnfp` is still in the launch options, or `~/.local/bin` is not in Steam's `PATH`.

**The simple fix** does not depend on `PATH`. Write the full path in the launch options, with your user name:

```sh
/home/YOU/.local/bin/wnfp %command%
```

**To use the short name**, `~/.local/bin` must be in the `PATH` of your whole session. Setting it in `.bashrc` is often not enough: terminals read that file, but the desktop, and so Steam, may not.

Start Steam from your desktop, then see what it finds:

```sh
~/.local/share/wine-native-picker/install.sh --check-path
```

On two kinds of session, the script can add a small file of its own that makes the correction. It shows the file, then asks. Nothing is written without your "y", and your own files are never edited:

```sh
~/.local/share/wine-native-picker/install.sh --fix-path
```

| Session | File that `--fix-path` proposes to create |
|---|---|
| KDE Plasma 6, Wayland | `~/.config/plasma-workspace/env/wnfp.sh` |
| Sway started by SDDM 0.20 or 0.21, with fish as login shell | `~/.config/fish/conf.d/wnfp.fish` |
| Any other, such as GNOME, Hyprland, or Sway with bash or zsh | None: use the full path |

**Log out and in again**, start Steam, then run `--check-path` once more. Keep the full path until it says that Steam finds `wnfp`: the correction was tested in an isolated environment, not through a complete login ([details](docs/COMPATIBILITY.md#automated-finding-wnfp-by-its-name)).

To undo it, run `install.sh --undo-path`, or delete that file.

<details>
<summary><b>Do it yourself, on another session</b></summary>

Add this line to the file your login shell reads, then log out and in again:

```sh
export PATH="$PATH:$HOME/.local/bin"
```

| Login shell | File |
|---|---|
| bash | The first of `~/.bash_profile`, `~/.bash_login` and `~/.profile` that exists. If there is none, `~/.profile` |
| zsh | `~/.zprofile` |

With fish, run this once instead: `fish_add_path --universal --append ~/.local/bin`

If Steam still does not find it, keep the full path: some login managers do not read these files.

</details>

**Still not working?** Open a [bug report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=bug_report.yml), and remove personal information from your logs first.

## Updating & Uninstalling

Close the programs started with the tool first.

| Action | Command |
|---|---|
| Update | `./install.sh` from the new version |
| Go back to the previous version | `~/.local/share/wine-native-picker.previous/install.sh` |
| Uninstall | `~/.local/share/wine-native-picker/uninstall.sh`. It asks whether to remove the file of `--fix-path` too |

> [!IMPORTANT]
> Before uninstalling, take `wnfp` out of your Steam launch options, or those games will not start. The script lists the ones it finds, but never edits Steam's settings.

## Contributing

**Your report helps, even when everything works.** Two short forms guide you:

<div align="center">

[![Send a Compatibility Report](https://img.shields.io/badge/Send_a-Compatibility_Report-d79921?style=for-the-badge&labelColor=3c3836)](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml)
[![Open a Bug Report](https://img.shields.io/badge/Open_a-Bug_Report-d79921?style=for-the-badge&labelColor=3c3836)](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=bug_report.yml)

</div>

- **Compatibility Report:** you tried an application, a desktop or a launcher. Complete **GNOME, LXQt and COSMIC** desktops, **choosing a folder on KDE Plasma** and **distributions other than Arch** help the most.
- **Bug Report:** something does not work as expected. Add the output with `WINE_NATIVE_PICKER_DEBUG=1`, with personal information removed.

Please do not attach Wine or Windows DLLs. For code changes, start with [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## AI-assisted development

I developed this project with the help of Claude (AI).
I direct its development, perform compatibility testing,
and take responsibility for the published releases.

## License

[LGPL-2.1-or-later](LICENSE). Copyright © 2026 Camstraps. Third-party material is listed in [NOTICE](NOTICE).

An independent project, not affiliated with or endorsed by the Wine project, CodeWeavers, Valve or any desktop environment.
