# gen.py DIR N SEED: random mediump maths; every value stays within +-8, the output maps -2..2 to 0..1
import random,sys,os
d,n,seed=sys.argv[1],int(sys.argv[2]),int(sys.argv[3]); random.seed(seed); os.makedirs(d,exist_ok=True)
for k in range(n):
    L=["#version 300 es","precision mediump float; in vec2 uv; out vec4 o; uniform vec4 u; void main(){","vec4 v0=vec4(uv,uv.yx*0.7+0.1);","vec4 v1=v0.wzyx*1.7-0.4;"]; V=['v0','v1']
    def sw(): return ''.join(random.choice('xyzw') for _ in range(4))
    def val():
        r=random.random(); v=random.choice(V[-5:]); s=random.choice(['','-']) 
        if r<.72: return ('(-%s.%s)' if s else '%s.%s')%(v,sw())
        if r<.82: return '(1.0-%s.%s)'%(v,sw())
        if r<.92: return 'vec4(%s)'%','.join('%.3f'%random.uniform(-1.5,1.5) for _ in range(4))
        return 'vec4(%s.%s)'%(v,random.choice('xyzw'))
    for i in range(2,random.randint(6,22)):
        a,b,c=val(),val(),val(); e=random.choice(['%s*%s+%s','%s*%s-%s','mix(%s,%s,clamp(%s,0.0,1.0))','%s*%s*0.5+%s','clamp(%s*%s+%s,0.0,1.0)','%s+%s*%s','max(%s,%s)-%s','(%s+%s)*%s','vec4(dot(%s,%s)*0.3)+%s'])%(a,b,c)
        if random.random()<.12: e='roundEven((%s)*4.0)*0.25'%e
        if random.random()<.12: e='((v%d.x>0.1)?(%s):(%s))'%(i-1,e,val())
        L.append('vec4 v%d=clamp(%s,-2.0,2.0);'%(i,e) if random.random()<.75 else 'vec4 v%d=(%s)*0.4;'%(i,e)); V.append('v%d'%i)
        if random.random()<.1: L.append('if(uv.x>%.2f) v%d=v%d*%s;'%(random.uniform(-.8,.8),i,i,val()))
    L.append('o=%s*0.25+0.5; }'%V[-1]); open('%s/%03d.frag'%(d,k),'w').write('\n'.join(L)+'\n')
