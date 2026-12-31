# dec.py < listing: the last fragment shader's NIR with the F16SOP operands written out
import sys,re
s=sys.stdin.read(); i=[m.start() for m in re.finditer('after pco_postprocess_nir',s)]; q=s[[x for x in i if 'FRAG' in s[x:x+200] and 'f16sop_pco' in s[x:].split('shader ir before')[0]][-1]:]; q=q[:q.index('shader ir before')]
H={0:'0.0',1:'0.1',10:'1.0',11:'1.1',3:'2.0',4:'2.1',5:'3.0',6:'3.1',12:'4.0',13:'4.1',16:'5.0',17:'5.1',18:'0f',2:'1f',19:'2f',20:'3f',7:'4f',8:'5f',9:'Z'}
mov={}
for l in q[q.index('impl main'):].split('\n'):
    l=re.sub(r'\s*//.*','',l.strip()); m=re.match(r'32 +(%\d+) = mov (\S+)$',l)
    if m: mov[m[1]]=m[2]; continue
    if 'undefined' in l or not l: continue
    m=re.search(r'(%\d+) = @f16sop_pco \((.*?)\) \(sop_a_pco=(-?\d+), sop_b_pco=(-?\d+), sop_c_pco=(-?\d+)',l)
    if m:
        src=[mov.get(x.split()[0],x) for x in m[2].split(', ')]; M=[int(m[k])&0xffffffff for k in(3,4,5)]; out=[]
        for c in range(4):
            t=[]
            for k in range(3):
                v=M[k]>>(8*c)&255; e=H.get(v&31,'?%d'%(v&31)); n=e if e=='Z' else src[int(e[0])]+('.f32' if e[1]=='f' else '.h'+e[2]); neg=v&128
                t.append(('(1-%s)' if k==0 else '-%s')%n if neg else n)
            out.append('%s*%s+%s%s'%(*t,' sat' if M[2]>>(8*c)&64 else ''))
        print(m[1],'=',' | '.join(out).replace('(1-Z)','1')); continue
    print(re.sub(r'%\d+',lambda x:mov.get(x[0],x[0]),l) if '=' not in l else l.split('=')[0]+'='+re.sub(r'%\d+',lambda x:mov.get(x[0],x[0]),l.split('=',1)[1]))
