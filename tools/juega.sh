#!/bin/bash
# Juega en PC con un guion de botones y une las capturas: juega.sh NOMBRE PARTIDA PASOS CADA DESDE "guion" [opciones]
# PARTIDA: carpeta de guardado (se copia; con SIGUE=1 se usa y se cambia la propia). Sale work/j/NOMBRE.png y .log
cd "$(dirname "$0")/.." || exit 1; export PATH=/c/msys64/ucrt64/bin:$PATH SDL_AUDIODRIVER=dummy
D="${RM_DATOS:-C:/Program Files (x86)/Steam/steamapps/common/Fading Afternoon/data.win}"
n=$1 q=$2 p=$3 c=$4 d=$5 g=$6; shift 6; o=work/j/$n; mkdir -p work/j; rm -f ${o}_*.bmp
if [ -n "$SIGUE" ]; then export RM_PARTIDAS=$q; mkdir -p "$q"; else export RM_PARTIDAS=work/j/p_$n; rm -rf "work/j/p_$n"; mkdir -p "$RM_PARTIDAS"; [ -d "$q" ] && cp "$q"/* "$RM_PARTIDAS"/; fi
timeout ${T:-60} ${EXE:-build/pc/musgo.exe} "$D" --pasos $p --cada $c --capdesde $d --captura $o ${g:+--mando "$g"} "$@" > $o.log 2>&1; echo "$n rc=$?"
grep -v "\[inst\]\|\[textura\]" $o.log | tail -${L:-3} | cut -c1-220; grep "fallo\|error\|aviso" $o.log | grep -v " 0 avisos" | head -${E:-8} | cut -c1-220
python tools/junta.py $o.png ${COL:-5} ${ESC:-0.33} $(ls ${o}_*a.bmp | head -${H:-40})
