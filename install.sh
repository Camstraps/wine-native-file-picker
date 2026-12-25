#!/bin/sh
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
# install.sh   Installs for the current user, without root. Run it again to update.
#   ~/.local/share/wine-native-picker/            the program
#   ~/.local/share/wine-native-picker.previous/   the version before the last update
#   ~/.local/bin/wine-native-picker and wnfp      links to the program
# Nothing else is written. Wine, Proton, Steam and the prefixes are not touched. An update that
# fails leaves the installed version in place. To go back: wine-native-picker.previous/install.sh
set -eu
main() {
    cd "$(dirname "$0")"
    dest=$HOME/.local/share/wine-native-picker prev=$HOME/.local/share/wine-native-picker.previous bin=$HOME/.local/bin
    files="bin/wine-native-picker bin/portal-file-chooser build/relay/x86_64-windows/comdlg32.dll build/relay/i386-windows/comdlg32.dll
        private/x86_64-windows/comdlgwo.dll private/i386-windows/comdlgwo.dll private/layer/README install.sh uninstall.sh LICENSE NOTICE"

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
    case :$PATH: in *":$bin:"*) ;; *) echo "Note: ~/.local/bin is not in PATH. Add it and log in again, or write the full path in Steam: $bin/wnfp %command%";; esac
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
main "$@"; exit
