import sys,glob,os,re,collections
sys.path.insert(0,'.'); D=sys.argv[1]; sys.argv=['x',D]
import fwan
C=collections.defaultdict(list)
for f in glob.glob(D+'/*.*'):
    b=os.path.basename(f)
    if not re.match(r'[\d.]+$',b): continue
    u=float(b.split('.',1)[1]); p,q=int((u-.15)/2)%5,int((u+.4)/2)%5
    if p!=q: continue
    L=sorted((j[2]-j[1])*fwan.U for j in fwan.parse(f)[0] if j[0]=='3D')[-8:]; C[p]+=[round(x,1) for x in L if x>5]
for p in sorted(C): c=collections.Counter(C[p]); print('phase',p,sorted(c.items(),key=lambda x:-x[1])[:8])
