// glread: cost of reading a 320x240 picture back: glReadPixels, waiting, reading pixel by pixel and with memcpy.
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

	P (*mb)(U, long, long, U) = sym(hG, "glMapBufferRange"); void (*bs)(U, long, const void *, U) = ((P (*)(const char *))sym(hE, "eglGetProcAddress"))("glBufferStorageEXT"); P (*fs)(U, U) = sym(hG, "glFenceSync"); U (*cw)(P, U, unsigned long) = sym(hG, "glClientWaitSync"); void (*ds)(P) = sym(hG, "glDeleteSync");
	enum { W = 320, H = 240, N = 60 }; static U loc[W * H]; static unsigned short dst[W * H];
	U f, rt; glGenFramebuffers(1, &f); rt = tex(W, H, NULL); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); glViewport(0, 0, W, H);
	static const F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, q); glUseProgram(prog("#version 300 es\nprecision highp float; in vec2 uv; out vec4 o; void main(){ o=vec4(uv,0.5,1.0); }"));
	for (int mode = 0; mode < 3; mode++) {
		U pbo[2]; volatile U *m[2] = { 0, 0 }; glGenBuffers(2, pbo); for (int k = 0; k < 2; k++) { glBindBuffer(0x88EB, pbo[k]); if (mode == 0) { bs(0x88EB, W * H * 4, NULL, 0x1 | 0x40 | 0x80 | 0x200); m[k] = mb(0x88EB, 0, W * H * 4, 0x1 | 0x40 | 0x80); } else glBufferData(0x88EB, W * H * 4, NULL, 0x88E9); }
		double tr = 0, tw = 0, tp = 0, tc = 0; U sum = 0;
		for (int i = 0; i < N; i++) { glClearColor(i / 60.0f, 0, 0, 1); glClear(0x4000); glDrawArrays(5, 0, 4); glBindBuffer(0x88EB, mode == 2 ? 0 : pbo[0]);
			double a = ms(); glReadPixels(0, 0, W, H, 0x1908, 0x1401, mode == 2 ? loc : NULL); double b = ms(); tr += b - a; if (mode == 2) continue;
			if (mode == 0) { P s2 = fs(0x9117, 0); cw(s2, 1, 1000000000ul); ds(s2); } else m[0] = mb(0x88EB, 0, W * H * 4, 1); a = ms(); tw += a - b;
			for (int k = 0; k < W * H; k++) { U c = m[0][k]; dst[k ^ 1] = (c & 0xf8) << 8 | (c >> 5 & 0x7c0) | (c >> 18 & 0x3e) | 1; } b = ms(); tp += b - a;
			memcpy(loc, (const void *)m[0], sizeof loc); a = ms(); tc += a - b; sum += loc[5] + dst[7];
			if (mode == 1) ((unsigned char (*)(U))sym(hG, "glUnmapBuffer"))(0x88EB); }
		double b = ms(); for (int i = 0; i < N; i++) for (int k = 0; k < W * H; k++) { U c = ((volatile U *)loc)[k]; dst[k ^ 1] = (c & 0xf8) << 8 | (c >> 5 & 0x7c0) | (c >> 18 & 0x3e) | 1; } b = ms() - b;
		printf("%s: glReadPixels %.2f, wait/map %.2f, pixel loop %.2f (from normal memory %.2f), memcpy %.2f ms, err %x %u\n", mode == 0 ? "persistent" : mode == 1 ? "map" : "direct", tr / N, tw / N, tp / N, b / N, tc / N, glGetError(), sum); }
	return 0;
}
