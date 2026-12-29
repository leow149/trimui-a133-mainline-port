// gldb OUT [SEED] [ITER]: replays the state changes of a recorded job (gldb-job.txt) with changing depth bias values, 60 pictures. Hangs the GPU if a table entry is used again after more than two were in use.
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
	const char *vs = "#version 300 es\nin vec2 p; out vec2 uv; void main(){ uv=p*0.5+0.5; gl_Position=vec4(p,0.0,1.0); }";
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
	I ca[] = { 0x3033, 1, 0x3040, 0x44, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3038 }; eglChooseConfig(d, ca, &c, 1, &n);
	I xa[] = { 0x3098, 3, 0x3038 }, pa[] = { 0x3057, 16, 0x3056, 16, 0x3038 }; P x = eglCreateContext(d, n ? c : NULL, NULL, xa), s = n ? eglCreatePbufferSurface(d, c, pa) : NULL;
	if (!eglMakeCurrent(d, s, s, x)) { printf("eglMakeCurrent %x n=%d\n", eglGetError(), n); return 1; }
#define L(f) f = sym(hG, #f)
	L(glGenTextures); L(glBindTexture); L(glTexParameteri); L(glTexImage2D); L(glTexSubImage2D); L(glGenFramebuffers); L(glBindFramebuffer); L(glFramebufferTexture2D);
	L(glCheckFramebufferStatus); L(glViewport); L(glClear); L(glClearColor); L(glFinish); L(glReadPixels); L(glCreateShader); L(glShaderSource); L(glCompileShader); L(glGetShaderiv);
	L(glGetShaderInfoLog); L(glCreateProgram); L(glAttachShader); L(glBindAttribLocation); L(glLinkProgram); L(glUseProgram); L(glEnableVertexAttribArray); L(glVertexAttribPointer);
	L(glDrawArrays); L(glEnable); L(glDisable); L(glBlendFunc); L(glGetString); L(glGetError); L(glGenBuffers); L(glBindBuffer); L(glBufferData);
	printf("%s / %s\n", glGetString(0x1F01), glGetString(0x1F02));
	/* gldb OUT [SEED] [ITER]: replay the recorded state sequence of a job with random triangles; ITER: shader cost */
	FILE *jf = fopen("gldb-job.txt", "r"); void *out = fopen(argv[1], "wb"); static unsigned char px[256 * 256 * 4]; I FR = 60, D = 0, TOT = 0; U rnd = argc > 2 ? atoi(argv[2]) : 77; I IT = argc > 3 ? atoi(argv[3]) : 4; enum { W = 320, H = 290, M = 2000 };
	static struct { I n, top; F a, b; I zt, zw, zo, bl, cu, x, y, w, h, at; } q[M];
	while (D < M && fscanf(jf, "%d %d %f %f %d %d %d %d %d %d %d %d %d", &q[D].n, &q[D].top, &q[D].a, &q[D].b, &q[D].zt, &q[D].zw, &q[D].zo, &q[D].bl, &q[D].cu, &q[D].x, &q[D].y, &q[D].w, &q[D].h) == 13) { q[D].at = TOT; TOT += q[D].n; D++; }
	void (*po)(F, F) = sym(hG, "glPolygonOffset"); void (*df)(U) = sym(hG, "glDepthFunc"); void (*dm)(unsigned char) = sym(hG, "glDepthMask"); void (*sc)(I, I, I, I) = sym(hG, "glScissor"); void (*cf)(U) = sym(hG, "glCullFace");
	void (*gr)(I, U *) = sym(hG, "glGenRenderbuffers"); void (*br)(U, U) = sym(hG, "glBindRenderbuffer"); void (*rs)(U, U, I, I) = sym(hG, "glRenderbufferStorage"); void (*fr)(U, U, U, U) = sym(hG, "glFramebufferRenderbuffer");
	U f, rt, rb; glGenFramebuffers(1, &f); rt = tex(W, H, NULL); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0);
	gr(1, &rb); br(0x8D41, rb); rs(0x8D41, 0x81A6, W, H); fr(0x8D40, 0x8D00, 0x8D41, rb); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("fb\n"); return 1; }
	U p = glCreateProgram(), sh[2] = { glCreateShader(0x8B31), glCreateShader(0x8B30) }; I ok; char fsrc[600];
	sprintf(fsrc, "#version 300 es\nprecision highp float; in vec4 c; out vec4 o; void main(){ vec3 z=c.xyz; for(int i=0;i<%d;i++) z=sin(z*3.0+c.zxy); o=vec4(z,0.5); }", IT);
	const char *src[2] = { "#version 300 es\nin vec4 p; out vec4 c; void main(){ c=p*0.5+0.5; gl_Position=p; }", fsrc };
	for (int i = 0; i < 2; i++) { glShaderSource(sh[i], 1, &src[i], NULL); glCompileShader(sh[i]); glGetShaderiv(sh[i], 0x8B81, &ok); if (!ok) { printf("shader\n"); return 1; } glAttachShader(p, sh[i]); }
	glBindAttribLocation(p, 0, "p"); glLinkProgram(p); glUseProgram(p);
