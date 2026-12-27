#!/bin/sh
# SPDX-FileCopyrightText: 2026 Camstraps
# SPDX-License-Identifier: LGPL-2.1-or-later
# Builds the relay into build/, and the test programs if tests/ is there. Writes nowhere else.
set -eu
werror=${WERROR:+-Werror}  # WERROR=1 for development: other compilers may warn about other things
cd "$(dirname "$0")"
for t in x86_64 i686; do
    [ "$t" = i686 ] && { arch=i386-windows; entry=_DllMain@12; def=--enable-stdcall-fixup; } \
                    || { arch=x86_64-windows; entry=DllMain; def=--enable-stdcall-fixup; }
    out=build/relay/$arch
    mkdir -p "$out"
    $t-w64-mingw32-windres -I src src/relay.rc "build/relay-$t.o"
    $t-w64-mingw32-gcc -Os -Wall $werror -shared -nostdlib -s -Wl,--no-insert-timestamp -o "$out/comdlg32.dll" \
        -fno-builtin -fno-tree-loop-distribute-patterns src/relay.c src/chooser.c src/filedialog.c src/itemdialog.c src/explorer.c src/relay.def "build/relay-$t.o" -Wl,-e,$entry,$def -luser32 -lkernel32 -luuid
    # Same marker as Wine's own "winebuild --builtin".
    winebuild --builtin "$out/comdlg32.dll"
    [ -d tests ] || continue
    mkdir -p build/test
    $t-w64-mingw32-gcc -O1 -Wall $werror -s -municode -o "build/test/probe-$arch.exe" \
        tests/probe.c -lcomdlg32 -lole32 -luuid -luser32
    $t-w64-mingw32-gcc -O1 -Wall $werror -s -o "build/test/ask-$arch.exe" tests/ask.c
    $t-w64-mingw32-gcc -O1 -Wall $werror -s -municode -o "build/test/dialogs-$arch.exe" \
        tests/dialogs.c -lcomdlg32 -luser32
    $t-w64-mingw32-gcc -O1 -Wall $werror -s -municode -o "build/test/items-$arch.exe" \
        tests/items.c -lcomdlg32 -lole32 -lshell32 -luuid -luser32
    $t-w64-mingw32-gcc -O1 -Wall $werror -s -municode -mwindows -o "build/test/demo-$arch.exe" \
        tests/demo.c -lcomdlg32 -lole32 -lshell32 -luuid -luser32 -lgdi32
done
