# vecgen.py N SEED: fragment shaders sharing vectors between texture operations, for the register allocator; run with DIR=vec2 vkfuzz
import random,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
N=int(sys.argv[1]);R=random.Random(int(sys.argv[2]));c=R.choice
VS='#version 450\nlayout(location=0)in vec3 pos;layout(location=0)out vec4 a;layout(location=1)out vec4 b;void main(){a=pos.xyzx;b=pos.zyxx;gl_Position=vec4(pos,1);}'
def fs():
    A=lambda:c('ab')+'.'+c(['xy','zw','xyzw','xyz','yx']);
    h='#version 450\nlayout(set=0,binding=0)uniform sampler2D t2;layout(set=0,binding=1)uniform sampler2DArray ta;layout(set=0,binding=2)uniform sampler2D t3;layout(set=0,binding=3)uniform U{vec4 u[8];};layout(location=0)in vec4 a;layout(location=1)in vec4 b;layout(location=0)out vec4 o;\nvoid main(){vec4 v=vec4(0);'
    n=R.randrange(1,4)
    for i in range(n): h+='vec4 p%d=%s;vec4 q%d=%s;'%(i,c(['a','b','a*u[%d]'%i,'texture(t2,a.xy)','a.yxwz','vec4(a.xy,b.xy)']),i,c(['b','u[2]','b*u[3]','texture(t3,b.zw)','p%d.zwxy'%i]))
    for i in range(R.randrange(2,9)):
        k=R.randrange(n);P='p%d.%s'%(k,c(['xy','xy','zw']));G='p%d.%s'%(R.randrange(n),c(['zw','xy']));H='q%d.%s'%(R.randrange(n),c(['xy','zw']));L='q%d.%s'%(R.randrange(n),c('xy'))
        for t in R.sample(['t2','t3','ta'],R.randrange(1,4)):
            C=P if t!='ta' else 'vec3(%s,%s)'%(P,L)
            h+='v%s=%s;'%(c('+-*'),c(['textureGrad(%s,%s,%s,%s)'%(t,C,G,H),'textureGrad(%s,%s,%s,%s)'%(t,C,G,H),'textureLod(%s,%s,%s)'%(t,C,L),'textureGradOffset(%s,%s,%s,%s,ivec2(1,2))'%(t,C,G,H),'textureLodOffset(%s,%s,%s,ivec2(1,-1))'%(t,C,L),'texture(%s,%s,%s)'%(t,C,L)]))
    return h+'o=v;}'
J=[]
for i in range(N):
    for e,s in(('frag',fs()),('vert',VS)):p='vec2/%05d.%s'%(i,e);open(p,'w').write(s);J.append(p)
def f(p):return subprocess.run(['glslangValidator','-V','--quiet',p,'-o',p+'.spv'],capture_output=True,text=True)
with ThreadPoolExecutor(4) as x:print(sum(r.returncode!=0 for r in x.map(f,J)),'failed')
