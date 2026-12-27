# jobs.py JOBLOG T0 T1: the render jobs recorded between two times (s since boot), with their draws grouped
import sys,re,collections
t0,t1=float(sys.argv[2]),float(sys.argv[3]); pipe={}; draws=collections.defaultdict(list)
for l in open(sys.argv[1],errors='replace'):
    w=l.split()
    if not w: continue
    if w[0]=='PIPE': pipe.setdefault(w[1],{})[w[2]]=(w[3][:10],int(w[5]))
    elif w[0]=='DRAW': draws[w[1]].append(w)
    elif w[0]=='JOB':
        d=draws.pop(w[2],[])
        if t0<=float(w[1])<=t1:
            print(w[1],' '.join(w[3:]))
            c=collections.OrderedDict()
            for x in d: k=(x[3],' '.join(x[8:])); c.setdefault(k,[0,0]); c[k][0]+=1; c[k][1]+=int(x[5])
            for (p,s),(n,v) in c.items(): print('      %3dx n=%-5d fs %s  %s'%(n,v,pipe.get(p,{}).get('fs') or pipe.get(p),s))
