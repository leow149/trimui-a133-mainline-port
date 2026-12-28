import sys,collections,statistics as st
R=[list(map(int,l.split())) for l in open(sys.argv[1]) if len(l.split())==7]
T=R[-1][1]-int(float(sys.argv[2])*1e9); R=[r for r in R if r[1]>T and r[2]]
span=(max(r[2] for r in R)-min(r[1] for r in R))/1e9
g=[r for r in R if r[0]==0]; f=[r for r in R if r[0]==1]
# pair fragment with the last geometry job for the same target set submitted at or before it
def durs(js,dep):
    out=[]; prev=0
    for r in js:
        s=max(prev,r[1],dep(r)); out.append((r,(r[2]-s)/1e6)); prev=max(prev,r[2])
    return out
G=durs(g,lambda r:0); ge={}
F=[];prev=0;gi=0;last={}
gs=sorted(g,key=lambda r:r[1])
for r in f:
    while gi<len(gs) and gs[gi][1]<=r[1]+2000000 and gs[gi][2]<=r[2]: last[gs[gi][3]]=gs[gi][2]; gi+=1
    s=max(prev,r[1],last.get(r[3],0)); F.append((r,(r[2]-s)/1e6)); prev=max(prev,r[2])
for n,X in (('geometry',G),('pixels',F)):
    c=collections.defaultdict(list)
    for r,d in X: c[(r[4],r[5],r[3])].append(d)
    print(n,'busy %.0f%%'%(sum(d for _,d in X)/span/10))
    for k,v in sorted(c.items(),key=lambda x:-sum(x[1])): print('  %dx%d set %d: %.1f/s  median %.2f  p90 %.2f ms  share of time %.1f%%'%(*k,len(v)/span,st.median(v),sorted(v)[int(len(v)*.9)],sum(v)/span/10))
print('one second'); 
t0=F[len(F)//2][0][1]
for r,d in [x for x in F+G if t0<x[0][1]<t0+130e6 or 0]: pass
for r,d in sorted([x for x in F+G if t0<=x[0][1]<t0+130e6],key=lambda x:x[0][1]): print('  %7.2f %s %dx%d set %d  dur %.2f done %.2f'%((r[1]-t0)/1e6,'GP?'[r[0]],r[4],r[5],r[3],d,(r[2]-t0)/1e6))
