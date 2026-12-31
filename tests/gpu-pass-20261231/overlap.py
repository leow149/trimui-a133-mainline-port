# overlap.py FILES: from firmware logs: how long geometry (TA) and pixels (3D) run, alone and together, and how long the GPU waits
import re,sys
T=256/696.0  # us per tick at 696 MHz
tot=dict(time=0,ta=0,d3=0,both=0,idle=0); n=dict(ta=0,d3=0); gaps=[]; d3s=[]; tas=[]
for fn in sys.argv[1:]:
    ev=[]
    for l in open(fn,errors='replace'):
        m=re.match(r'\[(\d+)\] : (Kick TA|Kick 3D|TA finished|3D finished)',l)
        if m: ev.append((int(m[1]),m[2]))
    on={'TA':None,'3D':None}; last=None
    for t,e in ev:
        if last is not None and 0<=t-last<200000:
            d=(t-last)*T; tot['time']+=d; a,b=on['TA'] is not None,on['3D'] is not None
            tot['both' if a and b else 'ta' if a else 'd3' if b else 'idle']+=d
            if not a and not b: gaps.append(d)
        k='TA' if 'TA' in e else '3D'
        if e.startswith('Kick'): on[k]=t; n['ta' if k=='TA' else 'd3']+=1
        elif on[k] is not None: (tas if k=='TA' else d3s).append((t-on[k])*T); on[k]=None
        last=t
w=tot['time']; med=lambda x:sorted(x)[len(x)//2] if x else 0
print('%.0f ms logged, passes %d geometry / %d pixel; geometry alone %.1f %%, pixels alone %.1f %%, both %.1f %%, neither %.1f %%'%(w/1e3,n['ta'],n['d3'],*(100*tot[k]/w for k in('ta','d3','both','idle'))))
print('median: geometry %.0f us, pixels %.0f us; gaps under 0.5 ms: %d, sum %.1f %% of the time'%(med(tas),med(d3s),sum(g<500 for g in gaps),100*sum(g for g in gaps if g<500)/w))
