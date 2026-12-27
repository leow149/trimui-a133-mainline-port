// glcrc OUT: draws random and typical shaders off-screen, writes the pixels to OUT, prints a hash and the time of each.
// Run it with two drivers or driver options, then compare. Mesa: EGL_PLATFORM=surfaceless ./glcrc OUT
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dlfcn.h>
typedef unsigned int U; typedef int I; typedef float F; typedef void *P;
static P hE, hG;
static P sym(P h, const char *n) { P p = dlsym(h, n); if (!p) { printf("no %s\n", n); exit(1); } return p; }
#define E(ret, name, args) ret (*name) args = (ret (*) args)sym(hE, #name)
#define G(ret, name, args) static ret (*name) args
G(void, glGenTextures, (I, U *)); G(void, glBindTexture, (U, U)); G(void, glTexParameteri, (U, U, I));
G(void, glTexImage2D, (U, I, I, I, I, I, U, U, const void *)); G(void, glTexSubImage2D, (U, I, I, I, I, I, U, U, const void *));
G(void, glGenFramebuffers, (I, U *)); G(void, glBindFramebuffer, (U, U)); G(void, glFramebufferTexture2D, (U, U, U, U, I));
G(U, glCheckFramebufferStatus, (U)); G(void, glViewport, (I, I, I, I)); G(void, glClear, (U)); G(void, glClearColor, (F, F, F, F));
G(void, glFinish, (void)); G(void, glReadPixels, (I, I, I, I, U, U, void *)); G(U, glCreateShader, (U));
G(void, glShaderSource, (U, I, const char **, const I *)); G(void, glCompileShader, (U)); G(void, glGetShaderiv, (U, U, I *));
G(void, glGetShaderInfoLog, (U, I, I *, char *)); G(U, glCreateProgram, (void)); G(void, glAttachShader, (U, U));
G(void, glBindAttribLocation, (U, U, const char *)); G(void, glLinkProgram, (U)); G(void, glUseProgram, (U));
G(void, glEnableVertexAttribArray, (U)); G(void, glVertexAttribPointer, (U, I, U, unsigned char, I, const void *));
G(void, glDrawArrays, (U, I, I)); G(void, glEnable, (U)); G(void, glDisable, (U)); G(void, glBlendFunc, (U, U));
G(const char *, glGetString, (U)); G(U, glGetError, (void)); G(void, glGenBuffers, (I, U *)); G(void, glBindBuffer, (U, U));
G(void, glBufferData, (U, long, const void *, U));
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static U prog(const char *fs)
{
	const char *vs = "attribute vec2 p; varying vec2 uv; void main(){ uv=p*0.5+0.5; gl_Position=vec4(p,0.0,1.0); }";
	U pr = glCreateProgram(), s[2] = { glCreateShader(0x8B31), glCreateShader(0x8B30) }; const char *src[2] = { vs, fs }; I ok; char l[400];
	for (int i = 0; i < 2; i++) { glShaderSource(s[i], 1, &src[i], NULL); glCompileShader(s[i]); glGetShaderiv(s[i], 0x8B81, &ok);
		if (!ok) { glGetShaderInfoLog(s[i], 400, NULL, l); printf("shader: %s\n", l); exit(1); } glAttachShader(pr, s[i]); }
	glBindAttribLocation(pr, 0, "p"); glLinkProgram(pr); return pr;
}
static U tex(int w, int h, const void *d)
{
	U t; glGenTextures(1, &t); glBindTexture(0x0DE1, t); glTexParameteri(0x0DE1, 0x2801, 0x2601); glTexParameteri(0x0DE1, 0x2800, 0x2601);
	glTexParameteri(0x0DE1, 0x2802, 0x812F); glTexParameteri(0x0DE1, 0x2803, 0x812F); glTexImage2D(0x0DE1, 0, 0x1908, w, h, 0, 0x1908, 0x1401, d); return t;
}
static int cmp(const void *a, const void *b) { double d = *(double *)a - *(double *)b; return (d > 0) - (d < 0); }
int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	hE = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL); hG = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_GLOBAL);
	if (!hE || !hG) { printf("dlopen: %s\n", dlerror()); return 1; }
	E(P, eglGetDisplay, (P)); E(U, eglInitialize, (P, I *, I *)); E(U, eglBindAPI, (U)); E(U, eglChooseConfig, (P, const I *, P *, I, I *));
	E(P, eglCreateContext, (P, P, P, const I *)); E(P, eglCreatePbufferSurface, (P, P, const I *)); E(U, eglMakeCurrent, (P, P, P, P)); E(I, eglGetError, (void));
	P d = eglGetDisplay(NULL), c; I n = 0; if (!eglInitialize(d, NULL, NULL)) { printf("eglInitialize %x\n", eglGetError()); return 1; } eglBindAPI(0x30A0);
	I ca[] = { 0x3033, 1, 0x3040, 4, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3038 }; eglChooseConfig(d, ca, &c, 1, &n);
	I xa[] = { 0x3098, 3, 0x3038 }, pa[] = { 0x3057, 16, 0x3056, 16, 0x3038 }; P x = eglCreateContext(d, n ? c : NULL, NULL, xa), s = n ? eglCreatePbufferSurface(d, c, pa) : NULL;
	if (!eglMakeCurrent(d, s, s, x)) { printf("eglMakeCurrent %x n=%d\n", eglGetError(), n); return 1; }
