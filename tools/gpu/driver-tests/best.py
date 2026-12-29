# best.py OUT IN...: line-wise best (smallest) times of several glbin3 runs
import sys
L=[open(p).read().split('\n') for p in sys.argv[2:]]; out=[]
for ls in zip(*L):
    f=[l.split() for l in ls]
    if ls[0][:1]=='S': k=min(range(len(f)),key=lambda i:float(f[i][1])); out.append(ls[k])
    elif ls[0][:1]=='B': g=f[0][:]; g[6:9]=['%.2f'%min(float(x[c]) for x in f) for c in(6,7,8)]; out.append(' '.join(g))
open(sys.argv[1],'w').write('\n'.join(out)+'\n')
