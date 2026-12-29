# pairs.py SRC DST: every vertex x fragment combination of the recorded SPIR-V as DST/NNNNN.{vert,frag}.spv
import sys,os,subprocess
src,dst=sys.argv[1:]; os.makedirs(dst,exist_ok=True); v=[];f=[]
for n in sorted(os.listdir(src)):
    t=subprocess.run(['spirv-dis',src+'/'+n],capture_output=True,text=True).stdout
    if 'bufferVals' in t: continue
    if 'OpEntryPoint Vertex' in t: v.append(n)
    elif 'OpEntryPoint Fragment' in t: f.append(n)
i=0
for a in v:
    for b in f:
        for e,n in(('vert',a),('frag',b)):
            p='%s/%05d.%s.spv'%(dst,i,e)
            if os.path.lexists(p): os.remove(p)
            os.symlink(os.path.abspath(src+'/'+n),p)
        i+=1
print(len(v),'vertex x',len(f),'fragment =',i,'pairs')
