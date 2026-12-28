#!/bin/bash
# Mismo recorrido con el atajo del suelo inclinado y sin el: el estado del juego y las imagenes tienen que coincidir. Uso: compara_suelo.sh data.win
cd "$(dirname "$0")/.."; export PATH=/c/msys64/ucrt64/bin:$PATH; G="60=ABA:4*5/20,200=CUAD:4,600=CUAD:3*16/40,1300=IZQ:7500,1310=CUAD:3*85/90,1350=CRUZ:3*85/90,1330=ARR:3*85/90"; T=work/cmp_$(date +%s); mkdir -p $T/a $T/b
for x in a b; do ( [ $x = b ] && export RM_SIN=object95; export RM_HUELLA=8 RM_HUELLA_OBJ=1 SDL_AUDIODRIVER=dummy RM_PARTIDAS=$T/$x; timeout 170 build/pc/musgo.exe "$1" --pasos 4200 --hasta 2595 --sonido 1 --lugares 2600,24 --cada 24 --capdesde 2600 --captura $T/$x/c --mando "$G" > $T/$x/log.txt 2>&1 ) & done; wait
python - $T <<'P'
import re,collections,glob,sys,numpy as np
from PIL import Image
T=sys.argv[1]
def L(x): return {int(m[1]):dict(t.split(':') for t in m[2].split()) for m in re.finditer(r'\[huella\] (\d+) sala.*?objetos \w+(.*)',open(f'{T}/{x}/log.txt',encoding='utf8',errors='replace').read())}
a,b=L('a'),L('b'); c=collections.OrderedDict(); print(len(a),len(b),'huellas')
for p in sorted(a):
    for o in set(a[p])|set(b.get(p,{})):
        if a[p].get(o)!=b.get(p,{}).get(o): c.setdefault(o,[]).append(p)
for o in list(c)[:20]: print(o,len(c[o]),c[o][:4])
n=0; mal=[]
for f in sorted(glob.glob(T+'/a/c_*.bmp')):
    x=np.asarray(Image.open(f)).astype(int); y=np.asarray(Image.open(f.replace('/a','/b',1))).astype(int); n+=1; d=(x!=y).any(2).sum()
    if d: mal.append((f[-10:],int(d)))
print(n,'imagenes',len(mal),'distintas',mal[:8])
P
