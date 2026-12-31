#version 300 es
precision highp float; in vec2 uv; out vec4 o; uniform vec4 u; void main(){ vec2 h=unpackUnorm2x16(floatBitsToUint(u.w+1.3)); o=vec4(uv*h.yx,h.yx); }
