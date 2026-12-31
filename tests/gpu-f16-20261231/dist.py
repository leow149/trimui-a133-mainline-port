import gzip,re
S=gzip.open('bins.lst.gz','rt').read().split('END\n'); bad={16,34,43,46,52,75,83,89,92,93,97,98}
SL={0:0,1:0,10:1,11:1,3:2,4:2,5:3,6:3,12:4,13:4,16:5,17:5,18:0,2:1,19:2,20:3,7:4,8:5}
def regs(t):
    r=set()
    for m in re.finditer(r'\br(\d+)(?:\.\.(\d+))?',t): r|=set(range(int(m[1]),int(m[2] or m[1])+1))
    return r
cnt={}; und=[]; uninit=[]; same={}
for i,s in enumerate(S[:100]):
    P=[l[l.index('{')+1:l.rindex('}')] for l in s.split('\n') if l.startswith('P ')]; wr=set(); f=set()
    last={}
    for n,l in enumerate(P):
        m=re.search(r'(^| ; |; )(w0 = .*)$',l); dst=regs(m[2]) if m else set(); srct=l[:m.start()] if m else l; src=regs(srct.split(' p0:')[0])
        for r in src:
            if r not in wr: uninit.append((i,n,r))
            if r in last: f.add(('dist %d'%min(n-last[r][0],4),'sop' if 'f16sop' in l else 'unpck' if 'unpck' in l else 'other'))
        if 'f16sop' in l:
            sl={int(x) for x in re.findall(r's(\d) = ',srct)}; M=[int(x) for x in re.search(r'sop_a(\d+)sop_b(\d+)sop_c(\d+)',l).groups()]
            for x in M:
                for c in range(4):
                    w=x>>(8*c)&31
                    if w!=9 and SL.get(w,9) not in sl: und.append((i,n,w))
            if dst&src: f.add(('dst=src','s'+','.join(sorted(k for k in re.findall(r's(\d) = r(?:%s)\b'%'|'.join(map(str,dst&src)),srct)))))
        for r in dst: last.pop(r,None); wr.add(r)
        if 'f16sop' in l:
            for r in dst: last[r]=(n,)
    for x in f: cnt.setdefault(x,[0,0])[i in bad]+=1
print('undefined slots',und[:5],'uninitialised',[u for u in uninit if u[0] in bad][:6],len({u[0] for u in uninit}))
for x in sorted(cnt): print(x,'good',cnt[x][0],'varying',cnt[x][1])
