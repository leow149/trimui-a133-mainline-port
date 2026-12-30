import re,collections,sys
d=collections.defaultdict(lambda:collections.defaultdict(list)); f=None
for l in open(sys.argv[1]):
    if l[0]=='#': print(l.strip()); f=int(l.split()[1]); continue
    m=re.match(r'(.{22})\s+([\d.]+) (\S+)',l)
    if m: d[m[1].strip()+' '+m[3]][f].append(float(m[2]))
fs=sorted({f for v in d.values() for f in v}); print('%-32s'%'',*['%9d'%f for f in fs],'  top/696  spread')
for k,v in d.items():
    a={f:sum(v[f])/len(v[f]) for f in fs if v[f]}; print('%-32s'%k,*['%9.2f'%a.get(f,0) for f in fs],'  %+.1f %%'%(100*(a[fs[-1]]/a.get(696,a[fs[0]])-1)),'  %.1f %%'%max(100*(max(x)/min(x)-1) for x in v.values()))
