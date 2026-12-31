#version 300 es
precision highp float; in vec2 uv; out vec4 o; uniform vec4 u; void main(){ vec2 h=unpackHalf2x16(floatBitsToUint(u.y+2.7)); o=vec4(h.y*0.1+uv.x,uv.y,h.y*0.2,1.0); }
