#version 300 es
precision highp float; in vec2 uv; out vec4 o; uniform vec4 u; void main(){ vec2 h=unpackHalf2x16(floatBitsToUint(u.z*3.1+2.2)); h=fract(h*3.0); o=vec4(uv.x*h.y,uv.y*h.x,h.yx); }
