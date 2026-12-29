// glcmp: the same small OpenGL ES 2 tests for the stock firmware and for Mesa (libraries via dlopen, off-screen).
// Mesa: EGL_PLATFORM=surfaceless ./glcmp      Prints ms per frame (median), 720x1280 render target.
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
int main(void)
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
	const int W = 720, H = 1280; unsigned char *px = malloc(W * H * 4); for (int i = 0; i < W * H * 4; i++) px[i] = i * 7 + (i >> 9);
	U rt = tex(W, H, NULL), src = tex(W, H, px), small = tex(640, 480, px), fb; glGenFramebuffers(1, &fb); glBindFramebuffer(0x8D40, fb);
	glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("fbo\n"); return 1; } glViewport(0, 0, W, H);
	U pf = prog("precision mediump float; varying vec2 uv; void main(){ gl_FragColor=vec4(0.2,0.6,0.4,1.0); }");
	U pt = prog("precision mediump float; varying vec2 uv; uniform sampler2D t; void main(){ gl_FragColor=texture2D(t,uv); }");
	U ph = prog("precision highp float; varying vec2 uv; void main(){ vec2 z=uv; for(int i=0;i<48;i++) z=vec2(z.x*z.x-z.y*z.y,2.0*z.x*z.y)*0.7+uv*0.3; gl_FragColor=vec4(z,0.0,1.0); }");
	const int T = 60000; F *v = malloc(T * 6 * sizeof(F)), q[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
	for (int i = 0; i < T; i++) { F a = (i % 300) / 150.f - 1, b = (i / 300) / 100.f - 1; F o[6] = { a, b, a + .006f, b, a, b + .009f }; memcpy(v + i * 6, o, 24); }
	U vb[2]; glGenBuffers(2, vb); glBindBuffer(0x8892, vb[1]); glBufferData(0x8892, T * 24, v, 0x88E4); glBindBuffer(0x8892, vb[0]); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0);
	const char *nm[] = { "clear + flat", "textured", "2 layers, blended", "8 layers, blended", "640x480 scaled up", "heavy shader", "60000 triangles", "upload 640x480 + draw", "draw + read back" };
	for (int k = 0; k < 9; k++) {
		double r[60]; glBindBuffer(0x8892, vb[k == 6]); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL);
		glUseProgram(k == 0 || k == 6 ? pf : k == 5 ? ph : pt); glBindTexture(0x0DE1, k == 4 || k == 7 ? small : src); if (k == 2 || k == 3) glEnable(0x0BE2); else glDisable(0x0BE2); glBlendFunc(0x0302, 0x0303);
		for (int i = 0; i < 70; i++) { double t = ms(); glClearColor(i / 70.f, 0, 0, 1); glClear(0x4000); if (k == 7) glTexSubImage2D(0x0DE1, 0, 0, 0, 640, 480, 0x1908, 0x1401, px + (i & 15) * 4);
			for (int j = 0; j < (k == 2 ? 2 : k == 3 ? 8 : 1); j++) glDrawArrays(k == 6 ? 4 : 5, 0, k == 6 ? T * 3 : 4);
			if (k == 8) glReadPixels(0, 0, W, H, 0x1908, 0x1401, px); else glFinish(); if (i >= 10) r[i - 10] = ms() - t; }
		qsort(r, 60, sizeof *r, cmp); printf("%-22s %7.2f ms  (min %.2f)\n", nm[k], r[30], r[0]);
	}
	printf("error %x\n", glGetError()); return 0;
}
