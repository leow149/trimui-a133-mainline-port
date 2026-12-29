# genfuzz.py N SEED: PPSSPP-style fragment/vertex shader pairs as SPIR-V in fuzz/
import random,subprocess,sys,os
from concurrent.futures import ThreadPoolExecutor
N=int(sys.argv[1]); R=random.Random(int(sys.argv[2])); c=R.choice
UBO='''layout(std140,set=0,binding=3) uniform base { mat4 u_proj; mat4 u_viewproj; mat3x4 u_view; mat3x4 u_texmtx; vec4 u_uvscaleoffset; vec4 u_depthRange; vec4 u_fogcoef; uvec4 u_ints; vec4 u_texclamp; vec2 u_texclampoff; vec3 u_fogcolor; float u_stencil; vec3 u_texenv; uint u_alphacolorref; uint u_colormask; vec3 u_blendA; vec3 u_blendB; vec4 u_matamb; vec4 u_lf[4]; int u_idx; mat3x4 u_bone[8]; };
'''
def fs():
    arr=R.random()<.2; tex=R.random()<.85; b=[]; h='#version 450\n'
    early=R.random()<.1
    if early: h+='layout(early_fragment_tests) in;\n'
    dual=R.random()<.0
    h+=UBO+('layout(set=0,binding=1) uniform sampler2DArray tex;\n' if arr else 'layout(set=0,binding=0) uniform sampler2D tex;\n')
    h+='layout(set=0,binding=2) uniform sampler2D pal;\n'
    flat='flat ' if R.random()<.3 else ''
    h+='layout(location=0) in vec3 v_tc; layout(location=1) %sin vec4 v_c0; layout(location=2) %sin vec3 v_c1; layout(location=3) in float v_fog;\nlayout(location=0) out vec4 fragColor0;\n'%(flat,flat)
    h+='uint r255(in float x){ return uint(floor(x*255.0+0.5)); }\nuvec3 r255v(in vec3 x){ return uvec3(floor(x*255.0+0.5)); }\nfloat r255f(in float x){ return floor(x*255.0+0.5); }\nuint pk(uvec3 x){ return x.r|(x.g<<8)|(x.b<<16); }\n'
    T=lambda uv:'texture(tex,vec3(%s,0.0))'%uv if arr else 'texture(tex,%s)'%uv
    uv='v_tc.xy'
    if tex:
        k=R.random()
        if k<.25: b.append('vec2 uv=v_tc.xy/v_tc.z;'); uv='uv'
        elif k<.4: b.append('vec2 uv=clamp(v_tc.xy,u_texclamp.zw,u_texclamp.xy-u_texclamp.zw);'); uv='uv'
        elif k<.55: b.append('vec2 uv=mod(v_tc.xy,u_texclamp.xy)+u_texclampoff;'); uv='uv'
        k=R.random()
        if k<.15 and not arr: b.append('ivec2 sz=textureSize(tex,0); vec4 t=texelFetch(tex,ivec2(%s*vec2(sz)),0);'%uv)
        elif k<.25: b.append('vec2 ts=vec2(textureSize(tex,0).xy); vec2 f=fract(%s*ts-0.5); vec2 q=(floor(%s*ts-0.5)+0.5)/ts; vec4 t00=%s,t10=%s,t01=%s,t11=%s; vec4 t=mix(mix(t00,t10,f.x),mix(t01,t11,f.x),f.y);'%(uv,uv,T('q'),T('q+vec2(1.0/ts.x,0.0)'),T('q+vec2(0.0,1.0/ts.y)'),T('q+1.0/ts')))
        elif k<.35: b.append('vec4 ix=%s; int idx=int(r255(ix.r)); idx=((idx>>(u_ints.x&31u))&int(u_ints.y))|int(u_ints.z); vec4 t=texture(pal,vec2((float(idx)+0.5)/256.0,0.0));'%T(uv))
        else: b.append('vec4 t=%s;'%T(uv))
        b.append('vec4 p=v_c0;')
        s=c(['','+vec4(v_c1,0.0)'])
        b.append(c(['vec4 v=p*t%s;','vec4 v=vec4(t.rgb*p.rgb,p.a)%s;','vec4 v=vec4(mix(p.rgb,t.rgb,t.a),p.a)%s;','vec4 v=t%s;','vec4 v=vec4(t.rgb,p.a)%s;','vec4 v=vec4(mix(p.rgb,u_texenv.rgb,t.rgb),p.a*t.a)%s;','vec4 v=vec4(p.rgb+t.rgb,p.a*t.a)%s;'])%s)
        if R.random()<.3: b.append(c(['v.rgb=clamp(v.rgb*2.0,0.0,1.0);','v.rgb=min(v.rgb*2.0,vec3(1.0));']))
    else: b.append(c(['vec4 v=v_c0;','vec4 v=v_c0+vec4(v_c1,0.0);']))
    if R.random()<.55:
        op=c(['<','<=','>','>=','==','!='])
        b.append(c(['if(r255(v.a)%s(u_alphacolorref>>24)) discard;','if((r255(v.a)&u_colormask>>24)%s(u_alphacolorref>>24)) discard;','if(v.a<0.002) discard;','if(r255f(v.a)<=float(u_alphacolorref>>24)) discard;','if(v.a%s0.5) discard;','if(v.a==0.0) discard;']).replace('%s',op))
    if R.random()<.15: b.append(c(['if((pk(r255v(v.rgb))&u_colormask)!=(u_alphacolorref&u_colormask)) discard;','if(v.r+v.g+v.b<0.002) discard;','if(r255v(v.rgb)==uvec3(0)) discard;']))
    if R.random()<.35: b.append('float fc=clamp(v_fog,0.0,1.0); v=mix(vec4(u_fogcolor,v.a),v,fc);')
    if R.random()<.2: b.append(c(['v.rgb=v.rgb*2.0;','v.rgb=v.rgb*(v.a*2.0);','v.rgb=v.rgb*u_blendA;','v.rgb=vec3(1.0);','v.rgb=v.rgb*v.a;','v.rgb=max(v.rgb,v.aaa);']))
    if R.random()<.35: b.append(c(['v.a=u_stencil;','v.a=1.0;','v.a=0.0;','v.a=float(u_ints.w)/255.0;']))
    if R.random()<.12: b.append('ivec4 iv=ivec4(r255(v.r),r255(v.g),r255(v.b),r255(v.a)); iv&=ivec4(u_ints); v=vec4(iv)/255.0;')
    if R.random()<.12: b.append('v.rgb=clamp(v.rgb+vec3(mat4(0.,8.,2.,10.,12.,4.,14.,6.,3.,11.,1.,9.,15.,7.,13.,5.)[int(gl_FragCoord.x)&3][int(gl_FragCoord.y)&3])/255.0,0.0,1.0);')
    if R.random()<.12 and not early: b.append(c(['gl_FragDepth=floor(gl_FragCoord.z*65535.0)*(1.0/65535.0);','float z=gl_FragCoord.z; z=(z-u_depthRange.x)*u_depthRange.y; gl_FragDepth=z;']))
    if R.random()<.05: b.append('for(int i=0;i<int(u_ints.x&3u);i++) v.rgb+=u_lf[i].rgb*0.1;')
    b.append('fragColor0=v;')
    return h+'void main(){\n  '+'\n  '.join(b)+'\n}\n'
