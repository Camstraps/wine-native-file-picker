# Dependencies

What WNFP needs at run time, and the packages that provide it.

> [!NOTE]
> **Only Arch Linux, with Omarchy, has been tested by the project.** For every other distribution, names and versions come from its package database, read on 27 December 2026. Nothing was installed or run there. If you try one, a [compatibility report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=compatibility.yml) helps, whether it works or not.

`install.sh` never installs packages and never asks for root.

## What it is for

| Need | Used for | Without it |
|---|---|---|
| Python 3.9 or later, as `/usr/bin/python3` | Running the tool. Standard library only | `install.sh` refuses |
| bubblewrap | Laying the relay over Wine's file, for one program | `install.sh` refuses |
| Unprivileged user namespaces | bubblewrap without root | Wine's dialogs and Explorer |
| bubblewrap inside bubblewrap | Proton only | Wine's dialogs and Explorer with Proton |
| bubblewrap 0.11 or later, not setuid, and overlayfs in user namespaces | Protons that copy their DLLs into the prefix: GE-Proton 10 and 11-3, UMU-Proton 10 | Wine's dialogs and Explorer with these Protons |
| The same | Opening folders with the other Protons | Wine's Explorer. The file picker works |
| xdg-desktop-portal, a backend that provides `FileChooser`, a session D-Bus | Your desktop's file picker | Wine's dialogs |
| `FileChooser` version 3 or later | Choosing a folder | Wine's folder dialog |
| A backend that provides `AppChooser`: GTK, KDE or GNOME | Opening folders in your file manager, through the `OpenURI` portal | Wine's Explorer |
| A default application for folders | Same | The portal asks which application to use |
| Wine or Proton | Running the program | Nothing to run |
| coreutils, findutils, grep, sed | `install.sh` and `uninstall.sh` | The scripts fail |

## Check your system

These commands only read. The first four concern the tool itself, the others the portal:

```sh
bwrap --version
/usr/bin/python3 --version
bwrap --dev-bind / / true && echo "user namespaces: OK"
bwrap --dev-bind / / bwrap --dev-bind / / true && echo "bubblewrap inside bubblewrap: OK"
for i in FileChooser OpenURI; do
  printf '%s: ' "$i"
  busctl --user get-property org.freedesktop.portal.Desktop \
    /org/freedesktop/portal/desktop "org.freedesktop.portal.$i" version
done
xdg-mime query default inode/directory
```

`busctl` comes with systemd, `xdg-mime` with xdg-utils. WNFP itself uses neither.

## Packages to run it

Wine and Proton are not included, and neither is a portal backend, because the right one depends on [your desktop](#portal-backend).

**Arch Linux and derivatives**

```sh
sudo pacman -S --needed python bubblewrap xdg-desktop-portal
```

**Debian, Ubuntu, Linux Mint** – not tested, see [Ubuntu](#ubuntu-2404-and-later) below

```sh
sudo apt install python3 bubblewrap xdg-desktop-portal
```

**Fedora** – not tested

```sh
sudo dnf install python3 bubblewrap xdg-desktop-portal
```

**openSUSE** – not tested

```sh
sudo zypper install python3 bubblewrap xdg-desktop-portal
```

### Portal backend

Most desktops already have the right one. See which ones are installed, and provide a file picker:

```sh
grep -l FileChooser /usr/share/xdg-desktop-portal/portals/*.portal
```

If there is none, install the one of your desktop, and no other: a second backend can change which picker your Linux applications open.

| Desktop | Package |
|---|---|
| GNOME | `xdg-desktop-portal-gnome` |
| KDE Plasma | `xdg-desktop-portal-kde`. On openSUSE, `xdg-desktop-portal-kde6` |
| Others, such as Hyprland, Sway or Xfce | `xdg-desktop-portal-gtk` is a common choice |

To choose between several backends, see [Choosing your file picker](FILE-PICKER.md).

## Versions

| Distribution | bubblewrap | Python | Protons that copy their DLLs |
|---|---|---|---|
| Arch Linux | 0.13.1 | 3.14 | ✅ Tested |
| Debian 13 | 0.12.0 | 3.13 | New enough, not tested |
| Debian 12 | 0.12.0 with security updates, else 0.8.0 | 3.11 | Only with the updates, not tested |
| Ubuntu 26.10 | 0.12.0 | 3.14 | See below |
| Ubuntu 26.04 LTS | 0.11.1 | 3.14 | See below |
| Ubuntu 24.04 LTS | 0.9.0 | 3.12 | bubblewrap is too old |
| Ubuntu 22.04 LTS | 0.6.1 | 3.10 | bubblewrap is too old |
| Fedora 45, 44 | 0.13.1, 0.12.0 | 3.15, 3.14 | New enough, not tested |
| openSUSE Tumbleweed | 0.13.1 | 3.13 | New enough, not tested |
| openSUSE Leap 16.1, 16.0 | 0.11.2, 0.11.0 | 3.13 | New enough, not tested |
| NixOS 26.11 | 0.13.1 | 3.14, not as `/usr/bin/python3` | **Not supported:** `install.sh` stops |

Linux Mint 27 is based on Ubuntu 26.04, and Mint 22 on Ubuntu 24.04.

### Ubuntu 24.04 and later

Ubuntu restricts user namespaces with AppArmor. From its packages, and without a test:

- **26.04 and 26.10:** a profile allows bubblewrap, but takes the needed rights away from what it starts. Proton needs a second bubblewrap inside the first, so WNFP is expected to stay out, and Proton to keep Wine's dialogs.
- **24.04:** no profile allows bubblewrap by default. WNFP is expected to stay out.

WNFP tries this before it starts the program. If it fails, the program starts without WNFP. Please do not weaken your system's security for this tool. See [Ubuntu's documentation on AppArmor](https://documentation.ubuntu.com/security/security-features/privilege-restriction/apparmor/).

### SteamOS

Not tested. The system is read-only, and an update may remove packages added with `pacman`, see [Valve's answers](https://partner.steamgames.com/doc/steamdeck/faq).

## Packages to build it

Only to [build from source](../README.md#build-from-source). The release archive needs none of these.

```sh
# Arch Linux. wine-staging ships winebuild too: keep it instead of wine
sudo pacman -S --needed git mingw-w64-gcc wine

# Debian, Ubuntu, Linux Mint: not tested
sudo apt install git gcc-mingw-w64-x86-64 gcc-mingw-w64-i686 wine wine64-tools

# Fedora: not tested
sudo dnf install git mingw64-gcc mingw32-gcc wine-devel

# openSUSE: not tested
sudo zypper install git mingw64-cross-gcc mingw32-cross-gcc wine-devel
```

Whether the older compilers of Debian 12 and Ubuntu 22.04 can build it is not known.
