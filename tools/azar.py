# Guion de botones al azar (repetible) para cazar errores: azar.py SEMILLA PASOS [desde]
import random,sys
r=random.Random(int(sys.argv[1]));t=int(sys.argv[3]) if len(sys.argv)>3 else 700;o=['330=CUAD:4','450=CUAD:4']
while t<int(sys.argv[2]):
    k=r.random()
    if k<.42: d=r.choice(['IZQ','DER']);n=r.randint(20,260);o.append(f'{t}={d}:{n}');t+=n+3
    elif k<.62: o.append(f'{t}=ARR:4');t+=r.randint(15,60)
    elif k<.84: o.append(f'{t}=CUAD:{r.choice([4,4,4,40])}');t+=r.randint(12,60)
    elif k<.92: o.append(f'{t}=CRUZ:4');t+=r.randint(12,60)
    elif k<.96: o.append(f'{t}=ABA:4');t+=r.randint(12,40)
    elif k<.97: o.append(f'{t}=START:4');o.append(f'{t+40}=START:4');t+=80
    else: o.append(f'{t}={r.choice(["L","R"])}:{r.choice([4,20])}');t+=40
print(','.join(o))
