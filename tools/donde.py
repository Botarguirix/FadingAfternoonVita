# En que codigos se llama a una funcion del juego. Uso: python donde.py data.win funcion [funcion...]
import sys,struct
import gmdis as g
fs=sys.argv[2:]; L=[]
for e in g.lista('CODE'):
    p=e+12+g.s32(e+12)+g.u(e+16); L.append((p,p+g.u(e+4),g.S(g.u(e)),e))
for a,(k,i) in g.ref.items():
    if k=='f' and g.F[i][0] in fs:
        print(g.F[i][0],[(n,hex(a-p)) for p,f,n,e in L if p<=a<f] or hex(a))
