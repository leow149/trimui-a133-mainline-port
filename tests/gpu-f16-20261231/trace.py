# trace.py N...: write min/NNN-KK.frag, which show the variable vKK of rnd/NNN.frag
import sys,os,glob
for f in glob.glob('min/*'): os.remove(f)
for n in sys.argv[1:]:
    L=open('rnd/%03d.frag'%int(n)).read().split('\n')[:-2]
    for i,l in enumerate(L):
        if l.startswith('vec4 v') and (i+1==len(L) or True):
            k=int(l[6:l.index('=')]); j=i+2 if i+1<len(L) and L[i+1].startswith('if') else i+1
            open('min/%03d-%02d.frag'%(int(n),k),'w').write('\n'.join(L[:j])+'\no=v%d*0.25+0.5; }\n'%k)
