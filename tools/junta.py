# Une capturas en una hoja: python junta.py salida.png columnas escala foto...
import sys
from PIL import Image,ImageDraw
c=int(sys.argv[2]);e=float(sys.argv[3]);F=sys.argv[4:]
I=[Image.open(f).convert('RGB') for f in F];w,h=int(I[0].width*e),int(I[0].height*e)
S=Image.new('RGB',(c*(w+4),-(-len(I)//c)*(h+14)));D=ImageDraw.Draw(S)
for k,(f,i) in enumerate(zip(F,I)):
    x,y=k%c*(w+4),k//c*(h+14);S.paste(i.resize((w,h),Image.LANCZOS),(x,y+12));D.text((x,y),f.replace('\\','/').split('/')[-1],fill=(255,255,0))
S.save(sys.argv[1])
