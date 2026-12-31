#version 300 es
precision highp float; in vec2 uv; out vec4 o; uniform vec4 u; void main(){ vec2 h=unpackHalf2x16(floatBitsToUint(u.x+1.5)); o=vec4(h.y,h.x,uv); }
