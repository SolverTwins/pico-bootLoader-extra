# Scripts for the card

**English** · [Español](#español)

They go in the `extra` folder of the card; `pico-extra_sdcard.zip` has them there already. They need Windows, and nothing has to be installed.

| Start this | What it does |
|---|---|
| `Add_to_menu.bat` | Adds the programs to the menu's index files. It can be run again at any time, for example after an update of pico-bootLoader |
| `Copy_my_games.bat` | Adds them to the menu, then asks for folders with your own MAME zips, looks inside each zip and copies those that fit to their place. Your folders are not changed. It downloads nothing |
| `Clean_SD_look_only.bat` | Shows what your board does not need, and changes nothing |
| `Clean_SD.bat` | The same, and asks before each group is deleted |

- MAME's merged zips are fine: `eswatd`, for instance, is inside `eswat.zip`, and the script knows.
- A zip is judged by the CRCs of the files in it, not by its name.
- Cleaning leaves two lists beside itself: `sobra_placa<N>.txt`, with all that is not needed, and `limpieza.txt`, with what was deleted.
- Some messages are only in Spanish, those about Amstrad, MSX and laserdiscs.

Files: `extra.ps1` (menu and games), `ordenadores.ps1` (Amstrad CPC and MSX), `laserdisc.ps1` (starts `ld2pico.exe`), `limpiar.ps1` (cleaning, with the list of boards at its top) and `arcades.json` (298 games: program, folder, MAME sets and the CRCs of their files). There are no ROMs in it, only their checksums.

---

## Español

Van en la carpeta `extra` de la tarjeta; `pico-extra_sdcard.zip` ya los trae ahí. Necesitan Windows, y no hay que instalar nada.

| Ejecuta | Qué hace |
|---|---|
| `Poner_en_el_menu.bat` | Añade los programas a los índices del menú. Se puede repetir cuando quieras, por ejemplo después de actualizar pico-bootLoader |
| `Copiar_mis_juegos.bat` | Los añade al menú, te pide carpetas con tus propios zip de MAME, mira qué lleva cada uno y copia a su sitio los que valen. Tus carpetas no se tocan. No descarga nada |
| `Solo_mirar_SD.bat` | Enseña lo que no necesita tu placa, sin cambiar nada |
| `Limpiar_SD.bat` | Lo mismo, y pregunta antes de borrar cada grupo |

- Los zip "merged" de MAME valen: `eswatd`, por ejemplo, va dentro de `eswat.zip`, y el script lo sabe.
- Un zip se reconoce por los CRC de lo que lleva dentro, no por su nombre.
- La limpieza deja al lado dos listas: `sobra_placa<N>.txt`, con todo lo que sobra, y `limpieza.txt`, con lo que se ha borrado.

Archivos: `extra.ps1` (menú y juegos), `ordenadores.ps1` (Amstrad CPC y MSX), `laserdisc.ps1` (llama a `ld2pico.exe`), `limpiar.ps1` (limpieza, con la lista de placas al principio) y `arcades.json` (298 juegos: programa, carpeta, sets de MAME y los CRC de sus archivos). No lleva ROMs, solo sus sumas de comprobación.
