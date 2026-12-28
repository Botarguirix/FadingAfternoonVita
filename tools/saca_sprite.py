# Saca a PNG el primer cuadro de unos dibujos del juego del usuario, solo para mirarlos (van a work/, nunca a git).
# Uso: python saca_sprite.py data.win carpeta numero|nombre...
import sys,bz2,struct,os
import gmdis as g
from PIL import Image
u=g.u;d=g.d;TX=g.lista('TXTR');PG={}
def qoi(n):
    if n in PG: return PG[n]
    p=u(TX[n]+24)if u(TX[n]+24)and d[u(TX[n]+24):][:0]==b''else 0
    for k in range(0,32,4):
        q=u(TX[n]+k)
        if 0<q<len(d) and d[q:q+4] in(b'2zoq',b'fioq',b'\x89PNG'): p=q;break
    else: raise SystemExit(f'lamina {n} no esta dentro de data.win')
    if d[p:p+4]==b'2zoq':
        c=8 if d[p+8:p+10]==b'BZ' else 12; b=bz2.BZ2Decompressor().decompress(d[p+c:p+c+40000000])
    else: b=d[p:p+40000000]
    w,h=struct.unpack_from('<HH',b,4); o=12; N=w*h; out=bytearray(N*4); ix=[(0,0,0,0)]*64; r=gg=bl=0;a=255; i=0
    while i<N:
        t=b[o];o+=1;run=1
        if t<0x40: r,gg,bl,a=ix[t]
        elif t<0x60: run=(t&31)+1
        elif t<0x80: run=((t&31)<<8|b[o])+33;o+=1
        else:
            if t<0xC0: r=r+(t>>4&3)-2&255;gg=gg+(t>>2&3)-2&255;bl=bl+(t&3)-2&255
            elif t<0xE0: v=t<<8|b[o];o+=1;r=r+(v>>8&31)-16&255;gg=gg+(v>>4&15)-8&255;bl=bl+(v&15)-8&255
            elif t<0xF0: v=t<<16|b[o]<<8|b[o+1];o+=2;r=r+(v>>15&31)-16&255;gg=gg+(v>>10&31)-16&255;bl=bl+(v>>5&31)-16&255;a=a+(v&31)-16&255
            else:
                if t&8: r=b[o];o+=1
                if t&4: gg=b[o];o+=1
                if t&2: bl=b[o];o+=1
                if t&1: a=b[o];o+=1
            ix[(r^gg^bl^a)&63]=(r,gg,bl,a)
        run=min(run,N-i);out[i*4:(i+run)*4]=bytes((r,gg,bl,a))*run;i+=run
    PG[n]=Image.frombytes('RGBA',(w,h),bytes(out));return PG[n]
if __name__=='__main__':
    L=g.lista('SPRT');os.makedirs(sys.argv[2],exist_ok=True)
    for q in sys.argv[3:]:
        for i,e in enumerate(L):
            n=g.S(u(e))
            if str(i)==q or n==q:
                o=e+56
                if g.s32(o)==-1: o+=20 if u(o+4)>=3 else 16 if u(o+4)>=2 else 12
                if g.s32(e+56)==-1:
                    v=u(e+60); o=e+56+12+8+(4 if v>=2 else 0)+(4 if v>=3 else 0)
                t=u(o+4);x,y,w,h,tx,ty,tw,th,bw,bh,pg=struct.unpack_from('<11H',d,t)
                im=Image.new('RGBA',(bw,bh));im.paste(qoi(pg).crop((x,y,x+w,y+h)),(tx,ty));f=f'{sys.argv[2]}/{i}_{n}.png';im.save(f);print(f,bw,bh,'lamina',pg)
