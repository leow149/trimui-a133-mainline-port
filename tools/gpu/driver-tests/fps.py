# fps.py LABEL...: frames shown per second over time, from perfkit's vb.txt
import sys,glob
for l in sys.argv[1:]:
    D=sorted(glob.glob('/home/user/claude/rocknix_a133_port/port-update/tools/perfkit/results/*-'+l))[-1]; T=[];last=None;t0=None
    for x in open(D+'/vb.txt'):
        w=x.split()
        try: t=int(w[1])*1000;fb=w[4]
        except Exception: continue
        t0=t0 or t
        if fb!=last: T.append((t-t0)/1e9); last=fb
    n=int(T[-1]); c=[0]*(n+1)
    for t in T: c[int(t)]+=1
    print(l,len(c),'s, below 45:',sum(x<45 for x in c[1:-1]),'\n  ',' '.join(map(str,c)))
