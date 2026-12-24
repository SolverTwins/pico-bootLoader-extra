cd "$(dirname "$0")"; ./hb.sh snk mame/games_snk.cpp mame/{snk,snk_v,snk68,snk68_v,snk68_spr,alpha68k_palette,prehisle,prehisle_v}.cpp 2>&1 | cut -c1-230
