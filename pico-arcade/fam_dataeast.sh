cd "$(dirname "$0")"; ./hb.sh dataeast mame/games_dataeast.cpp mame/{dec0,dec0_m,dec0_v,decbac06,decmxc06}.cpp 2>&1 | cut -c1-230
