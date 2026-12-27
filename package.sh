#!/bin/bash
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
# package.sh VERSION   Makes dist/wine-native-file-picker-VERSION.tar.gz from the built files. Publishes nothing.
# Everything is checked first; the archive appears under its name only once it is complete.
set -euo pipefail
cd "$(dirname "$0")"
stop() { echo "package.sh: $*" >&2; exit 1; }
v=${1:-}; [[ $v =~ ^[0-9A-Za-z][0-9A-Za-z.-]*$ ]] || stop "usage: package.sh VERSION"
n=wine-native-file-picker-$v
relays=(build/relay/x86_64-windows/comdlg32.dll build/relay/i386-windows/comdlg32.dll)
needed=(LICENSE NOTICE README.md build.sh install.sh uninstall.sh path-setup.py package.sh bin/wine-native-picker bin/portal-file-chooser
    src/{relay,chooser,filedialog,itemdialog,explorer}.c src/{chooser,filedialog,itemdialog,explorer,exports}.h src/relay.def src/relay.rc src/classes.rgs src/classes.rgs.license
    docs/ARCHITECTURE.md docs/COMPATIBILITY.md docs/DEPENDENCIES.md docs/FILE-PICKER.md docs/LIMITATIONS.md docs/TROUBLESHOOTING.md private/{x86_64,i386}-windows/comdlgwo.dll private/layer/README "${relays[@]}")
for f in "${needed[@]}"; do [ -s "$f" ] && [ ! -L "$f" ] || stop "$f is missing or empty$([[ $f != build/* ]] || echo ": run ./build.sh")"; done
for f in "${relays[@]}"; do
    [ "$(head -c 2 "$f")" = MZ ] && grep -qa WINE-NATIVE-PICKER-HELPER "$f" || stop "$f is not the relay"
    newer=$(find src build.sh -type f -newer "$f"); [ -z "$newer" ] || stop "$f is older than $(echo $newer): run ./build.sh"
done
[ ! -e "dist/$n.tar.gz" ] || stop "dist/$n.tar.gz exists already"

list=$( { printf '%s\n' "${needed[@]}"; find src docs assets private ! -type d ! -path '*/__pycache__/*'; } | LC_ALL=C sort -u)
while IFS= read -r f; do
    [ -f "$f" ] && [ ! -L "$f" ] || stop "$f is not a plain file"
    case $f in *.log|*.bak|*.orig|*.swp|*~|*/.*) stop "$f does not belong in a release";; esac
    ! grep -qaF -e "$HOME/" "$f" || stop "$f contains the path of your home folder"
done <<<"$list"

mkdir -p dist; tmp=$(mktemp -d dist/.new.XXXXXX); trap 'rm -rf "$tmp"' EXIT
tar --owner=0 --group=0 --numeric-owner --mode=u+rw,go+r,go-w --mtime=@0 --transform "s,^,$n/," -cf "$tmp/a.tar" --files-from=- <<<"$list"
gzip -n "$tmp/a.tar"
[ "$(tar -tzf "$tmp/a.tar.gz" | sed "s,^$n/,,")" = "$list" ] || stop "the archive does not hold the expected files"
mv "$tmp/a.tar.gz" "dist/$n.tar.gz"
(cd dist && sha256sum "$n.tar.gz" >"$n.tar.gz.sha256" && cat "$n.tar.gz.sha256")
echo "$(wc -l <<<"$list") files"
