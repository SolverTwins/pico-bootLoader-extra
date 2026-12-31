#!/bin/bash
# apply.sh <project> [folder]   clones a project of commits.txt at the commit its patch
# was made on and applies the patch, with the changes to pico_shared and pico_lib.
# Then: cd <folder>/<project> && ./bld.sh -2 -b -c 7
set -e
here=$(cd "$(dirname "$0")" && pwd); p=$1; dir=$(realpath -m "${2:-.}")
[ -n "$p" ] && [ -f "$here/$p.patch" ] || { sed -n 2,4p "$0"; cut -d' ' -f1 "$here/commits.txt"; exit 1; }
P=$here/../patches
case $p in Adafruit_ColecoJam|pico-c64|pico-bootLoader) P=$P/older;; esac # these still use the pico_shared of December
read -r _ url sha < <(grep "^$p " "$here/commits.txt")
mkdir -p "$dir"; git clone -q "$url" "$dir/$p"; git -C "$dir/$p" checkout -q "$sha"
[ ! -s "$here/$p.patch" ] || git -C "$dir/$p" apply --whitespace=nowarn "$here/$p.patch"
if [ -f "$dir/$p/.gitmodules" ]; then
    git -C "$dir/$p" submodule --quiet update --init --recursive
    for s in pico_shared pico_lib; do
        [ ! -d "$dir/$p/$s" ] || git -C "$dir/$p/$s" apply --whitespace=nowarn "$P/$s.patch"
    done
fi
if [ "$p" = Adafruit_ColecoJam ]; then # its own way of building; it needs our pico_lib
    lib=$dir/$p/third_party/pico_lib
    git clone -q https://github.com/PicoPlus-devel/pico_lib.git "$lib"
    git -C "$lib" checkout -q a5f1ca9ca0a2359efe4c678a1e15b88cdb3fec3b
    git -C "$lib" apply --whitespace=nowarn "$P/pico_lib.patch"
fi
echo "$dir/$p is ready"
