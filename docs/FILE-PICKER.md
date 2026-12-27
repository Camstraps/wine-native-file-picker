# Choosing your file picker

WNFP opens the file picker set up in **XDG Desktop Portal**. It follows your system's configuration and never changes it. This page explains how to choose another one.

For the difference between a file picker and a file manager, see [the README](../README.md#choosing-your-file-picker).

> [!IMPORTANT]
> This setting is not specific to WNFP. It also changes the picker of the Linux applications that use the portal, such as Firefox when it is set up to do so.

## Main backends

The part of the portal that shows the picker is called a *backend*.

| Backend | Name to use | Package on Arch Linux | Can also open folders in your file manager |
|---|---|---|:---:|
| GTK | `gtk` | `xdg-desktop-portal-gtk` | Yes |
| KDE | `kde` | `xdg-desktop-portal-kde` | Yes |
| GNOME | `gnome` | `xdg-desktop-portal-gnome` | Yes |
| LXQt | `lxqt` | `xdg-desktop-portal-lxqt` | No |
| COSMIC | `cosmic` | `xdg-desktop-portal-cosmic` | No |
| [Folio](https://github.com/omacom/folio) | `folio` | `folio`, from the Omarchy repository | No |

- The last column tells whether the backend provides `AppChooser`, which the portal needs to open a folder. It does not have to be the backend of your file picker: with Folio's picker, for example, the GTK backend can provide it.
- A backend may not work outside its own desktop. See [what was tested](COMPATIBILITY.md#file-picker-backends).
- For other distributions, see [Dependencies](DEPENDENCIES.md#packages-to-run-it).

## Change the file picker

### 1. Identify your desktop

```sh
echo $XDG_CURRENT_DESKTOP
```

The answer, in lower case, gives the name of your configuration file: `Hyprland` means `hyprland-portals.conf`. If it lists several names separated by colons, they are tried in that order.

### 2. List the installed backends that provide a file picker

```sh
grep -l FileChooser /usr/share/xdg-desktop-portal/portals/*.portal
```

`kde.portal` means that the name to use is `kde`.

### 3. Find the configuration in use

```sh
ls ~/.config/xdg-desktop-portal/ \
   /etc/xdg/xdg-desktop-portal/ \
   /etc/xdg-desktop-portal/ \
   /usr/share/xdg-desktop-portal/
```

These are the usual locations. They can differ if variables such as `XDG_CONFIG_HOME`, `XDG_CONFIG_DIRS` or `XDG_DATA_DIRS` are set. Folders that do not exist are normal. They are searched in the order written in the command, and the first one that holds a file for your desktop takes priority. In each folder, a plain `portals.conf` is used if there is no file named after your desktop.

### 4. Back up, or make your own copy

The examples are for Hyprland; adapt the file name to your desktop.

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

### 5. Change only the file picker

Open the file in `~/.config/xdg-desktop-portal/` with a text editor. Under `[preferred]`, edit the `FileChooser` line, or add it if there is none. Leave every other line as it is. To use KDE's picker on Hyprland:

```ini
[preferred]
default=hyprland;gtk
org.freedesktop.impl.portal.FileChooser=kde;gtk
```

Here, `gtk` is used if the `kde` backend is not installed. Screen sharing and the rest still follow `default`.

### 6. Restart the portal

> [!WARNING]
> This may interrupt screen sharing and recording in progress. Finish them first.

```sh
systemctl --user restart xdg-desktop-portal.service
```

Then open a file in an application. One that was already running may have to be restarted.

## Go back to your initial configuration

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

## Learn more

Official documentation: [portals.conf](https://flatpak.github.io/xdg-desktop-portal/docs/portals.conf.html) and [XDG Desktop Portal](https://flatpak.github.io/xdg-desktop-portal/).

If the picker does not open, see [Check the portal](TROUBLESHOOTING.md#check-the-portal).
