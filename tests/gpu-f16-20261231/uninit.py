# uninit.py LISTING.gz: registers read before anything wrote them (in program order), preamble and main part
import gzip,re,sys
s=gzip.open(sys.argv[1],'rt').read(); i=s.rindex('shader ir after passes'); t=s[i:]; b=t.index('func ENTRY')
shw=set()
for name,p in(('PRE',t[t.index('func PREAMBLE'):b]),('MAIN',t[b:])):
    wr=set(); L=p.split('\n'); print(name,L[0][:120])
    for n,l in enumerate(L):
        if '{ ' not in l or 'p0' not in l: continue
        m=re.search(r'[;,] ?(w0 = .*?) ?\}',l); d=m[1] if m else ''; src=l[:m.start()] if m else l
        ex=lambda t,k:{(k,x) for a in re.finditer(r'\b%s(\d+)(?:\.\.(\d+))?'%k,t) for x in range(int(a[1]),int(a[2] or a[1])+1)}
        for k in('r','sh'):
            for x in sorted(ex(src,k)-wr):
                if k=='sh' and (name=='MAIN' and x in shw or x[1]>=48): continue
                print('  read before write',x,re.sub(r'\s+',' ',l)[:200])
                wr.add(x)
            wr|=ex(d,k)
        # patterns that write through other syntax
    if name=='PRE': shw={x for x in wr if x[0]=='sh'}
    print('  sh written:',sorted(x[1] for x in shw)[:70])
