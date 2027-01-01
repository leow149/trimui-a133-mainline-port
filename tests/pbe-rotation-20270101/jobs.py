import re,sys,collections
T=256/696.0; h=collections.Counter(); s=collections.Counter(); w=0; last=None; k=None
for fn in sys.argv[1:]:
    last=k=None
    for l in open(fn,errors='replace'):
        m=re.match(r'\[(\d+)\] : (Kick 3D|3D finished)',l)
        if not m: continue
        t=int(m[1])
        if last is not None and 0<=t-last<200000: w+=(t-last)*T
        last=t
        if m[2]=='Kick 3D': k=t
        elif k is not None:
            d=(t-k)*T/1000; b=round(d/2)*2; h[b]+=1; s[b]+=d; k=None
print('per second:',', '.join(f'~{b}ms x{h[b]*1e6/w:.1f} ({s[b]*1e5/w:.0f}%)' for b in sorted(h)))
