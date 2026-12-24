cd "$(dirname "$0")"; ./hb.sh sega16 mame/games_sega16.cpp mame/{segas16,segas16_v,i8255}.cpp 2>&1 | cut -c1-230
