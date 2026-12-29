# vkaudit-shaders.py: writes the GLSL of vkaudit.c and builds spv.h with glslangValidator
import subprocess,os
H='#version 450\n'; CS=H+'layout(local_size_x=64)in;'
S={'ubo.comp':CS+'layout(binding=0)uniform U{uvec4 d[1024];};layout(binding=1)buffer O{uvec4 o[];};layout(push_constant)uniform P{uint base;};void main(){uint i=gl_GlobalInvocationID.x;o[i]=d[base+i];}',
'busy.comp':CS+'layout(binding=0)buffer O{uint o[];};void main(){uint x=gl_GlobalInvocationID.x;for(int i=0;i<3000;i++)x=x*1664525u+1013904223u+(x>>7);o[gl_LocalInvocationIndex]=x;}',
'vs.vert':H+'void main(){gl_Position=vec4(gl_VertexIndex==1?3:-1,gl_VertexIndex==2?3:-1,0,1);}'}
S['grid.vert']=H+'void main(){int q=gl_VertexIndex/6,k=gl_VertexIndex%6;vec2 c=vec2(q%64,q/64)+vec2(k==1||k==2||k==4,k==2||k==4||k==5);gl_Position=vec4(c/32.-1.,0,1);}'
S['pc.frag']=H+'layout(location=0)out vec4 c;layout(push_constant)uniform P{vec4 a;};void main(){c=a;}'
b='vec4 v=gl_FragCoord*a;'+''.join('v=mix(sin(v.yzwx*%d.5+a),v.wxyz*a.%s,fract(v*%d.25));'%(i,'xyzw'[i%4],i+1) for i in range(120))
S['big.frag']=H+'layout(location=0)out vec4 c;layout(push_constant)uniform P{vec4 a;};void main(){'+b+'c=v;}'
S['smf.frag']=H+'layout(location=0)out vec4 c;layout(binding=0)uniform A{vec4 a;};layout(binding=1)uniform B{vec4 b;};void main(){c=a*b+gl_FragCoord*.001;}'
m='precise float r=i[0];'+''.join('float v%d=i[%d];'%(k,k) for k in range(16))+''.join('r=min(max(r,v%d),v%d);'%(k%16,(k*7+3)%16) for k in range(700))
S['mm.comp']='#version 450\n#extension GL_EXT_spirv_intrinsics:require\nspirv_execution_mode(extensions=["SPV_KHR_float_controls"],capabilities=[4466],4461,32);\nlayout(local_size_x=1)in;layout(binding=0)buffer O{float o;};layout(binding=1)buffer Z{float i[];};void main(){'+m+'o=r;}'
out=''
for n,s in S.items():
    open(n,'w').write(s); k=n.split('.')[0]; subprocess.run(['glslangValidator','-V','--target-env','vulkan1.2','--quiet','--vn',k+'_spv',n,'-o',k+'.h'],check=True); out+=open(k+'.h').read().replace('const uint32_t','static const unsigned')
open('spv.h','w').write(out)
