#!/bin/sh
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
# uninstall.sh [--yes]   Removes what install.sh wrote, and nothing else. The file made by install.sh --fix-path is only
#                        removed if you accept, even with --yes: other programs may use ~/.local/bin by now.
set -eu
main() {
    dest=$HOME/.local/share/wine-native-picker prev=$HOME/.local/share/wine-native-picker.previous bin=$HOME/.local/bin
    for d in "$dest" "$prev"; do
        [ ! -L "$d" ] || stop "$d is a symbolic link, which install.sh never makes: nothing changed"
    done
    # Removing the files would take them away from programs that still run with them.
    # -q: a match counts even if other files, such as root's, cannot be read
    used=$(printf %s "$dest/private/" | sed 's/ /\\040/g')
    if grep -qsF "$used" /proc/[0-9]*/mountinfo 2>/dev/null; then
        stop "a program started with wine-native-picker is still running: close it first, nothing changed"
    fi
    if [ "${1:-}" = --check ]; then  # for install.sh: may both folders be replaced?
        for d in "$dest" "$prev"; do
            [ ! -e "$d" ] || { ours "$d" && [ -z "$(foreign "$d")" ]; } || stop "$d holds files that are not ours: nothing changed"
        done
        exit 0
    fi
    ours "$dest" || stop "$dest is not an installation of wine-native-picker: nothing changed"
    games=$(steam_games || true)
    if [ -n "$games" ]; then
        echo "These Steam games have wine-native-picker or wnfp in their launch options and will NOT START until you remove it there:"
        echo "$games"
        if [ "${1:-}" != --yes ]; then
            [ -t 0 ] || stop "nothing changed (use --yes to remove it anyway)"
            printf 'Remove wine-native-picker now? [y/N] '; read -r answer
            case $answer in y|Y|yes) ;; *) echo "Nothing changed."; exit 0;; esac
        fi
    fi
    path_setup="/usr/bin/python3 -I ./path-setup.py"
    if [ -f "$dest/path-setup.py" ] && (cd "$dest" && $path_setup can-undo) 2>/dev/null; then
        echo "install.sh --fix-path had added ~/.local/bin to your PATH. Keeping that does no harm."
        (cd "$dest" && $path_setup uninstall) || true
    fi
    for link in "$bin/wine-native-picker" "$bin/wnfp"; do
        [ "$(readlink "$link" 2>/dev/null)" != "$dest/bin/wine-native-picker" ] || rm "$link"
    done
    left=
    for d in "$prev" "$dest"; do
        ! ours "$d" || remove "$d"
        [ ! -e "$d" ] || left="$left $d"
    done
    [ -z "$left" ] || stop "removed, but files that are not ours were left in$left"
    echo "wine-native-picker is removed."
}
stop() { echo "uninstall.sh: $*" >&2; exit 1; }
ours() { [ -f "$1/MANIFEST" ]; }
listed() { sed 's/^[^ ]*  //' "$1/MANIFEST"; }
foreign() { (cd "$1" && find . ! -type d ! -path ./MANIFEST) | while IFS= read -r f; do listed "$1" | grep -qxF -e "$f" || echo "$f"; done; }
remove() {  # this script and the list go last, so that an interrupted removal can be run again
    cd "$1"
    listed "$1" | grep -vxF ./uninstall.sh | while IFS= read -r f; do rm -f -- "$f"; done
    rm -f uninstall.sh MANIFEST
    cd "$HOME"
    find "$1" -depth -type d -empty -delete
}
# Reads Steam's settings, never writes them.
steam_games() {
    /usr/bin/python3 -I - "$dest" "$bin" <<'P'
import glob, os, re, sys
own = {"", sys.argv[1] + "/bin/", sys.argv[2] + "/", "~/.local/bin/", "$HOME/.local/bin/"}
# our own folder is taken out first, since it may hold spaces
uses = lambda s: any(m in own for m in re.findall(r'(?:^|[\s"\'])([^\s"\']*)(?:wine-native-picker|wnfp)(?=[\s"\'\\]|$)', s.replace(sys.argv[2] + "/", "")))
home, found = os.path.expanduser("~"), set()
roots = {os.path.realpath(home + r) for r in ("/.local/share/Steam", "/.steam/steam", "/.var/app/com.valvesoftware.Steam/.local/share/Steam")}
for root in roots:
    for f in glob.glob(glob.escape(root) + "/userdata/*/config/shortcuts.vdf"):
        for name, opts in re.findall(rb"\x01appname\0([^\0]*)\0.*?\x01launchoptions\0([^\0]*)\0", open(f, "rb").read(), re.S | re.I):
            if uses(opts.decode(errors="replace")):
                found.add(name.decode(errors="replace"))
    for f in glob.glob(glob.escape(root) + "/userdata/*/config/localconfig.vdf"):
        app = "?"
        for line in open(f, errors="replace"):
            if m := re.match(r'\s*"(\d+)"\s*$', line):
                app = m[1]
            elif (m := re.match(r'\s*"LaunchOptions"\s*"(.*)"\s*$', line)) and uses(m[1].replace('\\"', '"')):
                found.add("Steam app " + app)
print("\n".join("  " + n for n in sorted(found)), end="")
P
}
main "$@"; exit
