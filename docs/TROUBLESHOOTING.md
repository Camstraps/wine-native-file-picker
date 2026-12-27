# Troubleshooting

The common problems are in [the README](../README.md#troubleshooting). This page lists every message, how to check the portal, and how to make Steam find `wnfp`.

## See what WNFP does

```sh
WINE_NATIVE_PICKER_DEBUG=1 wnfp wine application.exe
```

In Steam, use `WINE_NATIVE_PICKER_DEBUG=1 wnfp %command%`, then look in `~/.local/share/Steam/logs/console-linux.txt`. To keep only the lines of WNFP:

```sh
grep -a 'wine-native-picker:\|portal-file-chooser:' ~/.local/share/Steam/logs/console-linux.txt | tail -20
```

## Messages

### WNFP stays out

The application starts, with Wine's own dialogs and Explorer.

| Message | What to do |
|---|---|
| `the prefix is not created yet` | First start: close the program and start again |
| `the prefix is about to be updated`<br>`the prefix belongs to another Proton version` | Start once, close, start again |
| `the prefix is already in use` | Close every program of that prefix, wait a few seconds, start again |
| `unknown exports` | This Wine or Proton is not supported yet |
| `bubblewrap is not installed` | Install bubblewrap |
| `relay not used: bwrap: …` | bubblewrap failed. Often, user namespaces are disabled, or bubblewrap is older than 0.11 with a Proton that copies its DLLs into the prefix. See [Dependencies](DEPENDENCIES.md#check-your-system) |
| `traces of an anti-cheat: …` | WNFP stays out on purpose, and says so even without `WINE_NATIVE_PICKER_DEBUG=1`. Do not try to get around it: take `wnfp` out of the launch options of this game |
| `… is too large to look for an anti-cheat` | WNFP stays out, because it could not check. Move the program to a folder of its own |
| `umu-run without the name or path…` | Set `PROTONPATH` to an installed Proton |
| `no single Wine or Proton in the command` | Not a Wine or Proton command, or a script that hides it |

### Only a part works

| Message | What to do |
|---|---|
| `folders left to Wine: …` | Only folders are affected: the file picker works. The rest of the line gives the reason |
| `Proton's template not covered: …` | Usually bubblewrap older than 0.11. The file picker works, folders open in Wine's Explorer |
| `… of the prefix not repaired: …` | See [Repair of a prefix](LIMITATIONS.md#repair-of-a-prefix). If the line ends with `.wnfp-new is in the way`, see the known defect described there |

### The relay is active, but something else opens

| What you see | What to do |
|---|---|
| `relay active`, but Wine's dialog opens | Look for a `portal-file-chooser: …` line, which gives the reason. If there is none, this kind of dialog is left to Wine |
| `relay active`, but a folder opens in Wine's Explorer | Look for `portal-file-chooser: …` too. An error with `OpenURI` usually means that no backend provides `AppChooser`, see [Choosing your file picker](FILE-PICKER.md#main-backends) |
| `relay active`, but no window opens for a folder | Your file manager probably failed to start, and the portal does not report it. Start it by hand to check, or use `WINE_NATIVE_PICKER_FOLDERS=0` |

## Check the portal

Both commands must answer with a version, not an error.

The file picker. Choosing folders needs version 3 or later:

```sh
busctl --user get-property org.freedesktop.portal.Desktop /org/freedesktop/portal/desktop org.freedesktop.portal.FileChooser version
```

Opening folders in the file manager:

```sh
busctl --user get-property org.freedesktop.portal.Desktop /org/freedesktop/portal/desktop org.freedesktop.portal.OpenURI version
```

To see which file manager opens folders:

```sh
xdg-mime query default inode/directory
```

To check bubblewrap and Python too, see [Check your system](DEPENDENCIES.md#check-your-system).

## Steam does not find wnfp

The game does not start, or the log says `wnfp: command not found`. Either the tool was removed while `wnfp` is still in the launch options, or `~/.local/bin` is not in Steam's `PATH`. A terminal that finds `wnfp` does not prove that Steam does.

### The simple fix

It does not depend on `PATH`. Write the full path in the launch options, with your user name:

```sh
/home/YOU/.local/bin/wnfp %command%
```

### Use the short name

`~/.local/bin` must be in the `PATH` of your whole session. Setting it in `.bashrc` is often not enough: terminals read that file, but the desktop, and so Steam, may not.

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

**Log out and in again**, start Steam, then run `--check-path` once more. Keep the full path until it says that Steam finds `wnfp`: the correction was tested in an isolated environment, not through a complete login ([details](COMPATIBILITY.md#automated-finding-wnfp-by-its-name)).

To undo it, run `~/.local/share/wine-native-picker/install.sh --undo-path`, or delete that file.

### Do it yourself, on another session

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

## Still not working?

Open a [bug report](https://github.com/Camstraps/wine-native-file-picker/issues/new?template=bug_report.yml), and remove personal information from your logs first.
