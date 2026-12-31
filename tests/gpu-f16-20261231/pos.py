import sys,re,glob
for f in sorted(glob.glob('*.lst')):
    s=open(f).read(); i=s.rindex('shader binary after'); t=s[i:]; b=bytes(int(x,16) for l in re.findall(r'^[0-9A-F]{6}  (.*)$',t,re.M) for x in l.split()); m=s[s.rindex('func ENTRY main'):i]
    p=0; out=[]
    k=0
    while True:
        m=re.search(rb'[\x30-\x3f][\x86\x8a][\x00\x80]\x94',b[k:])
        if not m: break
        p=k+m.start(); n=(b[p]&15)*2; out.append('%03x+%d%s'%(p,n,'*' if p//64!=(p+n-1)//64 else '')); k=p+4
    print(f[:-4],' '.join(out))
