# Busca imagenes intermedias raras: saltos.py prefijo [x0 y0 x1 y1]. La intermedia (a) debe parecerse a los pasos vecinos (b)
import sys,glob
import numpy as np
from PIL import Image
p=sys.argv[1];c=tuple(map(int,sys.argv[2:6])) if len(sys.argv)>5 else (0,0,960,544)
f={int(x[-10:-5]):x for x in glob.glob(p+'_*b.bmp')}
L=lambda x:np.asarray(Image.open(x).convert('L').crop(c).resize(((c[2]-c[0])//4,(c[3]-c[1])//4),0),dtype=np.int16)
r=[];an=None
for n in sorted(f):
    b=L(f[n])
    if an is not None and n-1 in f:
        try: a=L(f[n][:-5]+'a.bmp')
        except OSError: an=b;continue
        lo=np.minimum(an,b);hi=np.maximum(an,b); fuera=np.maximum(np.maximum(lo-a,a-hi),0)
        r.append((float((fuera>40).mean()*100),n))
    an=b
r.sort(reverse=True);v=[x for x,_ in r]
print(f'{len(r)} intermedias; % de puntos ajenos a los dos pasos vecinos: mediana {np.median(v):.2f}, peores',[(n,round(x,2)) for x,n in r[:6]])
