#!/bin/bash
# buildAll.sh [hw configs] : every program for every board, into releases_bl/.
# GAMES="sega16 konami90" ./buildAll.sh 8   builds two of them for one board.
cd "$(dirname "$0")" || exit 1
HW=${*:-2 5 7 8 13 14 15 17 18 19}
GAMES=${GAMES:-$(grep -oE 'GAMES STREQUAL "[a-z0-9]+"' games.cmake | cut -d'"' -f2)}
for g in $GAMES; do
    export PROJECT=$(awk "/STREQUAL \"$g\"/{p=1} p&&/projectname/{gsub(/[()]/,\" \"); print \$3; exit}" games.cmake)
    for c in $HW; do
        rm -rf build
        EXTRA_CMAKE_ARGS="-DGAMES=$g" ./bld.sh -2 -b -c $c > build_${g}_$c.log 2>&1 && ls releases_bl/${PROJECT}_* >/dev/null 2>&1 \
            && echo "$PROJECT, board $c: done" || echo "$PROJECT, board $c: FAILED, see build_${g}_$c.log"
    done
done
