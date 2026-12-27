import numpy as np
a,c=[np.fromfile(f+'.bin',np.uint8).reshape(-1,256,256,4).astype(int) for f in 'ac']; n=0
for i in range(len(a)):
    d=abs(a[i]-c[i]).max(2); k=int((d>2).sum())
    if k: n+=1; print('fs%d geo%d st%d: %d px max %d'%(i//24,i//4%6,i%4,k,d.max())) if n<20 else 0
print(len(a),'pictures,',n,'differ, distinct pictures',len({x.tobytes() for x in c}))