def vs():
    h='#version 450\n'+UBO+'layout(location=0) in vec3 pos; layout(location=1) in vec2 tc; layout(location=2) in vec4 col; layout(location=3) in vec3 nrm; layout(location=4) in vec4 w1;\nlayout(location=0) out vec3 v_tc; layout(location=1) %sout vec4 v_c0; layout(location=2) %sout vec3 v_c1; layout(location=3) out float v_fog;\n'
    f=c(['','flat ']); h=h.replace('%s',f); b=[]
    k=R.random()
    if k<.4: b.append('vec4 o=u_proj*vec4(pos,1.0); v_fog=pos.z; vec3 n=nrm;')
    elif k<.8: b.append('vec3 wp=vec4(pos,1.0)*u_view; vec3 n=normalize(vec4(nrm,0.0)*u_view); vec4 o=u_viewproj*vec4(wp,1.0); v_fog=(o.z+u_fogcoef.x)*u_fogcoef.y;')
    else: b.append('mat3x4 sk=u_bone[0]*w1.x+u_bone[1]*w1.y+u_bone[2]*w1.z+u_bone[3]*w1.w; vec3 wp=vec4(pos,1.0)*sk; vec3 n=vec4(nrm,0.0)*sk; vec4 o=u_viewproj*vec4(wp,1.0); v_fog=wp.z;')
    if R.random()<.35: b.append('vec4 l=u_matamb; vec3 sp=vec3(0.0); for(int i=0;i<%d;i++){ vec3 d=u_lf[i].xyz-pos; float dl=length(d); d/=dl; float a=clamp(1.0/dot(u_fogcoef.xyz,vec3(1.0,dl,dl*dl)),0.0,1.0); float dt=dot(d,n); if(dt>0.0) l.rgb+=col.rgb*dt*a; dt=dot(normalize(d+vec3(0,0,1)),n); if(dt>0.0) sp+=vec3(pow(dt,u_lf[i].w)); } v_c0=clamp(l,0.0,1.0); v_c1=sp;'%c([1,2,4]))
    else: b.append(c(['v_c0=col; v_c1=vec3(0.0);','v_c0=u_matamb; v_c1=vec3(0.0);','v_c0=clamp(col+u_matamb,0.0,1.0); v_c1=col.bgr;']))
    b.append(c(['v_tc=vec3(tc*u_uvscaleoffset.xy+u_uvscaleoffset.zw,1.0);','v_tc=vec4(tc,0.0,1.0)*u_texmtx;','v_tc=vec3(tc,1.0);','v_tc=vec3(u_uvscaleoffset.xy*vec2(1.0+dot(normalize(u_lf[0].xyz),n),1.0+dot(normalize(u_lf[1].xyz),n))*0.5,1.0);']))
    if R.random()<.3: b.append('o.z=(o.z/o.w*u_depthRange.x+u_depthRange.y); o.z=(floor(o.z)-u_depthRange.z)*u_depthRange.w*o.w; if(u_depthRange.x-0.5>0.0&&o.z>o.w) o=vec4(0.0/0.0);')
    b.append('gl_Position=o; gl_PointSize=1.0;')
    return h+'void main(){\n  '+'\n  '.join(b)+'\n}\n'
J=[]
for i in range(N):
    f=fs(); v=vs(); fl='flat in' in f; v=v.replace('flat out','out')
    if fl: v=v.replace('layout(location=1) out','layout(location=1) flat out').replace('layout(location=2) out','layout(location=2) flat out')
    for e,t in(('frag',f),('vert',v)): open('fuzz/%05d.%s'%(i,e),'w').write(t); J.append('fuzz/%05d.%s'%(i,e))
def comp(p):
    r=subprocess.run(['glslangValidator','-V','--quiet',p,'-o',p+'.spv'],capture_output=True,text=True); return p,r.returncode,r.stdout
bad=0
with ThreadPoolExecutor(4) as ex:
    for p,rc,o in ex.map(comp,J):
        if rc: bad+=1; print(p,o[:300]) if bad<4 else 0
print(N,'pairs, failed to compile:',bad)
