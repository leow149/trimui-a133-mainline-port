# circ.py TEST: shares of wrong pixels, differences taken modulo 256 because these shaders end with fract()
import numpy as np,sys
t=sys.argv[1]; P=[np.memmap('pic/%s/%s'%(d,t),np.uint8,'r') for d in('old','mp0','mp1')]; n=min(p.size for p in P)//262144; r=[]
for i in range(n):
    a,b,c=[p[i*262144:(i+1)*262144:].reshape(-1,4) for p in P]; f=lambda x,y:np.minimum(x-y,y-x).max(1)
    x,y=f(a,b),f(b,c); r.append(((x>8).mean(),(y>8).mean(),np.median(x),np.median(y),i))
print(t,'share F32/none, none/F16SOP, medians'); [print('  %3d %.3f %.3f %3d %3d'%(a[4],*a[:4])) for a in sorted(r,key=lambda a:a[0]-a[1])[:9]]
