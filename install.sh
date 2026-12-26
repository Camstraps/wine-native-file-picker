#!/bin/sh
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
# install.sh                Installs for the current user, without root. Run it again to update.
# install.sh --check-path   Only tells whether this terminal and Steam find wnfp by its name.
# install.sh --fix-path     If they do not, shows a small file to add, if one was tested for this session, and asks first.
# install.sh --undo-path    Removes that file, after asking.
#   ~/.local/share/wine-native-picker/            the program
#   ~/.local/share/wine-native-picker.previous/   the version before the last update
#   ~/.local/bin/wine-native-picker and wnfp      links to the program
# Nothing else is written, except the file of --fix-path if you accept it. Wine, Proton, Steam and the prefixes are not
# touched. An update that fails leaves the installed version in place. To go back: wine-native-picker.previous/install.sh
set -eu
main() {
    cd "$(dirname "$0")"
    dest=$HOME/.local/share/wine-native-picker prev=$HOME/.local/share/wine-native-picker.previous bin=$HOME/.local/bin
    files="bin/wine-native-picker bin/portal-file-chooser build/relay/x86_64-windows/comdlg32.dll build/relay/i386-windows/comdlg32.dll
        private/x86_64-windows/comdlgwo.dll private/i386-windows/comdlgwo.dll private/layer/README install.sh uninstall.sh path-setup.py LICENSE NOTICE"
    case ${1:-} in
        "") ;;
        --check-path|--fix-path) [ -x "$dest/bin/wine-native-picker" ] && [ -L "$bin/wnfp" ] || stop "wine-native-picker is not installed yet"
            if [ "$1" = --fix-path ]; then fix_path; else check_path; fi; exit;;
        --undo-path) path_setup undo; exit;;
        *) stop "usage: install.sh [--check-path|--fix-path|--undo-path]";;
    esac

    [ "$(id -u)" != 0 ] || stop "run it as your own user, not as root"
    for f in $files; do
        [ -s "$f" ] || case $f in
            build/*) stop "$f is missing: run ./build.sh first, or use a release archive";;
            *) stop "$f is missing: this copy is incomplete";;
        esac
    done
    command -v bwrap >/dev/null || stop "bubblewrap is needed (package \"bubblewrap\")"
    /usr/bin/python3 -I -c 'import sys; sys.exit(sys.version_info < (3, 9))' 2>/dev/null || stop "/usr/bin/python3, version 3.9 or later, is needed"
    for link in "$bin/wine-native-picker" "$bin/wnfp"; do
        if [ -e "$link" ] || [ -L "$link" ]; then
            [ "$(readlink "$link")" = "$dest/bin/wine-native-picker" ] || stop "$link exists and is not ours: nothing changed"
        fi
    done
    ./uninstall.sh --check

    mkdir -p "$HOME/.local/share" "$bin"
    new=$(mktemp -d "$dest.new.XXXXXX") moved=
    trap undo EXIT; trap 'exit 129' HUP; trap 'exit 130' INT; trap 'exit 143' TERM
    for f in $files; do
        case $f in bin/*|*.sh) mode=755;; *) mode=644;; esac
        install -D -m "$mode" "$f" "$new/$f"
    done
    (cd "$new" && find . -type f ! -name MANIFEST -exec sha256sum {} + >MANIFEST && sha256sum --quiet -c MANIFEST)
    chmod 755 "$new"
    if [ -e "$dest" ]; then
        rm -rf "$prev"  # checked above: only our own files
        moved=1
        mv -T "$dest" "$prev"
    fi
    mv -T "$new" "$dest"
    moved=
    for n in wine-native-picker wnfp; do ln -sfn "$dest/bin/wine-native-picker" "$bin/$n"; done
    trap - EXIT

    echo "Installed: $bin/wine-native-picker and $bin/wnfp"
    check_path || true  # advice only: the installation is complete
    if [ -z "$steam" ] && [ -t 0 ] && [ -t 1 ] && path_setup can-fix; then path_setup fix || true; fi
    [ ! -x "$prev/install.sh" ] || echo "To go back to the version before: $prev/install.sh"
    echo "To remove it: $dest/uninstall.sh"
}
stop() { echo "install.sh: $*" >&2; exit 1; }
undo() {
    status=$?
    trap - EXIT
    if [ -n "$moved" ] && [ ! -e "$dest" ] && [ -e "$prev" ]; then mv -T "$prev" "$dest" || echo "install.sh: the installed version is in $prev" >&2; fi
    rm -rf "$new"
    echo "install.sh: failed, the installed version, if any, was kept" >&2
    exit "$status"
}

# --- is wnfp found by its name? Only reads and prints. path-setup.py alone changes a setting, after a question ---

check_path() {
    full=$bin/wnfp
    case $full in *[!A-Za-z0-9/._-]*) full="\"$full\"";; esac
    ok=1 sure=1 steam=  # steam: why it needs no correction, if so
    if finds "$PATH"; then echo "This terminal finds wnfp."; else ok=; echo "This terminal does not find wnfp by its name."; fi
    state=$(steam_path)
    case $state in
        PATH=*) if finds "${state#PATH=}"; then steam=finds; echo "Steam finds wnfp."; else ok=; echo "Steam does NOT find wnfp by its name: games with \"wnfp %command%\" would not start."; fi;;
        *)  sure=
            if [ "$state" = sandboxed ]; then steam=sandboxed; echo "Steam runs as a Flatpak or a Snap, where this tool was never tested."
            else echo "Steam is not running: its PATH could not be checked."; fi
            session=$(timeout 5 systemctl --user show-environment 2>/dev/null | sed -n 's/^PATH=//p') || session=
            case $session in
                /*) finds "$session" || { ok=; echo "Your desktop session does not find wnfp by its name, so Steam probably will not either."; };;
            esac;;
    esac
    if [ -n "$ok" ] && [ -n "$sure" ]; then echo "Steam launch options: wnfp %command%"; return; fi
    echo
    echo "In Steam's launch options, the full path does not depend on PATH:"
    echo "    $full %command%"
    [ -n "$ok" ] || advice
    echo "To check again, with Steam running: $dest/install.sh --check-path"
}
path_setup() { /usr/bin/python3 -I ./path-setup.py "$1"; }
fix_path() {
    check_path >/dev/null
    case $steam in
        finds) echo "Steam finds wnfp: nothing to change."; return;;
        sandboxed) echo "No automatic change: Steam runs as a Flatpak or a Snap, where this tool was never tested.";;
        *) ! path_setup fix || return 0;;
    esac
    echo "In Steam's launch options, the full path does not depend on PATH:"
    echo "    $full %command%"
    return 1
}
# Would a shell with this PATH start our wnfp, and not another one?
finds() {
    found=$(PATH=$1; command -v wnfp) || return 1
    [ "$(readlink -f "$found")" = "$(readlink -f "$dest/bin/wine-native-picker")" ]
}
# Prints PATH=..., the one games start with. Steam's client may run in a container of its own, with
# another PATH, but starts games outside of it: the process that counts is the one outside.
steam_path() {
    seen=
    for comm in $(grep -lx steam /proc/[0-9]*/comm 2>/dev/null); do
        vars=$(tr '\n\0' ' \n' <"${comm%comm}environ" 2>/dev/null) || continue
        if printf '%s\n' "$vars" | grep -qE '^(FLATPAK_ID|SNAP)='; then seen=sandboxed; continue; fi
        ! printf '%s\n' "$vars" | grep -q '^container=' || continue
        if printf '%s\n' "$vars" | grep -m1 '^PATH='; then return; fi
    done
    printf '%s\n' "$seen"
}
# Display managers and desktops take PATH from the login shell, not from what only terminals read, such as .bashrc
advice() {
    can=0; [ -z "$steam" ] && path_setup can-fix || can=$?
    case $can in
        0) echo; echo "For the short name, this script can show you a correction for this session, and make it only if you accept:"
            echo "    $dest/install.sh --fix-path"; return;;
        2) echo; echo "The correction for the short name is already made: it needs a new session. Log out and in again."; return;;
    esac
    file=$HOME/.profile
    case ${SHELL:-} in
        */bash) for f in .profile .bash_login .bash_profile; do [ ! -e "$HOME/$f" ] || file=$HOME/$f; done;;  # bash reads only one
        */zsh) file=${ZDOTDIR:-$HOME}/.zprofile;;
        */fish) file=;;
    esac
    echo
    if [ -n "$file" ] && grep -qsF .local/bin "$file"; then
        echo "$file already mentions ~/.local/bin: logging out and in again may be enough for the short name."
    else
        echo "To use the short name everywhere, you can run this once, then log out and in again:"
        # printf, because some shells' echo would turn \n into a new line
        if [ -n "$file" ]; then printf '    %s"%s"\n' "printf '\\n%s\\n' 'export PATH=\"\$PATH:\$HOME/.local/bin\"' >>" "$file"
        else echo "    fish_add_path --universal --append ~/.local/bin"; fi  # alone, it may only change the running shell
        echo "This script does not do it for you in this session."
    fi
    echo "If Steam still does not find it, keep the full path."
}
main "$@"; exit
