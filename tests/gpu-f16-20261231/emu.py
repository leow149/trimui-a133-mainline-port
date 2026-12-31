# emu.py LISTING(.gz) PICTURES INDEX: executes the final NIR of a branch-free shader (all F16SOP and simple F32) and compares it with the picture
import sys,re,gzip,numpy as np
s=(gzip.open if sys.argv[1].endswith('gz') else open)(sys.argv[1],'rt').read(); q=s[[m.start() for m in re.finditer('after pco_postprocess_nir',s) if 'f16sop_pco' in s[m.start():].split('shader ir before')[0]][-1]:]; q=q[:q.index('shader ir before')]; q=q[q.index('impl main'):]
yy,xx=np.mgrid[0:256,0:256]; uv=np.stack([(xx+.5)/128-1,(yy+.5)/128-1],-1).reshape(-1,2).astype(np.float32); N=65536; V={}
SEL={0:(0,0),1:(0,1),10:(1,0),11:(1,1),3:(2,0),4:(2,1),5:(3,0),6:(3,1),12:(4,0),13:(4,1),16:(5,0),17:(5,1),18:(0,2),2:(1,2),19:(2,2),20:(3,2),7:(4,2),8:(5,2)}
def g(t):
    t=t.split()[0].strip(','); n,c=(t.split('.')+['x'])[:2]; return V[n][:,'xyzw'.index(c)]
def half(d,h): return ((d>>(16*h))&0xffff).astype(np.uint16).view(np.float16).astype(np.float32)
f=lambda d:d.view(np.float32); u=lambda x:np.asarray(x,np.float32).view(np.uint32)
F={'fmul':lambda a,b:a*b,'fadd':lambda a,b:a+b,'ffma':lambda a,b,c:a*b+c,'fmax':np.maximum,'fmin':np.minimum,'fneg':lambda a:-a,'fsat':lambda a:np.clip(a,0,1)}; out=None
for l in q.split('\n'):
    l=re.sub(r'\s*//.*','',l.strip()); m=re.match(r'(32(?:x\d+)?|1) +(%\d+) = (.*)$',l)
    if not m:
        if 'store_output' in l: out=g(re.search(r'\((%\d+)',l)[1])
        continue
    n,e=m[2],m[3]
    if 'load_const' in e: V[n]=np.full((N,1),int(re.search(r'0x([0-9a-f]+)',e)[1],16),np.uint32)
    elif 'load_interp' in e: V[n]=u(uv).copy()
    elif 'undefined' in e or 'bary' in e: V[n]=np.zeros((N,2),np.uint32)
    elif e.startswith('mov '): V[n]=g(e[4:])[:,None].copy()
    elif '@unpack' in e: d=g(re.search(r'\((%\S+?)\)',e)[1]); V[n]=np.stack([u(half(d,0)),u(half(d,1))],1)
    elif '@f16sop' in e:
        S=[g(x) for x in re.search(r'\((.*?)\) \(sop',e)[1].split(', ')]; M=[int(x)&0xffffffff for x in re.search(r'sop_a_pco=(-?\d+), sop_b_pco=(-?\d+), sop_c_pco=(-?\d+)',e).groups()]; R=[]
        for c in range(4):
            o=[]
            for k in range(3):
                v=M[k]>>(8*c)&255; w=v&31
                x=np.zeros(N,np.float32) if w==9 else (f(S[SEL[w][0]].copy()) if SEL[w][1]==2 else half(S[SEL[w][0]],SEL[w][1]))
                if v&128: x=1-x if k==0 else -x
                o.append(x)
            r=o[0]*o[1]+o[2]
            if M[2]>>(8*c)&64: r=np.clip(r,0,1)
            R.append(r)
        if m[1]=='32': V[n]=sum(((np.floor(np.clip(r,0,1)*255+.5)).astype(np.uint32)<<(8*c)) for c,r in enumerate(R))[:,None]
        else: h=[r.astype(np.float16).view(np.uint16).astype(np.uint32) for r in R]; V[n]=np.stack([h[0]|h[1]<<16,h[2]|h[3]<<16],1)
    else:
        op,a=e.split(' ',1); op=op.strip('!~'); 
        if op not in F: print('no',op); sys.exit()
        V[n]=u(F[op](*[f(g(x).copy()) for x in a.split(', ')]))[:,None]
got=np.fromfile(sys.argv[2],np.uint8).reshape(-1,N,4)[int(sys.argv[3])].astype(int); ex=np.stack([(out>>(8*c))&255 for c in range(4)],1).astype(int); ref=np.fromfile(sys.argv[2].replace('m1','m0'),np.uint8).reshape(-1,N,4)[int(sys.argv[3])].astype(int)
print('emulated vs chip F16: max',abs(ex-got).max(),(abs(ex-got)>4).mean(0).round(2),'| emulated vs chip F32: max',abs(ex-ref).max(),(abs(ex-ref)>4).mean(0).round(2))
