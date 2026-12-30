# pow_eval.py METER.csv STAMPED.log : mean power per step, first 3 s and last second left out
import sys
m=[tuple(map(float,l.split(',')[:4])) for l in open(sys.argv[1]) if l[:1].isdigit()]; b=None
for l in open(sys.argv[2]):
    w=l.split()
    if len(w)<3: continue
    if w[1]=='BEGIN': b=float(w[0]); st=w[6]
    if w[1]=='FIN' and b:
        p=[x[3] for x in m if b+3<=x[0]<=float(w[0])-1]; its=w[w.index('it/s')-1] if 'it/s' in w else '-'
        if p: print(w[2],w[3],w[4],'%.0f mW'%(sum(p)/len(p)),'n=%d min %.0f max %.0f'%(len(p),min(p),max(p)),'it/s',its,'end',w[5],'cur',w[7],st)
