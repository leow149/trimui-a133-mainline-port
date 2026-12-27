// gldisc OUT: discard on thousands of small overlapping triangles with depth; writes colour and depth pictures
#include <stdlib.h>
#include "gl.inc"
static U prog2(const char *vs, const char *fs)
{
	U (*cs)(U) = sym(hG, "glCreateShader"); void (*ss)(U, I, const char **, const I *) = sym(hG, "glShaderSource"); void (*co)(U) = sym(hG, "glCompileShader"); void (*gs)(U, U, I *) = sym(hG, "glGetShaderiv"); U (*cp)(void) = sym(hG, "glCreateProgram"); void (*at)(U, U) = sym(hG, "glAttachShader"); void (*lk)(U) = sym(hG, "glLinkProgram"); void (*gp)(U, U, I *) = sym(hG, "glGetProgramiv");
	U p = cp(); for (int i = 0; i < 2; i++) { U h = cs(i ? 0x8B30 : 0x8B31); const char *x = i ? fs : vs; I ok; ss(h, 1, &x, NULL); co(h); gs(h, 0x8B81, &ok); if (!ok) { printf("shader does not compile: %s\n", x); exit(1); } at(p, h); }
	I ok; lk(p); gp(p, 0x8B82, &ok); if (!ok) { printf("program does not link\n"); exit(1); } return p;
}
enum { N = 6000, W = 256, H = 256 };
int main(int argc, char **argv)
{
	glinit(); FILE *o = fopen(argc > 1 ? argv[1] : "/dev/null", "wb"); I (*gul)(U, const char *) = sym(hG, "glGetUniformLocation"); void (*u1)(I, F) = sym(hG, "glUniform1f"); I (*gal)(U, const char *) = sym(hG, "glGetAttribLocation");
	void (*rp)(I, I, I, I, U, U, void *) = sym(hG, "glReadPixels"); void (*en)(U) = sym(hG, "glEnable"); void (*dis)(U) = sym(hG, "glDisable"); void (*df)(U) = sym(hG, "glDepthFunc"); void (*bf)(U, U) = sym(hG, "glBlendFunc"); void (*clr)(U) = sym(hG, "glClear"); void (*cc)(F, F, F, F) = sym(hG, "glClearColor"); void (*dm)(unsigned char) = sym(hG, "glDepthMask"); U (*ge)(void) = sym(hG, "glGetError");
	void (*grb)(I, U *) = sym(hG, "glGenRenderbuffers"); void (*brb)(U, U) = sym(hG, "glBindRenderbuffer"); void (*rbs)(U, U, I, I) = sym(hG, "glRenderbufferStorage"); void (*frb)(U, U, U, U) = sym(hG, "glFramebufferRenderbuffer");
	static unsigned char px[W * H * 4], t8[64 * 64 * 4]; U rnd = 777;
#define R() (rnd ^= rnd << 13, rnd ^= rnd >> 17, rnd ^= rnd << 5, (rnd >> 8) / 16777216.0f)
	for (int i = 0; i < 64 * 64; i++) { t8[i * 4] = i * 4; t8[i * 4 + 1] = i / 16; t8[i * 4 + 2] = 128; t8[i * 4 + 3] = ((i & 7) + (i / 64 & 7)) > 6 ? 255 : 0; }
	U f, r, rt = tex(W, H, NULL), tx = tex(64, 64, t8); glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); grb(1, &r); brb(0x8D41, r); rbs(0x8D41, 0x81A5, W, H); frb(0x8D40, 0x8D00, 0x8D41, r); glViewport(0, 0, W, H);
	((void (*)(U, U))sym(hG, "glBindTexture"))(0x0DE1, tx);
	static F v[N * 3][5]; for (int i = 0; i < N; i++) { F x = R() * 2 - 1, y = R() * 2 - 1, z = R() * 1.8f - 0.9f, s = i % 3 ? 0.03f : 0.25f; for (int k = 0; k < 3; k++) { v[i * 3 + k][0] = x + (R() - 0.5f) * s; v[i * 3 + k][1] = y + (R() - 0.5f) * s; v[i * 3 + k][2] = z; v[i * 3 + k][3] = R(); v[i * 3 + k][4] = R(); } }
	static const F q[4][5] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
	static const char *fs[] = { "vec4 x=texture2D(t,uv); if(x.a<0.5) discard; gl_FragColor=x;", "if(fract(uv.x*5.0)<0.4) discard; gl_FragColor=vec4(uv,0.5,1.0);", "vec4 x=texture2D(t,uv); if(uv.x>0.5){ if(x.a<0.5) discard; x.r=1.0; } else if(uv.y<0.2) discard; gl_FragColor=x*0.8;", "if(uv.x<0.7) discard; vec4 x=texture2D(t,uv*3.0); if(x.a<0.5) discard; gl_FragColor=vec4(x.rgb,0.5);", "discard; gl_FragColor=vec4(1.0);", "gl_FragColor=vec4(uv,0.0,1.0);", "float n=(uv.x-uv.x)/(uv.y<0.5?0.0:1.0); if(n<0.5) discard; gl_FragColor=vec4(uv,1.0,1.0);", "float n=(uv.x-uv.x)/(uv.y<0.5?0.0:1.0); if(!(n>=-1.0)) discard; gl_FragColor=vec4(uv,1.0,1.0);", "if(texture2D(t,uv).a!=1.0) discard; gl_FragColor=vec4(uv,1.0,0.5);", "if(uv.x+uv.y>=1.0) discard; gl_FragColor=texture2D(t,uv);" };
	#define VS "attribute vec3 p; attribute vec2 c; varying highp vec2 uv; uniform float z; void main(){ uv=c; gl_Position=vec4(p.xy,p.z+z,1.0); }"
	U full = prog2(VS, "precision highp float; varying vec2 uv; uniform float b; void main(){ gl_FragColor=vec4(b,b,b,1.0); }");
	for (int m = 0; m < 10; m++) for (int st = 0; st < 3; st++) { char s[600]; sprintf(s, "precision highp float; varying vec2 uv; uniform sampler2D t; void main(){ %s }", fs[m]); U p = prog2(VS, s);
		cc(0, 0, 0.2f, 1); dm(1); clr(0x4100); en(0x0B71); df(st == 1 ? 0x0204 : 0x0201); if (st == 1) { ((void (*)(F))sym(hG, "glClearDepthf"))(0); clr(0x4100); ((void (*)(F))sym(hG, "glClearDepthf"))(1); } if (st == 2) { en(0x0BE2); bf(0x302, 0x303); } else dis(0x0BE2);
		glUseProgram(p); I a = gal(p, "p"), c = gal(p, "c"); glEnableVertexAttribArray(a); glVertexAttribPointer(a, 3, 0x1406, 0, 20, v); if (c >= 0) { glEnableVertexAttribArray(c); glVertexAttribPointer(c, 2, 0x1406, 0, 20, &v[0][3]); } glDrawArrays(4, 0, N * 3); rp(0, 0, W, H, 0x1908, 0x1401, px); fwrite(px, 1, sizeof px, o);
		/* depth as a picture: 24 planes, each drawn where it is nearer than the stored depth */
		dis(0x0BE2); df(0x0201); dm(0); cc(0, 0, 0, 1); clr(0x4000); glUseProgram(full); I fa = gal(full, "p"); glEnableVertexAttribArray(fa); glVertexAttribPointer(fa, 3, 0x1406, 0, 20, q); for (int k = 0; k < 24; k++) { u1(gul(full, "z"), -0.95f + k * 0.08f); u1(gul(full, "b"), (k + 1) / 25.0f); glDrawArrays(5, 0, 4); } rp(0, 0, W, H, 0x1908, 0x1401, px); fwrite(px, 1, sizeof px, o); }
	printf("gldisc done, GL error %x\n", ge()); fclose(o); return 0;
}
