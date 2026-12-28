#!/bin/bash
# Como vivo.sh pero en el Vita3K de este proyecto (VPK de pruebas): vivo3k.sh abre CARPETA_PARTIDA [SEGUNDOS] | vivo3k.sh N CADA "guion" ["orden"...] | vivo3k.sh fin
# Las partidas que hubiera se guardan en work/partidas_v3k_FECHA. Las fotos salen juntas en work/v3k.png
cd "$(dirname "$0")/.." || exit 1; d=work/vita3k/fs/ux0/data/fading; v=$d/v; mkdir -p "$v"
if [ "$1" = abre ]; then [ -d $d/partidas ] && mv $d/partidas work/partidas_v3k_$(date +%s); mkdir $d/partidas; cp "$2"/* $d/partidas/; rm -f "$v/orden" "$v/listo" "$v/o"; printf '%s\n' --vivo v --captura v/c --regya 1 > $d/prueba.txt
  nohup pwsh -NoProfile -File tools/vita3k.ps1 -Vpk build/vita/musgo.vpk -Segundos ${3:-600} > work/v3k_sesion.log 2>&1 & disown; for i in $(seq 90); do [ -f "$v/listo" ] && break; sleep .5; done; [ -f "$v/listo" ] && echo listo || echo "no arranca"; exit; fi
[ "$1" = fin ] && { printf '1 0 \nfin\n' > "$v/o"; mv "$v/o" "$v/orden"; exit; }
l0=$(wc -l < $d/registro.txt); rm -f "$v"/c_*.bmp; N=$1 C=$2 G=$3; shift 3; { echo "$N $C $G"; for x in "$@"; do echo "$x"; done; } > "$v/o"; for i in $(seq 100); do [ -f "$v/listo" ] && break; sleep .1; done; mv "$v/o" "$v/orden"; sleep .3
for i in $(seq ${ESPERA:-90}); do [ -f "$v/listo" ] && [ ! -f "$v/orden" ] && break; sleep .5; done; [ -f "$v/listo" ] || echo "sigue en marcha"
tail -n +$((l0+1)) $d/registro.txt | grep "vivo\]\|fallo\|error\|aviso\|\[fps\]" | tail -12 | cut -c1-200; python tools/junta.py work/v3k.png ${COL:-5} ${ESC:-0.33} $(ls "$v"/c_*a.bmp 2>/dev/null | tail -${H:-20})
