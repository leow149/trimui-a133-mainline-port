# where.py GAME: pixel time by job length, long gaps, passes per second
import re,sys,glob
T=256/696.0
for g in sys.argv[1:]:
    dur=[];gap=[];tot=0;cuts=0
    for fn in glob.glob(f'log/{g}.*.txt'):
        ev=[(int(m[1]),m[2]) for m in (re.match(r'\[(\d+)\] : (Kick TA|Kick 3D|TA finished|3D finished)',l) for l in open(fn,errors='replace')) if m]
        s={}; idle=None; last=None
        for t,e in ev:
            if last is not None and not 0<=t-last<200000: s={}; idle=None; cuts+=1  # GPU was off (its timer restarts) or old entries
            elif last is not None: tot+=(t-last)*T
            last=t
            k='TA' if 'TA' in e else '3D'
            if e[0]=='K':
                if not s and idle is not None: gap.append((t-idle)*T)
                s[k]=t
            elif k in s:
                if k=='3D': dur.append((t-s[k])*T)
                del s[k]
                if not s: idle=t
    P=sum(dur); print(g,'%.1f s logged, %d cuts, pixel jobs/s %.0f, pixel time %.1f %% of the time'%(tot/1e6,cuts,len(dur)/tot*1e6,100*P/tot))
    for a,b in((0,500),(500,1000),(1000,2000),(2000,4000),(4000,8000),(8000,1e9)):
        x=[d for d in dur if a<=d<b]; print('  %5d-%-5s us: %4.1f %% of jobs, %4.1f %% of pixel time'%(a,b if b<1e9 else '',100*len(x)/len(dur),100*sum(x)/P))
    x=[d for d in gap if d>=500]; print('  gaps over 0.5 ms: %.0f/s, %.1f %% of the time, longest %.1f ms'%(len(x)/tot*1e6,100*sum(x)/tot,max(x)/1000))