#define X() (rnd ^= rnd << 13, rnd ^= rnd >> 17, rnd ^= rnd << 5, rnd >> 4)
#define RF() ((X() % 2001) / 1000.0f - 1.0f)
	F *v = malloc(TOT * 16); for (int i = 0; i < D; i++) { F cx = RF() * 0.5f - 0.5f, cy = RF() * 0.5f - 0.5f, z = RF() * 0.9f, r = (i % 5) ? 0.2f : 0.9f;
		for (int k = 0; k < q[i].n; k++) { F *w = v + (q[i].at + k) * 4; w[0] = cx + RF() * r; w[1] = cy + RF() * r; w[2] = z + RF() * 0.4f; w[3] = 1; } }
	U vb; glGenBuffers(1, &vb); glBindBuffer(0x8892, vb); glBufferData(0x8892, TOT * 16, v, 0x88E4); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 4, 0x1406, 0, 0, NULL);
	glViewport(0, 0, 640, 640); glEnable(0x8037); glEnable(0x0C11); glBlendFunc(0x0302, 0x0303); double t0 = ms();
	for (int a = 0; a < FR; a++) { if (a) { for (int i = 0; i < D; i++) { F cx = RF() * 0.5f - 0.5f, cy = RF() * 0.5f - 0.5f, z = RF() * 0.9f, r = (i % 5) ? 0.2f : 0.9f; 		for (int k = 0; k < q[i].n; k++) { F *w = v + (q[i].at + k) * 4; w[0] = cx + RF() * r; w[1] = cy + RF() * r; w[2] = z + RF() * 0.4f; w[3] = 1; } } glBufferData(0x8892, TOT * 16, v, 0x88E4); } dm(1); sc(0, 0, W, H); glClear(0x4100);
		for (int i = 0; i < D; i++) { if (q[i].zt) glEnable(0x0B71); else glDisable(0x0B71); dm(q[i].zw); df(0x0200 + q[i].zo); if (q[i].bl) glEnable(0x0BE2); else glDisable(0x0BE2);
			if (q[i].cu) glEnable(0x0B44); else glDisable(0x0B44); { static const F fa[] = { 0, -3, 2, -1, 0.5f, 4, -6 }; I m = a % 3 == 0 ? 2 : a % 3 == 1 ? 7 : 1000, u = i / 7 % m; if (a % 4 == 3 && i % 5 == 0) glDisable(0x8037); else glEnable(0x8037); po(fa[u % 7], u * 300.0f); } sc(q[i].x, q[i].y, q[i].w, q[i].h); glDrawArrays(q[i].top == 4 ? 5 : 4, q[i].at, q[i].n); } glFinish(); glReadPixels(0, 20, 256, 256, 0x1908, 0x1401, px); fwrite(px, 1, sizeof px, out); }
	printf("%d draws, %d vertices: %.2f ms per frame, error %x\n", D, TOT, (ms() - t0) / FR, glGetError()); return 0;
}
