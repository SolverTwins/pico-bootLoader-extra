cd "$(dirname "$0")"; ./hb.sh m72 mame/games_m72.cpp mame/{m72,m72_v,m72_a,vigilant,vigilant_v,pic8259,rstbuf,mb8421}.cpp 2>&1 | cut -c1-230
