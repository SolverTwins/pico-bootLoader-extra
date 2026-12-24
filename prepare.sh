#!/bin/bash
# Fetches pico_shared, pico_lib and tusb_xinput at the commits these programs
# were built with, applies the changes in patches/, and fetches and patches the
# three programs that come as a patch on their own repository.
set -e
cd "$(dirname "$0")"
GH=https://github.com/PicoPlus-devel
SHARED=a99f79e47d1bca01be54af902f47718058bdb635
LIB=a5f1ca9ca0a2359efe4c678a1e15b88cdb3fec3b
XINPUT=8b4920c551898ebf6637ed866687f9f1b891d8df
get() { # url commit folder [patch]
    [ -d "$3/.git" ] && { echo "$3 is there already"; return; }
    git clone -q "$1" "$3"
    git -C "$3" checkout -q "$2"
    [ -z "$4" ] || git -C "$3" apply --whitespace=nowarn "$PWD/patches/$4"
    echo "$3"
}
get $GH/pico-galagino.git 3da73f897380f2e3777ecdee50df792c40702c30 pico-konami pico-konami.patch
get $GH/pico-salamander.git 4d832b314a89c81a322da11f87d165ec11f2d62b pico-gradius pico-gradius.patch
get https://github.com/fruit-bat/pico-zxspectrum.git 499a053af331f5f981ef375b3c23566f959e57dd pico-zxspectrum pico-zxspectrum.patch
mkdir -p .cache
get $GH/pico_shared.git $SHARED .cache/pico_shared pico_shared.patch
get $GH/pico_lib.git $LIB .cache/pico_lib pico_lib.patch
get $GH/tusb_xinput.git $XINPUT .cache/tusb_xinput
for d in pico-arcade pico-laserdisc pico-computers pico-gradius2 pico-konami pico-gradius; do
    for s in pico_shared pico_lib tusb_xinput; do
        [ -e "$d/$s/CMakeLists.txt" ] || { rm -rf "$d/$s"; cp -r ".cache/$s" "$d/$s"; }
    done
done
echo "ready"
