#version 300 es
precision highp float; in vec2 uv; out vec4 o;
vec2 e(float r){ float m=mod(r+65536.0,65536.0); return vec2(mod(m,256.0),floor(m/256.0))/255.0; }
void main(){ vec2 c=floor(gl_FragCoord.xy); float x=(c.x-512.0)*0.5; float y=(c.x-512.0)*0.25+(c.y-512.0)*4.0; o=vec4(e(roundEven(x)),e(roundEven(y))); }
