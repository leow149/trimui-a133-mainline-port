# fwan.py DIR [detail TIME]: GPU use from the firmware traces of fwcap.sh. Timer: 256 GPU clocks (696 MHz)
import sys,re,glob,os,collections
U=256/696.0/1000  # ms per tick
d=sys.argv[1]; pid={}
for l in open(d+'/pids'): a=l.split(); pid[a[0]]=a[1]
def parse(f):
    J=[];o={};t0=t1=None
    for l in open(f,errors='replace'):
        m=re.match(r'\[(\d+)\] : (.*)',l)
        if not m: continue
        t=int(m[1]); s=m[2]
        k=re.match(r'Kick (TA|3D|TDM|Compute|3D TQ)\b.*?FWCtx (0x\w+)',s)
        if k:
            p=re.search(r'PID:(\d+)',s); r=re.search(r'RTD (0x\w+)',s); pr=re.search(r'Partial render:(\d)',s)
            o[k[1]]=(t,p[1] if p else '?',r[1] if r else '',int(pr[1]) if pr else 0,k[2])
        else:
            e='TA' if s.startswith('TA finished') else '3D TQ' if s.startswith('3D Transfer') else '3D' if s.startswith('3D finished') else 'TDM' if s.startswith('TDM') and 'inish' in s else 'Compute' if s.startswith('Compute') and 'inish' in s else None
            if e and e in o:
                a=o.pop(e)
                if 0<=t-a[0]<200/U: J.append((e,a[0],t)+a[1:])
        t0=t if t0 is None else t0; t1=t
    return J,t0,t1
if __name__=='__main__':
    for f in sorted((x for x in glob.glob(d+'/*.*') if re.match(r'[\d.]+$',os.path.basename(x))),key=lambda x:float(os.path.basename(x).split('.')[0])):
        J,a,b=parse(f)
        if not J: print(os.path.basename(f),'nothing'); continue
        # a long gap means leftovers of an earlier trace: keep the last piece
        J.sort(key=lambda j:j[1]); c=0
        for i in range(1,len(J)):
            if J[i][1]-J[i-1][2]>40/U: c=i
        J=J[c:]; a=J[0][1]; b=max(j[2] for j in J); T=(b-a)*U
        ev=sorted([(j[1],1) for j in J]+[(j[2],-1) for j in J]); n=0;busy=0;last=a
        for t,x in ev:
            if n>0: busy+=t-last
            n+=x; last=t
        by=collections.defaultdict(lambda:[0,0.0])
        for j in J: k=(pid.get(j[3],j[3]),j[0]+('p' if j[5] else '')); by[k][0]+=1; by[k][1]+=(j[2]-j[1])*U
        print('%s: %.0f ms, GPU busy %.0f %% |'%(os.path.basename(f).split('.')[0],T,100*busy*U/T),'; '.join('%s %s %.0f/s %.2f ms each = %.0f %%'%(k[0],k[1],n/T*1000,s/n,100*s/T) for k,(n,s) in sorted(by.items())))
        if len(sys.argv)>3 and os.path.basename(f).split('.')[0]==sys.argv[3]:
            for j in J[-60:]: print('   %8.2f  %-6s %6.2f ms  %-12s rtd %s ctx %s%s'%((j[1]-a)*U,j[0],(j[2]-j[1])*U,pid.get(j[3],j[3]),j[4][-6:],j[6][-5:],' PARTIAL' if j[5] else ''))
