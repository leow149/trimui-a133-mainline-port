import numpy as np,itertools,glob
yy,xx=np.mgrid[0:256,0:256]; pick=np.random.RandomState(1).choice(65536,3000,replace=False); X=((xx+.5)/128-1).ravel()[pick]; Y=((yy+.5)/128-1).ravel()[pick]
a=np.stack([X*.5+.5,Y*.5+.5,Y*.25+.5,X*.25+.5]); b=a[::-1]; c=a*b+a; d=a*b-b*.5; N={}
for n,v in(('a',a),('c',c),('d',d)): N.update({n+'xyzw'[k]:v[k] for k in range(4)})
N['0']=0*X; N['1']=0*X+1; N['p']=a[0]*a[3]; N['q']=a[1]*a[2]; N['.5']=0*X+.5
F=sorted(glob.glob('min/*')); P=np.fromfile('pic/m1/min',np.uint8).reshape(-1,65536,4)
for t,sc,of,want in(('e2',.3,.3,'c*d+a'),('e5',.2,.3,'c*a+d')):
    p=P[F.index('min/%s.frag'%t)][pick].astype(float)
    for k in range(4):
        r=[]
        g=p[:,k]; ok=(g>0)&(g<255)
        for (i,u),(j,v) in itertools.combinations_with_replacement(N.items(),2):
            for w,z in N.items():
                for s in(1,-1):
                    e=np.abs(((s*u*v+z)*sc+of)*255-g)[ok]; r.append((np.percentile(e,99),e.mean(),'%s%s*%s+%s'%('-' if s<0 else '',i,j,w)))
        r.sort(); print(t,want,'xyzw'[k],[(round(x[0],1),x[2]) for x in r[:3]])
