cd "$(dirname "$0")"; ./hb.sh sega mame/games_sega.cpp mame/{system1,system1_v,segacrpt_device,segacrp2_device,mc8123,z80pio,i8255}.cpp 2>&1 | cut -c1-230
