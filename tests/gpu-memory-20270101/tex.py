import sys,struct,collections
f=open(sys.argv[1],'rb'); f.seek(84); n,=struct.unpack('<I',f.read(4)); L=[]
for _ in range(n):
    l,=struct.unpack('<I',f.read(4)); p=f.read(l).rstrip(b'\0').decode(); o,s=struct.unpack('<2Q',f.read(16)); f.read(16); L.append((p,o,s))
T=[];F=collections.Counter()
for p,o,s in L:
    if p.endswith('.stex'):
        f.seek(o); d=f.read(20); w,wc,h,hc,fl,df=struct.unpack('<4s2H2H2I'.replace('4s2H2H2I','4xHHHHII'),d) if 0 else struct.unpack('<4xHHHHII',d)
        mip=bool(df&(1<<23)); px=w*h*(4/3 if mip else 1)*4; T.append((px,w,h,mip,df&0xfffff,df>>20,p)); F[(mip,df&0xff,df>>20)]+=1
T.sort(reverse=True); print(len(T),'textures, RGBA8 total MB: %.0f'%(sum(t[0] for t in T)/2**20), F.most_common(5))
for t in T[:12]: print('%.1f MB %dx%d mip=%s %s'%(t[0]/2**20,t[1],t[2],t[3],t[6][-70:]))
for lim in (1,4): print('>=%d MB:'%lim, sum(1 for t in T if t[0]>=lim*2**20), '%.0f MB'%(sum(t[0] for t in T if t[0]>=lim*2**20)/2**20))
print('4K-rounded MB %.0f'%(sum(-(-t[0]//4096)*4096 for t in T)/2**20))
p2=lambda x:1 if x<=1 else 1<<(x-1).bit_length()
pot=sum(p2(t[1])*p2(t[2])*4 for t in T)/2**20; print('power-of-two both: %.0f MB'%pot)
def al(x,a): return -(-x//a)*a
print('atlas candidates: small (<256k) %d'%sum(1 for t in T if t[0]<2**18))
for t in T[:3]: print(t[1],t[2],'->',p2(t[1]),p2(t[2]),'%.0f MB'%(p2(t[1])*p2(t[2])*4/2**20))
def cost(w,h,r=1.25,m=65536):
    a=p2(w)*p2(h)*4; l=al(w,8)*h*4; return l if a>m and a>r*l else a
print('mixed: %.0f MB, linear count %d'%(sum(cost(t[1],t[2]) for t in T)/2**20, sum(cost(t[1],t[2])<p2(t[1])*p2(t[2])*4 for t in T)))
