import re,collections
def rd(*fs):
    d=collections.OrderedDict()
    for fn in fs:
        for l in (l for l in open(fn) if l[0]!="#"):
            m=re.match(r'(.{22})\s+([\d.]+) (\S+)',l)
            if m: d.setdefault(m[1].strip()+' '+m[3],[]).append(float(m[2]))
    return d
a,b=rd('m2-card.txt','m3.txt'),rd(__import__('sys').argv[1]); print('%-32s %9s %9s  change  (range at 792)'%('','792','new'))
for k in a: x,y=sum(a[k])/len(a[k]),sum(b[k])/len(b[k]) if k in b else 0; print('%-32s %9.2f %9.2f %+6.1f %%  %.1f %%'%(k,x,y,100*(y/x-1),100*(max(a[k])/min(a[k])-1)))