#define L(f) f = sym(hG, #f)
	L(glGenTextures); L(glBindTexture); L(glTexParameteri); L(glTexImage2D); L(glTexSubImage2D); L(glGenFramebuffers); L(glBindFramebuffer); L(glFramebufferTexture2D);
	L(glCheckFramebufferStatus); L(glViewport); L(glClear); L(glClearColor); L(glFinish); L(glReadPixels); L(glCreateShader); L(glShaderSource); L(glCompileShader); L(glGetShaderiv);
	L(glGetShaderInfoLog); L(glCreateProgram); L(glAttachShader); L(glBindAttribLocation); L(glLinkProgram); L(glUseProgram); L(glEnableVertexAttribArray); L(glVertexAttribPointer);
	L(glDrawArrays); L(glEnable); L(glDisable); L(glBlendFunc); L(glGetString); L(glGetError); L(glGenBuffers); L(glBindBuffer); L(glBufferData);
	printf("%s / %s\n", glGetString(0x1F01), glGetString(0x1F02));
	enum { W = 256, H = 256, R = 150 }; static unsigned char px[W * H * 4], tx[W * H * 4]; void *out = fopen(argc > 1 ? argv[1] : "/dev/null", "wb");
	static const char *fix[] = {
	"vec2 z=uv; for(int i=0;i<48;i++) z=vec2(z.x*z.x-z.y*z.y,2.0*z.x*z.y)*0.7+uv*0.3; o=vec4(z,0.0,1.0);",
	"o=vec4(sin(uv*20.0)*0.5+0.5,cos(uv.x*9.0+uv.y*7.0)*0.5+0.5,1.0);",
	"vec3 n=normalize(vec3(uv*2.0-1.0,0.6)); float d=max(dot(n,normalize(vec3(0.3,0.5,0.8))),0.0); o=vec4(vec3(d*d)+pow(d,20.0),1.0);",
	"o=texture2D(t,uv)*vec4(uv,0.5,1.0)+texture2D(t,uv.yx)*0.25;",
	"vec4 a=texture2D(t,uv); if(a.x>0.5) a=a.zyxw*uv.x; else a+=texture2D(t,uv*0.5); o=a;",
	"float s=0.0; for(int i=0;i<100;i++){ s+=fract(uv.x*float(i)*0.37)*0.02; if(s>uv.y) break; } o=vec4(s,fract(s*3.0),uv);",
	"vec4 c=vec4(0.0); for(int i=0;i<5;i++) c+=texture2D(t,uv+vec2(float(i)-2.0,0.0)/256.0)*0.2; o=c;",
	"mat3 m=mat3(0.6,0.8,0.1,-0.8,0.6,0.2,0.3,0.1,0.9); vec3 v=m*(m*vec3(uv,1.0)); o=vec4(abs(v)*0.5,1.0);" };
	for (int i = 0; i < W * H * 4; i++) tx[i] = (i * 73 + (i >> 7) * 31) ^ (i >> 11);
	U f, rt; glGenFramebuffers(1, &f); rt = tex(W, H, NULL); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); glViewport(0, 0, W, H);
	U st = tex(W, H, tx); static const F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, q);
	U rnd = 12345;
