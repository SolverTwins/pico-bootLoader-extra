cd "$(dirname "$0")"; ./hb.sh atari8 mame/games_atari8.cpp mame/centiped.cpp mame/ccastles.cpp mame/missile.cpp mame/atetris.cpp mame/centiped_v.cpp mame/slapstic.cpp 2>&1 | cut -c1-230
