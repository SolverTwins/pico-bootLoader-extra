cd "$(dirname "$0")"; ./hb.sh midway mame/games_midway.cpp mame/{williams,williams_v,williams_m,6821pia,mcr,mcr_v,mcr_m,mcr3,mcr3_v,midway,csd}.cpp 2>&1 | cut -c1-230
