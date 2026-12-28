import gzip,re,sys
from collections import Counter
def q(v,p): v=sorted(v); return v[int(len(v)*p)] if v else 0
for m in sys.argv[1:]:
    att={};ev=[];rel=[];pres=[];disc=0;sync=0
    L=gzip.open('wl%s.gz'%m,'rt',errors='replace').read().splitlines()
    rows=[]
    for l in L:
        x=re.match(r'\[(\d+):(\d+):(\d+\.\d+)\]\s*(.*)',l)
        if x: rows.append((int(x[1])*3600+int(x[2])*60+float(x[3]),x[4]))
    end=rows[-1][0]; rows=[r for r in rows if end-24<r[0]<end-4]
    c=Counter(re.sub(r'#\d+','',r[1].split('(')[0]) for r in rows); print(m,c.most_common(14))
    A=[];hold=[]
    for t,s in rows:
        a=re.search(r'attach\(wl_buffer#(\d+)',s)
        if a: A.append(t); att[a[1]]=t
        r=re.search(r'wl_buffer#(\d+)\.release',s)
        if r and r[1] in att: hold.append((t-att.pop(r[1]))*1e3)
    d=[(b-a)*1e3 for a,b in zip(A,A[1:])]
    print(' presents/s %.1f  interval ms p10 %.1f p50 %.1f p90 %.1f p99 %.1f'%(len(A)/20,*[q(d,p) for p in(.1,.5,.9,.99)]),' hold ms p10 %.1f p50 %.1f p90 %.1f'%tuple(q(hold,p) for p in(.1,.5,.9)))
    print(' hist',sorted(Counter(int(x//4)*4 for x in d).items()))
