import re,sys,itertools,numpy as np
t=sys.argv[1]; pic=np.fromfile('pic/m1/min',np.uint8).reshape(-1,65536,4)[int(sys.argv[2])].astype(int)
yy,xx=np.mgrid[0:256,0:256]; X=((xx+.5)/128-1).ravel().astype(np.float32); Y=((yy+.5)/128-1).ravel().astype(np.float32)
s=open(t+'.lst').read(); s=s[s.rindex('func ENTRY main'):]; ins=[]
for l in s.split('\n'):
    m=re.search(r'imm32 ft0, ft1, s0, (\S+); w0 = (\w+)',l)
    if m: ins.append(('imm',m[2],int(m[1],16) if '0x' in m[1] else None)); continue
    m=re.search(r'\{ (.*?) p0: f16sopsop_a(\d+)sop_b(\d+)sop_c(\d+)(.*?) .*; (w0.*?) \}',l)
    if m: ins.append(('sop',dict(x.split(' = ') for x in m[1].split(', ')),[int(m[k]) for k in(2,3,4)],[x.split(' = ')[1] for x in m[6].split(', ')]))
SEL={0:(0,0),1:(0,1),10:(1,0),11:(1,1),3:(2,0),4:(2,1),5:(3,0),6:(3,1),12:(4,0),13:(4,1),16:(5,0),17:(5,1),18:(0,2),2:(1,2),19:(2,2),20:(3,2),7:(4,2),8:(5,2)}
half=lambda d,h:((d>>(16*h))&0xffff).astype(np.uint16).view(np.float16).astype(np.float32)
def run(over=None):
    R={'r0':X.view(np.uint32).copy(),'r1':Y.view(np.uint32).copy()}; n=0
    for i in ins:
        if i[0]=='imm': R[i[1]]=np.full(65536,i[2],np.uint32); continue
        S=dict(i[1]); 
        if over and over[0]==n: S.update(over[1])
        n+=1; r=[]
        for c in range(4):
            o=[]
            for k in range(3):
                v=i[2][k]>>(8*c)&255; w=v&31
                if w==9: x=np.zeros(65536,np.float32)
                else:
                    a,h=SEL[w]; d=R.get(S.get('s%d'%a,'r0'),R['r0']); x=d.view(np.float32) if h==2 else half(d,h)
                o.append((1-x if k==0 else -x) if v&128 else x)
            y=o[0]*o[1]+o[2]; r.append(np.clip(y,0,1) if i[2][2]>>(8*c)&64 else y)
        if i[3][0]=='po0': return np.stack([np.floor(x*255+.5) for x in r],1)
        h=[x.astype(np.float16).view(np.uint16).astype(np.uint32) for x in r]; R[i[3][0]]=h[0]|h[1]<<16
        if len(i[3])>1: R[i[3][1]]=h[2]|h[3]<<16
np.seterr(all='ignore'); err=lambda p:np.abs(p-pic).max(); print('as assumed:',err(run()))
ns=sum(i[0]=='sop' for i in ins); res=[]
for n in range(ns):
    S=[i for i in ins if i[0]=='sop'][n][1]; ks=list(S); rs=['r%d'%k for k in range(6)]
    for a in ks:
        for r in rs:
            if r==S[a]: continue
            try: res.append((err(run((n,{a:r}))),n,a,S[a],r))
            except KeyError: pass
    for p in itertools.permutations([S[k] for k in ks]): res.append((err(run((n,dict(zip(ks,p))))),n,'perm',str(S),str(p)))
res.sort(key=lambda x:x[0]); [print(x) for x in res[:4]]
