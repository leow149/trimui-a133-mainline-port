# thr.py NAME SECS_TO_WAIT: CPU use per thread of the running test emulator and the compositor, GPU interrupts, CPU profile
import subprocess,sys,time
def sh(c): return subprocess.run(['ssh','rocknix',c],capture_output=True,text=True).stdout
p=''
for i in range(60):
    p=sh('pidof ppsspp retroarch drastic').split()
    if p: break
    time.sleep(1.5)
p=p[0]; time.sleep(float(sys.argv[2]))
q=f'cat /proc/uptime; grep " gpu" /proc/interrupts; for x in {p} $(pidof kwin_wayland sway); do cat /proc/$x/task/*/stat; done; echo F; cat /sys/devices/system/cpu/cpu0/cpufreq/stats/time_in_state'
def snap():
    l=sh(q).split('\n'); f=l.index('F'); t={}
    for x in l[2:f]:
        if ')' in x: a,b=x.rsplit(')',1); b=b.split(); t[a.split(' (')[0]]=(a.split('(')[1],int(b[11])+int(b[12]))
    return float(l[0].split()[0]),sum(map(int,l[1].split()[1:5])),t,{int(a.split()[0]):int(a.split()[1]) for a in l[f+1:] if a}
a=snap(); time.sleep(12); b=snap(); d=b[0]-a[0]
r=sorted(((b[2][k][1]-a[2][k][1])/d,b[2][k][0],k) for k in b[2] if k in a[2])[::-1]
print(sys.argv[1],'GPU irq/s %.0f'%((b[1]-a[1])/d),'| CPU % per thread:',', '.join('%s %.0f'%(n,u) for u,n,k in r if u>=2))
tot=sum(b[3][k]-a[3][k] for k in b[3]); print('CPU MHz share:',{k//1000:round(100*(b[3][k]-a[3][k])/tot) for k in b[3] if b[3][k]>a[3][k]})
o=sh(f'cd /tmp/drv; perf record -q -F 499 -p {p} -o perf.data -- sleep 5 >/dev/null 2>&1; perf report -i perf.data --sort comm,dso,sym --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -16; rm -f perf.data')
print('\n'.join(x[:130] for x in o.split('\n')))
