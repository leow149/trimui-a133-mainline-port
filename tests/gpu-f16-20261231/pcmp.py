# pcmp.py A B: compare the pictures of two runs
import numpy as np,sys,os
A,B=sys.argv[1:3]
for t in sorted(os.listdir(A)):
    if t.endswith('.txt') or not os.path.exists(B+'/'+t): continue
    a,b=[np.fromfile(x+'/'+t,np.uint8) for x in(A,B)]
    if a.size!=b.size or a.size<262144: print(t,'SIZES',a.size,b.size); continue
    n=a.size//262144; a,b=[x[:n*262144].reshape(n,-1,4).astype(int) for x in(a,b)]; d=abs(a-b).max(2)
    bad=sorted(((int((x>8).sum()),i,int(x.max())) for i,x in enumerate(d) if (x>8).any()),reverse=True)
    print('%-10s %3d pictures, identical %3d, max diff <=2: %3d, with pixels off by more than 8: %d %s'%(t,n,sum(not x.any() for x in d),sum(x.max()<=2 for x in d),len(bad),[(i,'%.2f%%'%(c/655.36)) for c,i,m in bad[:12]]))
