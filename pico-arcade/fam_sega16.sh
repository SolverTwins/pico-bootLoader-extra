cd "$(dirname "$0")"; ./hb.sh sega16 mame/games_sega16.cpp mame/segas16.cpp mame/i8255.cpp mame/segas16_v.cpp 2>&1 | cut -c1-230
