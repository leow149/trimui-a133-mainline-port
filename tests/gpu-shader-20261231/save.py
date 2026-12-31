# save.py LISTING N...: upper limits of what better code could save in main (static): NaN checks, unpaired floats, copies
import re,sys
S=open(sys.argv[1],errors='replace').read().split('shader ir after passes:')[1:]
for n in map(int,sys.argv[2:]):
    s=S[n].split('shader ir before')[0]; m=re.findall(r'^\s*\d{4}: .*$',s[s.find('func ENTRY main'):],re.M); T=len(m)
    nan=sum('tst.f32.e.phase2end' in l for l in m)
    def f(l): return re.search(r'p0: f(mad|mul|add)\S* ',l) and 'p2' not in l
    single=[bool(f(l) and 'p1:' not in l) for l in m]
    # neighbours: two single float groups within 8 groups, the later one not reading what the earlier (or anything between) writes
    used=set(); pairs=0
    W=lambda l:set(re.findall(r'w\d = (r\d+)',l)); R=lambda l:set(re.findall(r's\d = (r\d+)',l))
    for i in range(T):
        if not single[i] or i in used: continue
        wr=set(W(m[i])); rd=R(m[i])
        for j in range(i+1,min(T,i+33)):
            if re.search(r'cnd|br\.|smp|wdf',m[j]): break
            if single[j] and j not in used and not(R(m[j])&wr) and not(W(m[j])&(rd|wr)): used|={i,j}; pairs+=1; break
            wr|=W(m[j]); rd|=R(m[j])
    mv=sum(bool(re.search(r'p0: mbyp ft0, s0;( p1: mbyp ft1, s3;)? w0',l)) for l in m)
    src=[len(set(re.findall(r's\d = (sh\d+|sc\d+|r\d+)',l))) for l,x in zip(m,single) if x]
    print('shader %d: %d groups | single floats %d, of these pairable by dependencies about %d pairs | NaN checks %d | plain copies %d'%(n,T,sum(single),pairs,nan,mv))
