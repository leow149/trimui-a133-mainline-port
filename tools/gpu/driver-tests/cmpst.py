import sys,statistics as st
def rd(p):
    S=[];B=[]
    for l in open(p):
        f=l.split()
        if l[0]=='S': S.append((float(f[1]),' '.join(f[2:])))
        elif l[0]=='B': B.append((f[1],f[3],[float(x) for x in f[6:9]]))
    return S,B
s,sb=rd('/home/user/claude/rocknix_a133_port/gpu-test-20261227/stock-lists/time-stock.txt'); o,ob=rd(sys.argv[1])
r=sorted(((b[0]/a[0],i,a[0],b[0],a[1]) for i,(a,b) in enumerate(zip(s,o))),reverse=True)
q=[x[0] for x in r]; print('shaders: stock sum %.1f ours %.1f; ratio median %.2f; faster than stock %d, within 10%% %d, slower %d of %d'%(sum(x[0] for x in s),sum(x[0] for x in o),st.median(q),sum(x<1 for x in q),sum(1<=x<=1.1 for x in q),sum(x>1.1 for x in q),len(q)))
for x in r[:int(sys.argv[2])]: print('%.2f #%d %.2f %.2f %s'%(x[0],x[1],x[2],x[3],x[4][:110]))
print('blend 9 layers ratio', ' '.join('%s/%s %.2f'%(a[0],a[1],b[2][2]/a[2][2]) for a,b in zip(sb,ob)))
