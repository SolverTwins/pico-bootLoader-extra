cd "$(dirname "$0")"; ./hb.sh capcom mame/games_capcom.cpp mame/{commando,gng,gunsmoke,blktiger,lwings,sidearms,sidearms_v,srumbler,sonson,vulgus,exedexes}.cpp 2>&1 | cut -c1-230
