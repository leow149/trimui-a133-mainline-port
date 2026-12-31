# soft.py: calculate glcrc's mediump shaders on the computer in F32 and F16 (nearest, truncating) and compare with the chip's pictures
import numpy as np,re,sys
np.seterr(all='ignore'); f16,f32=np.float16,np.float32
yy,xx=np.mgrid[0:256,0:256]; ux=((xx+.5)/256).ravel().astype(f32); uy=((yy+.5)/256).ravel().astype(f32)
def tr(x):
    r=x.astype(f16); up=np.abs(r.astype(f32))>np.abs(x); return np.where(up,np.nextafter(r,f16(0)),r).astype(f32)
Q={'F32':lambda x:x.astype(f32),'F16':lambda x:x.astype(f16).astype(f32),'F16t':tr}
class N:
    def __init__(s,v): s.v=v
def run(src,q):
    q=Q[q]; V={}
    w=lambda x:x if isinstance(x,N) else N(q(np.full(65536,x,f32)))
    N.__add__=lambda a,b:N(q(a.v+w(b).v)); N.__radd__=lambda a,b:w(b)+a; N.__sub__=lambda a,b:N(q(a.v-w(b).v)); N.__rsub__=lambda a,b:w(b)-a
    N.__mul__=lambda a,b:N(q(a.v*w(b).v)); N.__rmul__=N.__mul__; N.__truediv__=lambda a,b:a*N(q(f32(1)/w(b).v)); N.__neg__=lambda a:N(-a.v)
    G={'abs':lambda a:N(np.abs(w(a).v)),'fract':lambda a:N(q(w(a).v-np.floor(w(a).v))),'max':lambda a,b:N(np.maximum(w(a).v,w(b).v)),'clamp':lambda a,b,c:N(np.clip(w(a).v,w(b).v,w(c).v)),
       'ux':N(q(ux)),'uy':N(q(uy)),'kx':w(.5),'ky':w(0.),'kz':w(1.),'kw':w(.01),'vec4':lambda *a:N4(a)}
    class N4:
        def __init__(s,a): s.a=[w(x) for x in a]
        def __mul__(s,b): return N4([x*b for x in s.a])
    A=G['abs']; G['abs']=lambda a:N4([A(x) for x in a.a]) if isinstance(a,N4) else A(a); FR=G['fract']; G['fract']=lambda a:N4([FR(x) for x in a.a]) if isinstance(a,N4) else FR(a)
    b=src[src.index('float v0'):src.index('gl_Frag')].replace('float ','').replace('uv.','u').replace('k.','k'); i=b.index(';'); b=b[:i].replace(',v',';v')+b[i:]
    for s in b.split(';'):
        if not s.strip(): continue
        exec(re.sub(r'\+-','-',s.strip()),G); v=s.strip().split('=')[0]
        if v!='o': G[v]=w(G[v])
    return np.stack([np.floor(np.clip(np.nan_to_num(x.v),0,1)*255+.5) for x in G['o'].a],1).astype(np.uint8)
P={d:np.memmap('pic/%s/mp-glcrc'%d,np.uint8,'r') for d in('old','mp0','mp1')}; c=lambda x,y:float((np.minimum(x-y,y-x).max(1)>8).mean())
S={int(l.split()[1]):l for l in open('src.txt')}; T=[]
for i in range(int(sys.argv[1]),int(sys.argv[2])):
    E={q:run(S[i],q) for q in Q}; p={d:P[d][i*262144:(i+1)*262144].reshape(-1,4) for d in P}
    T.append((i,c(E['F32'],p['old']),c(E['F16'],E['F32']),c(E['F16t'],E['F32']),c(p['mp1'],p['old']),min(c(E['F16'],p['mp1']),c(E['F16t'],p['mp1']))))
for t in T: print('%3d %.3f | %.3f %.3f | %.3f | %.3f'%t)
