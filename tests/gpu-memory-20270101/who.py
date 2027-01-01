import subprocess,sys,time,collections,os
env=dict(os.environ,STEP="x"); arg=sys.argv[2:]
if sys.argv[1]=="stock": env["STOCK"]="1"
def cnt(): return subprocess.run("dmesg | grep -c 'Reset reason'",shell=True,capture_output=True,text=True).stdout.strip()
k=open("/dev/kmsg","rb",buffering=0); os.set_blocking(k.fileno(),False); os.lseek(k.fileno(),0,2)
p=subprocess.Popen(["unshare","-m","bash","npot.sh","more"]+arg,stdout=subprocess.PIPE,text=True,env=env); c=collections.Counter(); ex={}; tot=0
for l in p.stdout:
    n=0
    while 1:
        try: m=k.read(8192)
        except BlockingIOError: break
        except OSError: continue
        if not m: break
        n+=b"Reset reason" in m
    a=l.split(); c[a[0]]+=n; tot+=n
    if n: ex.setdefault(a[0],[]).append(a[1])
print(sys.argv[1:],"total",tot,dict((x,y) for x,y in c.items() if y)); [print(x,collections.Counter(y)) for x,y in ex.items()]
