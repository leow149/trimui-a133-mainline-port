#version 450
layout(location = 0) out vec4 o;
layout(push_constant) uniform P { int work; } p;
void main() { ivec2 c = ivec2(gl_FragCoord.xy); float z = 0.0; for (int i = 0; i < p.work; i++) z += sin(z + gl_FragCoord.x * 0.01); o = vec4(c.x & 255, c.y & 255, (c.x >> 8) | (c.y >> 8) << 4, z > 1e9 ? 0 : 255) / 255.0; }
