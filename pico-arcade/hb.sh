#!/bin/bash
# host build: hb.sh family drivers...
cd "$(dirname "$0")"; mkdir -p obj; fam=$1; shift
INC="-DMM_PIXCHECK -DMM_TWO_68K=1 -DM68K_WITH_010=1 -Imm -Icompat -Icore -Icore/m68k -Icore/emu8950 -Imame -Ithird_party/miniz -fms-extensions"
OD="-DUSE_EMU8950_OPL=1 -DEMU8950_NO_RATECONV=1 -DEMU8950_NO_TLL=1 -DEMU8950_NO_WAVE_TABLE_MAP=1 -DEMU8950_NO_FLOAT=1 -DEMU8950_NO_TIMER=1 -DEMU8950_NO_TEST_FLAG=1 -DEMU8950_SIMPLER_NOISE=1 -DEMU8950_SHORT_NOISE_UPDATE_CHECK=1 -DEMU8950_LINEAR_SKIP=1 -DEMU8950_LINEAR_END_OF_NOTE_OPTIMIZATION=1 -DEMU8950_NO_PERCUSSION_MODE=1 -DEMU8950_LINEAR=1 -DEMU8950_SLOT_RENDER=1"
MZ="-DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_DEFLATE_APIS -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_ZLIB_COMPATIBLE_NAMES -D_DEFAULT_SOURCE"
SAN=${SAN--fsanitize=address -fno-omit-frame-pointer}
cc1(){ o=obj/$(echo $1 | tr / _).o; if [ ! -f $o ] || [ $1 -nt $o ] || [ -n "$(find mm compat mame -name '*.h' -newer $o | head -1)" -a "${1%%/*}" != core ]; then case $1 in *.c) gcc -std=gnu11 -O1 -g -w $SAN $INC $OD $MZ -c $1 -o $o;; *) g++ -include cstdio -std=c++17 -O1 -g -w -fno-exceptions -fno-rtti -fpermissive -Dinit_error=x $SAN $INC $OD $MZ -c $1 -o $o;; esac || echo "FAIL $1"; fi; }
L="core/z80.c core/m6809.cpp core/hd63701.cpp core/m6502.c core/mcs51.c core/i8048.c core/vlm5030.c core/oki6295.c core/h6280.c core/m68k/m68kcpu.c core/m68k/m68kops.c core/ym2203.c core/ym2151.c core/k007232.c core/upd7759.c core/v30.cpp core/m6805.cpp core/m6800.cpp core/upi41.cpp core/ym_ssg.c core/emu8950/emu8950.c core/emu8950/slot_render.cpp third_party/miniz/miniz.c $(ls mm/*.cpp) $@ hosttest/host.cpp"
export -f cc1; export INC OD MZ SAN
echo $L | tr ' ' '\n' | xargs -P2 -I{} bash -c 'cc1 {}' 2>&1 | grep -E "error|FAIL|undefined" | head -${ERR:-40}
O=""; for f in $L; do O="$O obj/$(echo $f | tr / _).o"; done
g++ $SAN $O -lm -o hosttest/host_$fam 2>&1 | grep -E "undefined|error|multiple" | sort | uniq -c | sort -rn | head -20
