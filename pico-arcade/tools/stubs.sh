# stubs.sh file... : an empty header for each of MAME's that a driver asks for and pico-arcade has in emu.h
cd "$(dirname "$0")/.."; for i in 1 2 3; do for f in $@; do for h in $(g++ -std=c++17 -Imm -Icompat -Icore -Icore/m68k -Icore/emu8950 -Imame -MM -MG $f 2>/dev/null | tr ' \\' '\n\n' | grep -E '^((sound|cpu|machine|video)/.*|[a-z0-9_]*)\.h$'); do mkdir -p compat/$(dirname $h); case $h in */*) echo '#include "emu.h"' > compat/$h;; *) echo "missing $h";; esac; done; done; done | sort -u
for f in $@; do echo "== $f"; bash cc.sh $f; done
