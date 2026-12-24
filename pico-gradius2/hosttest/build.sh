#!/usr/bin/env bash
# Build the host harness, hosttest/gr_host: the core in gradius/ for Linux,
# with ASan. OPT="-O2" hosttest/build.sh for timing measurements.
set -euo pipefail
cd "$(dirname "$0")/.."
OPT=${OPT:--O1 -g -fsanitize=address -fno-omit-frame-pointer}
CFLAGS=($OPT -std=gnu11 -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Wno-unused-function
  -D_DEFAULT_SOURCE -DGR_HOST=1 -I gradius -I gradius/musashi -I third_party/miniz
  -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_DEFLATE_APIS
  -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_ZLIB_COMPATIBLE_NAMES)
MUSASHI=(-Wno-unused-variable -Wno-unused-but-set-variable -Wno-implicit-fallthrough -fno-strict-aliasing)
mkdir -p hosttest/obj
key=$(echo "${CFLAGS[*]}" | md5sum | cut -c1-8)
for f in m68kcpu m68kops; do
  o=hosttest/obj/$f.$key.o
  if [ ! -f $o ] || [ -n "$(find gradius/musashi gradius/gr_bus.h gradius/gr_internal.h gradius/gr.h -newer $o)" ]; then
    gcc "${CFLAGS[@]}" "${MUSASHI[@]}" -c gradius/musashi/$f.c -o $o
  fi
done
gcc "${CFLAGS[@]}" hosttest/gr_host.c gradius/{gr,gr_sets,gr_video,gr_sound,gr_input,romload,ym2151,k007232,upd7759,z80}.c \
  third_party/miniz/miniz.c hosttest/obj/m68kcpu.$key.o hosttest/obj/m68kops.$key.o -lm -o hosttest/gr_host
echo "built hosttest/gr_host"
