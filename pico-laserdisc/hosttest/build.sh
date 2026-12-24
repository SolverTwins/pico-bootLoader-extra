#!/usr/bin/env bash
# hosttest/ld_host: a game on a PC, see ld_host.c
set -euo pipefail
cd "$(dirname "$0")/.."
F=(${OPT:--O2 -g -fsanitize=address,undefined} -Wall -Wextra -Wno-unused-parameter -D_DEFAULT_SOURCE -DLD_HOST -I core -I third_party/miniz -I pico_shared
  -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_DEFLATE_APIS -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_ZLIB_COMPATIBLE_NAMES)
O=$(mktemp -d)
for f in core/*.c third_party/miniz/miniz.c hosttest/ld_host.c; do gcc -std=gnu11 "${F[@]}" -c "$f" -o "$O/$(basename "$f").o" & done; wait
g++ -std=gnu++17 "${F[@]}" -w -c core/v30.cpp -o "$O/v30.o" & g++ -std=gnu++17 "${F[@]}" -c core/g_dlair2.cpp -o "$O/g2.o" & g++ -std=gnu++17 "${F[@]}" -c core/g_gottlieb.cpp -o "$O/g3.o"; wait
echo 'extern "C" char getcharslicefrom8x8font(char c, int row);' > "$O/font.cpp"; sed 's/#include "FrensFonts.h"/#include "FrensFonts.h"\n/' pico_shared/FrensFonts.cpp >> "$O/font.cpp"
g++ "${F[@]}" -w -include cstdint -c "$O/font.cpp" -o "$O/font.o"
g++ ${OPT:--O2 -g -fsanitize=address,undefined} "$O"/*.o -lm -o hosttest/ld_host
