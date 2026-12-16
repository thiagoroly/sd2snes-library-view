#!/usr/bin/env bash
# Run on a NEW worktree of the R23 development tree. One mode per worktree.
set -eu
D=$(cd "$(dirname "$0")" && pwd)
E=$(dirname "$D")
test "$(git rev-parse 'HEAD^{tree}')" = 41170ab49a77c96f7776e4d7b1a77273a885b221
test -z "$(git status --porcelain)"
test ! -e src/obj-mk3-stm32
test ! -e snes/menu.bin
git apply --index "$D/01-mcu.patch" "$D/02-panel.patch"
test "$(git write-tree)" = 967afbe291fa9ee901c62dd96a22b95f7434165c
flags=()
sn=()
case "$1" in
 out24) ;;
 i124) flags=(LIBRARY_I1=1); sn=(I1_SANDBOX_ENTRY=1);;
 lock24) flags=(LIBRARY_I1=1 LIBRARY_I2=1);;
 review24)
   git apply --index "$D/review-only.patch"
   test "$(git write-tree)" = f9024adbd8ca72d68d04396848e3db7325e0c2b3
   flags=(LIBRARY_I1=1 LIBRARY_I2=1)
   sn=(I1_SANDBOX_ENTRY=1);;
 *) exit 2;;
esac
make -C snes "${flags[@]}" "${sn[@]}" -j1 menu.bin m3nu.bin igmenu.bin map
if test "$1" = i124; then exit 0; fi
make -C utils
make -C src/utils
A=src/obj-mk3-stm32
mkdir -p "$A"
T=$(mktemp -d)
python3 "$E/WORK-R03/extract-cfgware.py" "$OFFICIAL" "$T/mini.zx0"
utils/bin2c "$T/mini.zx0" cfgware >"$A/cfgware.h"
make -C src "${flags[@]}" CONFIG=config-mk3-stm32 -o obj-mk3-stm32/cfgware.h -j6
python3 "$D/verify.py" .
if test "$1" = review24; then
 python3 "$D/guard.py"
 python3 "$D/review-stack.py" "$A/sd2snes.elf"
fi
