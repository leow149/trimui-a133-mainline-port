import sys,re
from collections import Counter,defaultdict
S=[];cur=None
for l in open(sys.argv[1],errors='replace'):
    if l[0] not in ' \t\n':
        m=re.match(r'(.+?)\s+(\d+)\s+([\d.]+):',l)
        if m: cur=(m[1],int(m[2]),float(m[3]),[]); S.append(cur)
    elif cur and l.strip():
        m=re.match(r'\s*[0-9a-f]+ (.+) \((.*?)\)',l)
        if m: cur[3].append((m[1].split('+')[0],m[2].split('/')[-1]))
t0=S[0][2]; b=defaultdict(Counter)
for c,t,ts,st in S: b[int((ts-t0)*5)][c]+=1
for k in sorted(b): print('%.1f'%(k/5),' '.join('%s:%d'%x for x in b[k].most_common(6)))
if len(sys.argv)>3:
    a,z=map(float,sys.argv[2:4]); P=[s for s in S if a<=s[2]-t0<z]; n=len(P)
    print(n,'samples'); 
    for name,key in(('self',lambda s:s[0]+' '+s[3][0][1]+' '+s[3][0][0] if s[3] else '?'),('dso',lambda s:s[0]+' '+s[3][0][1] if s[3] else '?')):
        print('--',name); [print('%5.1f%% %s'%(100*v/n,k)) for k,v in Counter(map(key,P)).most_common(22)]
    print('-- anywhere in the stack'); c=Counter()
    for s in P: c.update({s[0]+' '+f+' '+d for f,d in s[3] if f!='[unknown]'})
    [print('%5.1f%% %s'%(100*v/n,k)) for k,v in c.most_common(40)]
