# count.py LISTING: per fragment shader the instruction groups of main by kind (static, all branches)
import re,sys,collections
S=open(sys.argv[1],errors='replace').read().split('shader ir after passes:')[1:]; tot=collections.Counter()
for n,s in enumerate(S):
    if 'FRAGMENT' not in s[:200]: continue
    s=s.split('shader ir before')[0]; i=s.find('func ENTRY main'); m=s[i:]; pre=len(re.findall(r'^\s*\d{4}:',s[:i],re.M)); c=collections.Counter()
    for l in re.findall(r'^\s*\d{4}: .*$',m,re.M):
        b=l.split('p0:',1)[-1]
        if 'backend: smp' in l: k='texture'
        elif 'wdf' in l: k='wait'
        elif 'cnd' in l or 'br.' in l: k='branch'
        elif re.search(r'tst\.f32',l) and 'movc' in l: k='float select/minmax'
        elif 'tst.' in l and 'movc' in l: k='int select/test'
        elif re.search(r'p0: mbyp ft0, s0;( p1: mbyp ft1, s3;)? w0',l): k='move2' if 'p1:' in l else 'move1'
        elif 'bbyp0bm_imm32' in l: k='constant'
        elif 'fmad' in l or 'fmul' in l or 'fadd' in l: k='float2' if re.search(r'p1: f(mad|mul|add)',l) else 'float1'
        elif 'logical' in l or 'bbyp' in l: k='logic'
        elif re.search('f(rcp|log|exp|rsq|sin|red)',l): k='complex'
        else: k='other'
        c[k]+=1
    t=sum(c.values()); tot+=c
    if t>60: print('%2d main %4d preamble %3d |'%(n,t,pre),' '.join('%s %d'%x for x in c.most_common()))
t=sum(tot.values()); print('all:',' '.join('%s %.0f%%'%(k,100*v/t) for k,v in tot.most_common()))
