#version 300 es
precision highp float; in vec2 uv; out vec4 o;
vec2 e(float r){ float m=mod(r+65536.0,65536.0); return vec2(mod(m,256.0),floor(m/256.0))/255.0; }
void main(){ vec2 c=floor(gl_FragCoord.xy); float x=(c.x*1024.0+c.y)/32768.0-16.0; float y=((c.x*1024.0+c.y)-524288.0)*0.03125; o=vec4(e(roundEven(x)),e(roundEven(y))); }
