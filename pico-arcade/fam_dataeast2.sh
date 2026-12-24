cd "$(dirname "$0")"; ./hb.sh dataeast2 mame/games_dataeast2.cpp mame/{karnov,deckarn,decmxc06,decbac06,dec8,dec8_v,exprraid,brkthru,sidepckt,firetrap,kchamp,kchamp_v,shootout}.cpp 2>&1 | cut -c1-230
