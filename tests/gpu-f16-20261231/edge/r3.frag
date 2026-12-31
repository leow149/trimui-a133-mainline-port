#version 300 es
precision highp float; precision highp int; in vec2 uv; out vec4 o;
void main(){ ivec2 c=ivec2(gl_FragCoord.xy); int n=c.x+c.y*256; float s=(c.x&1)==1?-1.0:1.0;
 float x=s*uintBitsToFloat(uint(0x4a000000+n*1021)); float r=roundEven(x); uint b=floatBitsToUint(r); o=vec4(uvec4(b,b>>8,b>>16,b>>24)&255u)/255.0; }
