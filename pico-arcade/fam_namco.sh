cd "$(dirname "$0")"; ./hb.sh namco mame/games_namco.cpp mame/{namcos86,namcos86_v,pacland,skykid,baraduke}.cpp 2>&1 | cut -c1-230
