cd "$(dirname "$0")"; ./hb.sh capcom68 mame/games_capcom68.cpp mame/{sf,tigeroad,tigeroad_m,tigeroad_spr,tigeroad_v,lastduel,lastduel_v,bionicc,mitchell,kabuki}.cpp 2>&1 | cut -c1-230
