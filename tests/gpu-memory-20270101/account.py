#!/usr/bin/env python3
# account.py LOG: what the graphics memory of a run with PVR_MEM_LOG=1 is used for (XM/XB/XI lines of the test driver)
import sys,re,collections
mem={};obj={}
for l in open(sys.argv[1],errors='replace'):
    for m in re.finditer(r'X([MBI])([+-]) (0x[0-9a-f]+)(.*)',l):
        k,s,p,r=m.groups(); f=r.split()
        if k=='M':
            if s=='+': mem[p]=int(f[0])
            else:
                mem.pop(p,None)
                for o in [o for o,v in obj.items() if v[1]==p]: del obj[o]
        elif s=='-': obj.pop(p,None)
        elif len(f)>2: obj[p]=(k,f[0],int(f[1]),f[2:])
MB=lambda x:round(x/1048576,1)
print('allocated',MB(sum(mem.values())),'in',len(mem))
p2=lambda v:1<<(v-1).bit_length() if v>1 else 1
by=collections.defaultdict(list)
for o,v in obj.items(): by[v[1]].append(v)
c=collections.Counter();n=collections.Counter();big=[]
B={57:4,16:2,37:4,9:1,100:8,74:4,64:4}
for p,s in mem.items():
    used=0
    for k,_,z,f in by.get(p,[]):
        used+=z
        if k=='B': c['buffers']+=z;n['buffers']+=1; z>1<<20 and big.append((MB(z),'buffer usage '+f[0]))
        else:
            w,h=map(int,f[0].split('x')); lv=int(f[2]); fm=int(f[6]); b=B.get(fm,4)
            ex=sum(max(1,w>>i)*max(1,h>>i)*b for i in range(lv))*int(f[4])
            t='images with mipmaps' if lv>1 else 'images'
            c[t]+=min(ex,z);n[t]+=1;c[t+', padding']+=max(0,z-ex)
            if z>1<<20: big.append((MB(z),'image %s lv %d fmt %d ml %s exact %s'%(f[0],lv,fm,f[8],MB(ex))))
    key='unused rest of shared blocks' if s==2<<20 or len(by.get(p,[]))>1 else 'unused rest of own blocks' if p in by else 'blocks without an object'
    if p not in by: big.append((MB(s),'no object'))
    c[key]+=s-used if used<=s else 0; n[key]+=1
for k,v in c.most_common(): print('%8.1f MB %5d  %s'%(v/1048576,n[k],k))
for (z,d),k in sorted(collections.Counter(big).items(),key=lambda x:-x[0][0]*x[1])[:26]: print(k,'x',z,d)
