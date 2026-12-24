cd "$(dirname "$0")"; ./hb.sh tecmo mame/games_tecmo.cpp mame/{tecmo,tecmo_v,tecmo_spr}.cpp 2>&1 | cut -c1-230
