"""Genera las imagenes de la LiveArea y de la carga desde vita/arte (PNG de 8 bits, como pide la Vita)."""
from PIL import Image, ImageOps
A='vita/arte/'; S='vita/sce_sys/'; L=S+'livearea/contents/'
def abre(n): return Image.open(A+n).convert('RGB')
def guarda(im,ruta): im.quantize(256,method=Image.MEDIANCUT,dither=Image.FLOYDSTEINBERG).save(ruta)
def llena(im,t,c=(0.5,0.5)): return ImageOps.fit(im,t,Image.LANCZOS,centering=c)
guarda(llena(abre('icono.png'),(128,128)),S+'icon0.png')
guarda(llena(abre('portada.png'),(960,544)),S+'pic0.png')
guarda(llena(abre('fondo.png'),(840,500),(1.0,1.0)),L+'bg.png')
puerta=llena(abre('fondo.png').crop((60,40,620,356)),(280,158))
t=Image.open(A+'titulo.png').convert('RGBA'); t.thumbnail((250,142),Image.LANCZOS)
puerta.paste(t,((280-t.width)//2,(158-t.height)//2),t); guarda(puerta,L+'startup.png')
guarda(llena(abre('cielo.png'),(960,544)),'vita/carga/fondo.png')
