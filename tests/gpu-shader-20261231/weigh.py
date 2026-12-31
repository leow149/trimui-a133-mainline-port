import re,collections,sys
pipe={}; draws=collections.defaultdict(list); jobs=[]
for l in open(sys.argv[1],errors='replace'):
    w=l.split()
    try:
        if w[0]=='PIPE': pipe.setdefault(w[1],{})[w[2]]=(w[3][:12],int(w[5]),int(w[7]))
        elif w[0]=='DRAW': draws[w[1]].append(w)
        elif w[0]=='JOB': jobs.append((float(w[1]),' '.join(w[3:]),draws.pop(w[2],[])))
    except (IndexError,ValueError): pass
t1=jobs[-1][0]; J=[j for j in jobs if t1-40<j[0]<t1-3]; print(len(J),'jobs in 37 s')
for k,v in collections.Counter(re.sub(r' (surfaces|samples) \S+','',j[1]) for j in J).most_common(8): print(v,k)
big=[j for j in J if len(j[2])>30]; n=sorted(len(j[2]) for j in big); print(len(big),'big passes, draws median',n[len(n)//2] if n else 0)
c=collections.Counter(); st=collections.defaultdict(collections.Counter); tri=collections.Counter()
for j in big:
    for x in j[2]:
        p=pipe.get(x[3],{}); h=p.get('fs') or p.get('FS') or tuple(p); c[h]+=1; tri[h]+=int(x[5]); st[h][' '.join(x[8:22])]+=1
for h,k in tri.most_common(14): print(c[h],'draws',k//3,'tris',h,*('\n      %d %s'%(b,a) for a,b in st[h].most_common(2)))
