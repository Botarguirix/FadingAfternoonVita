#!/bin/bash
# Juego en vivo en PC: vivo.sh NOMBRE abre CARPETA_PARTIDA | vivo.sh NOMBRE N CADA "guion" ["ve 12" "pon obj var 1" ...] | vivo.sh NOMBRE fin
cd "$(dirname "$0")/.." || exit 1; export PATH=/c/msys64/ucrt64/bin:$PATH SDL_AUDIODRIVER=dummy
D="${RM_DATOS:-C:/Program Files (x86)/Steam/steamapps/common/Fading Afternoon/data.win}"; v=work/v/$1; n=$1; shift; mkdir -p "$v"
if [ "$1" = abre ]; then rm -f "$v"/*; export RM_PARTIDAS=$v/p; rm -rf "$v/p"; mkdir -p "$v/p"; [ -d "$2" ] && cp "$2"/* "$v/p"/; q=$2; shift 2; nohup build/pc/musgo.exe "$D" --vivo "$v" --captura "$v/c" $EXTRA "$@" > "$v/log" 2>&1 & disown; sleep 1; exit; fi
l0=$(wc -l < "$v/log"); rm -f "$v"/c_*.bmp; [ "$1" = fin ] && { printf '1 0 \nfin\n' > "$v/o"; mv "$v/o" "$v/orden"; exit; }
N=$1 C=$2 G=$3; shift 3; { echo "$N $C $G"; for x in "$@"; do echo "$x"; done; } > "$v/o"; for i in $(seq 100); do [ -f "$v/listo" ] && break; sleep .1; done; mv "$v/o" "$v/orden"; sleep .15
for i in $(seq 500); do [ -f "$v/listo" ] && [ ! -f "$v/orden" ] && break; sleep .1; done
tail -n +$((l0+1)) "$v/log" | grep "vivo\]\|fallo\|error\|aviso" | tail -12 | cut -c1-240; python tools/junta.py "$v/$n.png" ${COL:-4} ${ESC:-0.42} $(ls "$v"/c_*a.bmp | tail -${H:-24})
