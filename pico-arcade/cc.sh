# cc.sh file...: compile only, first errors
INC="-Imm -Icompat -Icore -Icore/m68k -Icore/emu8950 -Imame -Ithird_party/miniz -fms-extensions"
for f in $@; do g++ -std=c++17 -O0 -w -fno-exceptions -fno-rtti -fpermissive -fsyntax-only -fmax-errors=${M:-6} $INC $f 2>&1 | grep -E "error" | cut -c1-${W:-210}; done
