import numpy as np,glob
F=sorted(glob.glob('min/*')); a,b=[np.fromfile('pic/%s/min'%m,np.uint8).reshape(-1,65536,4).astype(int) for m in('m0','m1')]; seen=set()
for i,f in enumerate(F):
    n,k=f[4:-5].split('-'); d=abs(a[i]-b[i]); p=(d.max(1)>8).mean()
    if p>.02 and n not in seen:
        seen.add(n); q=d.max(1).argmax(); S=open(f).read().split('\n'); print(f,'%.0f%%'%(p*100),'channels',(d>8).mean(0).round(2),a[i][q],b[i][q]); print('   ',[l for l in S if l.startswith('vec4 v%d='%int(k)) or l.startswith('if') and 'v%d='%int(k) in l])
