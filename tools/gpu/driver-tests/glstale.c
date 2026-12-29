// glstale [ROUNDS]: checks every pixel read back for stale CPU caches. Based on glcrc: draws random and typical shaders off-screen, writes the pixels to OUT, prints a hash and the time of each.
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


	P (*mb)(U, long, long, U) = sym(hG, "glMapBufferRange"); unsigned char (*um)(U) = sym(hG, "glUnmapBuffer");
	enum { MW = 640, MH = 480 }; static U got[MW * MH], src[MW * MH]; int rounds = argc > 1 ? atoi(argv[1]) : 300, bad = 0; U r = 12345;
	static const int sz[][2] = { { 320, 240 }, { 640, 480 }, { 37, 23 }, { 5, 3 }, { 256, 1 }, { 1, 200 } };
	static const char *nm[] = { "readpixels", "pbo", "pbo-reused", "upload" }; int fail[4] = { 0 }, runs[4] = { 0 };
	U f, pb; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glGenBuffers(1, &pb);
	glBindBuffer(0x88EB, pb); glBufferData(0x88EB, sizeof got, NULL, 0x88E9); glBindBuffer(0x88EB, 0);
	U rt[6]; for (int k = 0; k < 6; k++) rt[k] = tex(sz[k][0], sz[k][1], NULL);
	for (int i = 0; i < rounds; i++) for (int mode = 0; mode < 4; mode++) {
		int k = (r = r * 1103515245u + 12345u) >> 16, w, h; k %= 6; w = sz[k][0]; h = sz[k][1]; U col = (r >> 8 & 0xffffff) | 0xff000000u;
		glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt[k], 0); glViewport(0, 0, w, h);
		if (mode == 3) { for (int j = 0; j < w * h; j++) src[j] = col ^ (U)j * 2654435761u; glBindTexture(0x0DE1, rt[k]); glTexSubImage2D(0x0DE1, 0, 0, 0, w, h, 0x1908, 0x1401, src); }
		else { glClearColor((col & 255) / 255.0f, (col >> 8 & 255) / 255.0f, (col >> 16 & 255) / 255.0f, 1); glClear(0x4000); }
		memset(got, 0x55, sizeof got); U own = pb;
		if (mode == 1) { glGenBuffers(1, &own); glBindBuffer(0x88EB, own); glBufferData(0x88EB, w * h * 4, NULL, 0x88E9); } else if (mode == 2) glBindBuffer(0x88EB, pb);
		if (mode == 1 || mode == 2) { glReadPixels(0, 0, w, h, 0x1908, 0x1401, NULL); P m = mb(0x88EB, 0, w * h * 4, 1); if (!m) { printf("map failed\n"); return 1; } memcpy(got, m, w * h * 4); um(0x88EB); glBindBuffer(0x88EB, 0);
			if (mode == 1) ((void (*)(I, const U *))sym(hG, "glDeleteBuffers"))(1, &own); }
		else glReadPixels(0, 0, w, h, 0x1908, 0x1401, got);
		int e = 0; for (int j = 0; j < w * h; j++) e += got[j] != (mode == 3 ? src[j] : col);
		runs[mode]++; if (e) { fail[mode]++; bad++; if (1) { int j0 = -1, j1 = 0; for (int j = 0; j < w * h; j++) if (got[j] != (mode == 3 ? src[j] : col)) { if (j0 < 0) j0 = j; j1 = j; } printf("%s %dx%d round %d: %d wrong pixels, first %d last %d, want %08x got %08x %08x %08x\n", nm[mode], w, h, i, e, j0, j1, col, got[j0], got[j0 + 1], got[j1]); } }
	}
	for (int m = 0; m < 4; m++) printf("%s: %d of %d wrong\n", nm[m], fail[m], runs[m]);
	int hbad = 0, hrun = 0; static unsigned short hs[256 * 64 * 4], hg[256 * 64 * 4]; static const unsigned short hv[] = { 0, 0x3c00, 0x3800, 0xbc00, 0x4248, 0x5640 };
	((void (*)(U, I))sym(hG, "glPixelStorei"))(0xCF5, 1);
	for (int i = 0; i < rounds / 4; i++) { int w = 1 + i * 7 % 256, h = 1 + i * 5 % 64; for (int j = 0; j < w * h * 4; j++) hs[j] = hv[(j + j / 5 + i) % 6];
		U t; glGenTextures(1, &t); glBindTexture(0x0DE1, t); glTexParameteri(0x0DE1, 0x2801, 0x2600); glTexParameteri(0x0DE1, 0x2800, 0x2600); glTexImage2D(0x0DE1, 0, 0x881A, w, h, 0, 0x1908, 0x140B, hs);
		glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, t, 0); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("half: no float target\n"); break; }
		glBindBuffer(0x88EB, pb); glReadPixels(0, 0, w, h, 0x1908, 0x140B, NULL); P m = mb(0x88EB, 0, w * h * 8, 1); if (!m) { printf("half: map failed\n"); break; } memcpy(hg, m, w * h * 8); um(0x88EB); glBindBuffer(0x88EB, 0);
		int e = 0, f0 = -1; for (int j = 0; j < w * h * 4; j++) if (hg[j] != hs[j]) { e++; if (f0 < 0) f0 = j; } hrun++; if (e) { bad++; if (hbad++ < 3) printf("half %dx%d: %d wrong, first %d want %04x got %04x\n", w, h, e, f0, hs[f0], hg[f0]); } }
	printf("half: %d of %d wrong\n", hbad, hrun);
	printf("GL error %x, %s\n", glGetError(), bad ? "FAILED" : "ok"); return bad != 0;
}
