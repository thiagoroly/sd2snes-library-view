#!/usr/bin/env bash
set -eu
D=$(cd "$(dirname "$0")" && pwd)
cd "$1/libretro"
make -j6
g++ -I. -Ilibretro-common/include -I.. -I../apu -I../apu/bapu -O2 -fPIC -D__LIBRETRO__ -DALLOW_CPU_OVERCLOCK -DSKIP_STDIO_REDEFINES -DHAVE_STRINGS_H -c "$D/bridge.cpp" -o /tmp/bridge23.o
make -Bn | grep '^g++ .*shared .*snes9x_libretro.so ' |tail -1| sed 's|-osnes9x_libretro.so |-Wl,--wrap=S9xGetPPU,--wrap=S9xSetPPU -o/tmp/s9x23.so /tmp/bridge23.o |' |bash
test -s /tmp/s9x23.so
