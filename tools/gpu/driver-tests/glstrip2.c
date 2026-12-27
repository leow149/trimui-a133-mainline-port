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
	I xa[] = { 0x3098, 2, 0x3038 }, pa[] = { 0x3057, 16, 0x3056, 16, 0x3038 }; P x = eglCreateContext(d, n ? c : NULL, NULL, xa), s = n ? eglCreatePbufferSurface(d, c, pa) : NULL;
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
	void (*u4f)(I, F, F, F, F) = sym(hG, "glUniform4f");
	static const int lens[] = { 4, 40, 160 }, ns[] = { 1, 15, 60, 120, 240 }; U T2 = tex(W, H, tx);
	rt = tex(320, 240, NULL); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); glViewport(0, 0, 320, 240);
	glBindTexture(0x0DE1, st); printf("times in ms per 320x240 picture; strips:"); for (int j = 0; j < 5; j++) printf(" %d", ns[j]); printf("\n");
	int only = argc > 2 ? atoi(argv[2]) : -1; for (int li = 0; li < 3; li++) for (int mode = 0; mode < 3; mode++) { if (only >= 0 && only != li * 10 + mode) continue;
		static char src[30000], b[28000]; int n = sprintf(b, "vec4 a=vec4(uv,uv.yx)*k[0]+texture2D(t,uv);");
		for (int i = 0; i < lens[li]; i++) n += sprintf(b + n, "a=a*a.yzwx+k[%d];", (i * 7) & 31);
		sprintf(src, "precision highp float; varying vec2 uv; uniform sampler2D t; uniform vec4 k[32]; void main(){ %s gl_FragColor=a; }", b);
		U p = prog(src); glUseProgram(p); I l = gul(p, "k"); static F kv[128]; for (int j = 0; j < 128; j++) kv[j] = 0.3f + 0.001f * j; u4v(l, 32, kv);
		printf("length %3d, %-28s", lens[li], mode == 0 ? "draws, same state" : mode == 1 ? "texture changes per strip" : "uniforms change per strip");
		for (int j = only >= 0 ? 3 : 0; j < (only >= 0 ? 4 : 5); j++) { static F v[240 * 12]; int c = 0; for (int q = 0; q < ns[j]; q++) { F y0 = -1 + 2.0f * q / ns[j], y1 = -1 + 2.0f * (q + 1) / ns[j]; F z[] = { -1, y0, 1, y0, -1, y1, 1, y1 }; memcpy(v + c, z, sizeof z); c += 8; }
			glVertexAttribPointer(0, 2, 0x1406, 0, 0, v); double best = 1e9;
			for (int rep = 0; rep < (only >= 0 ? 60 : 6); rep++) { glClear(0x4000); glFinish(); double t = ms(); for (int f2 = 0; f2 < 4; f2++) { glClear(0x4000);
				if (!mode) for (int q = 0; q < ns[j]; q++) glDrawArrays(5, q * 4, 4); else for (int q = 0; q < ns[j]; q++) { if (mode == 2) u4f(l, 0.5f + q * 0.001f, 0.4f, 0.3f, 0.2f); else glBindTexture(0x0DE1, q & 1 ? st : T2); glDrawArrays(5, q * 4, 4); }
				glBindFramebuffer(0x8D40, 0); glBindFramebuffer(0x8D40, f); }
				glFinish(); t = (ms() - t) / 4; if (t < best) best = t; }
			printf(" %6.2f", best); }
		printf("  err %x\n", glGetError()); } }
	return 0;
}