#define X() (rnd ^= rnd << 13, rnd ^= rnd >> 17, rnd ^= rnd << 5, rnd >> 4)
	{ I (*gul)(U, const char *) = sym(hG, "glGetUniformLocation"); void (*u4v)(I, I, const F *) = sym(hG, "glUniform4fv"); void (*u1i)(I, I) = sym(hG, "glUniform1i"); void (*sc)(I, I, I, I) = sym(hG, "glScissor");
	void (*dre)(U, I, U, const void *) = sym(hG, "glDrawElements"); void (*gmip)(U) = sym(hG, "glGenerateMipmap"); void (*blf)(U, U) = sym(hG, "glBlendFunc"); void (*dfn)(U) = sym(hG, "glDepthFunc"); void (*dmk)(unsigned char) = sym(hG, "glDepthMask");
	void (*grb)(I, U *) = sym(hG, "glGenRenderbuffers"); void (*brb)(U, U) = sym(hG, "glBindRenderbuffer"); void (*rbs)(U, U, I, I) = sym(hG, "glRenderbufferStorage"); void (*frb)(U, U, U, U) = sym(hG, "glFramebufferRenderbuffer");
	U rb; grb(1, &rb); brb(0x8D41, rb); rbs(0x8D41, 0x81A5, W, H); frb(0x8D40, 0x8D00, 0x8D41, rb);
	U mt = tex(W, H, tx); gmip(0x0DE1); glTexParameteri(0x0DE1, 0x2801, 0x2703);
	static const char *vs = "#version 300 es\nin vec4 a; in vec4 c; out vec4 v; out vec4 w; flat out vec4 f; void main(){ v=c; w=c.wzyx; f=c.zxyw; gl_Position=a; }";
	static const char *fss[] = { "gl_FragColor=v;", "gl_FragColor=texture2D(t,v.xy);", "gl_FragColor=texture2D(t,v.xy*6.0)*w;", "gl_FragColor=vec4(fract(v.xy*8.0),w.x>0.5?1.0:0.2,1.0);", "gl_FragColor=vec4(abs(dFdx(v.xy))*40.0,abs(dFdy(v.zw))*40.0);", "vec4 c=v; for(int i=0;i<30;i++) c=fract(c*c.yzwx+0.31); gl_FragColor=c;", "if(fract(v.x*9.0)>0.5) discard; gl_FragColor=w;", "gl_FragColor=fract(f*v.x*7.0+f);", "gl_FragColor=gl_FrontFacing?v:w;", "gl_FragColor=vec4(fract(gl_FragCoord.xyz*vec3(0.13,0.17,9.0)),1.0/gl_FragCoord.w*0.2);", "gl_FragColor=texelFetch(t,ivec2(v.xy*255.0),0)*0.5+0.5*textureLod(t,w.xy,1.5);" };
	int pic = 0;
	for (int fi = 0; fi < 11; fi++) for (int geo = 0; geo < 6; geo++) for (int st2 = 0; st2 < 4; st2++, pic++) {
		char fsrc[2000]; sprintf(fsrc, "#version 300 es\n#define gl_FragColor o_\n#define texture2D texture\nprecision highp float; in vec4 v; in vec4 w; flat in vec4 f; out vec4 o_; uniform sampler2D t; void main(){ %s }", fss[fi]);
		U p = glCreateProgram(), so[2] = { glCreateShader(0x8B31), glCreateShader(0x8B30) }; const char *sr[2] = { vs, fsrc }; I ok; char lg[400];
		for (int i = 0; i < 2; i++) { glShaderSource(so[i], 1, &sr[i], NULL); glCompileShader(so[i]); glGetShaderiv(so[i], 0x8B81, &ok); if (!ok) { glGetShaderInfoLog(so[i], 400, NULL, lg); printf("shader: %s\n", lg); exit(1); } glAttachShader(p, so[i]); }
		glBindAttribLocation(p, 0, "a"); glBindAttribLocation(p, 1, "c"); glLinkProgram(p); glUseProgram(p); glBindTexture(0x0DE1, mt);
		static F vtx[8000][8]; static unsigned short idx[24000]; int nv = 0, ni = 0; U mode = 5; int gx = geo == 0 ? 1 : geo == 1 ? 1 : geo == 2 ? 40 : geo == 3 ? 24 : 9, gy = geo == 0 ? 1 : geo == 1 ? 64 : geo == 2 ? 40 : geo == 3 ? 24 : 9; rnd = 999 + geo;
		/* geo 0: quad, 1: flat strips, 2: fine warped mesh, 3: warped mesh of lists, 4: coarse folded mesh, 5: overlapping random fans */
		for (int y = 0; y <= gy; y++) for (int x2 = 0; x2 <= gx; x2++) { F px2 = -1 + 2.0f * x2 / gx, py2 = -1 + 2.0f * y / gy, w1 = 1;
			F r[6]; for (int j = 0; j < 6; j++) r[j] = (X() % 1000) * 0.001f; if (geo >= 2) { px2 += (r[0] - 0.5f) * 1.2f / gx; py2 += (r[1] - 0.5f) * 1.2f / gy; } if (geo == 4) w1 = 1 + r[5] * 2;
			F v2[8] = { px2 * w1, py2 * w1, (r[4] - 0.5f) * w1, w1, geo < 2 ? (F)x2 / gx : r[2], geo < 2 ? (F)y / gy : r[3], geo < 2 ? 0.3f + 0.5f * y / gy : r[4], geo < 2 ? 0.9f : r[5] }; memcpy(vtx[nv++], v2, sizeof v2); }
		glEnableVertexAttribArray(1); glVertexAttribPointer(0, 4, 0x1406, 0, 32, vtx); glVertexAttribPointer(1, 4, 0x1406, 0, 32, &vtx[0][4]);
		glDisable(0x0BE2); glDisable(0x0B71); if (st2 == 1) { glEnable(0x0B71); dfn(0x0203); dmk(1); } if (st2 == 2) { glEnable(0x0BE2); blf(0x0302, 0x0303); } if (st2 == 3) { glEnable(0x0B71); dfn(0x0207); dmk(1); }
		glClearColor(0.2, 0.4, 0.6, 0.8); glClear(0x4100);
		if (geo == 5) { for (int y = 0; y < 40; y++) { for (int j = 0; j < 7; j++) idx[j] = X() % nv; dre(6, 7, 0x1403, idx); } }
		else if (geo == 3) { for (int y = 0; y < gy; y++) for (int x2 = 0; x2 < gx; x2++) { int a = y * (gx + 1) + x2, b = a + gx + 1; unsigned short q[6] = { a, a + 1, b, b, a + 1, b + 1 }; memcpy(idx + ni, q, sizeof q); ni += 6; } dre(4, ni, 0x1403, idx); }
		else for (int y = 0; y < gy; y++) { ni = 0; for (int x2 = 0; x2 <= gx; x2++) { idx[ni++] = y * (gx + 1) + x2; idx[ni++] = (y + 1) * (gx + 1) + x2; } dre(5, ni, 0x1403, idx); }
		glReadPixels(0, 0, W, H, 0x1908, 0x1401, px); if (out) fwrite(px, 1, W * H * 4, out);
		U h = 2166136261u; for (int i = 0; i < W * H * 4; i++) h = (h ^ px[i]) * 16777619u; printf("%3d %08x fs %d geo %d state %d err %x\n", pic, h, fi, geo, st2, glGetError()); } }
	if (out) fclose(out); return 0;
}
