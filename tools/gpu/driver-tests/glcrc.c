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
	for (int k = 0; k < 8 + 2 + R; k++) {
		static char src[9000], b[8000]; int n = 0;
		if (k < 8) strcpy(b, fix[k]); else if (k < 10) strcpy(b, "o=texture2D(t,uv)*vec4(1.0,0.8,0.6,0.5+0.5*uv.y);");
		else { /* v[0..7]: chains of multiply, add, multiply-add with signs, constants and clamps */
			n = sprintf(b, "float v0=uv.x,v1=uv.y,v2=uv.x*0.7+0.1,v3=0.9-uv.y,v4=0.3,v5=uv.x*uv.y,v6=0.55,v7=uv.y+0.2;");
			for (int i = 0; i < 60; i++) { int d = X() & 7, a = X() & 7, c = X() & 7, e = X() & 7; const char *g = X() & 1 ? "-" : ""; F cst = ((int)(X() % 19) - 9) * 0.1f;
				if (i % 4 == 3) { int z = (i / 4) & 7; n += sprintf(b + n, "v%d=v%d/(1.0+abs(v%d))+0.01;", z, z, z); } /* keep values finite */
				switch (X() % 7) {
				case 0: n += sprintf(b + n, "v%d=v%d*v%d;", d, a, c); break;
				case 1: n += sprintf(b + n, "v%d=%sv%d+v%d*0.5;", d, g, a, c); break;
				case 2: n += sprintf(b + n, "v%d=v%d*v%d+%sv%d;", d, a, c, g, e); break;
				case 3: n += sprintf(b + n, "v%d=v%d*%.2f+%sv%d;", d, a, cst, g, e); break;
				case 4: n += sprintf(b + n, "v%d=clamp(v%d+v%d,0.0,1.0);", d, a, c); break;
				case 5: n += sprintf(b + n, "v%d=abs(v%d)*%.2f-abs(v%d);", d, a, cst, e); break;
				case 6: n += sprintf(b + n, "v%d=fract(v%d*3.0);v%d=v%d;", d, a, a, c); break; } }
			strcpy(b + n, "o=fract(abs(vec4(v0+v4+uv.x,v1-v5+uv.y,v2+v6,v3+v7))*3.0);"); }
		if (k >= 80) { /* the same kind of shader, but reading uniforms in all operand positions */
			static char c[9000]; int m = 0; for (char *q = b; *q; q++) { if (!strncmp(q, "0.5;", 4)) { m += sprintf(c + m, "k.x;"); q += 3; } else if (!strncmp(q, "0.0,1.0)", 8) && (q - b) % 3) { m += sprintf(c + m, "k.y,k.z)"); q += 7; } else if (!strncmp(q, "0.01;", 5)) { m += sprintf(c + m, "k.w;"); q += 4; } else if (!strncmp(q, "abs(v1)", 7)) { m += sprintf(c + m, "max(k.x,v1)"); q += 6; } else if (!strncmp(q, "v2*v", 4)) { m += sprintf(c + m, "k.x*v"); q += 3; } else if (!strncmp(q, "+v3", 3)) { m += sprintf(c + m, "+k.z-v3"); q += 2; } else c[m++] = *q; } c[m] = 0; strcpy(b, c); }
		sprintf(src, "precision highp float; varying vec2 uv; uniform sampler2D t; uniform vec4 k; void main(){ vec4 o; %s gl_FragColor=o; }", b);
		U p = prog(src); glUseProgram(p); { I (*gul)(U, const char *) = sym(hG, "glGetUniformLocation"); void (*u4)(I, F, F, F, F) = sym(hG, "glUniform4f"); I l = gul(p, "k"); if (l >= 0) u4(l, 0.5f, 0.0f, 1.0f, 0.01f); } glBindTexture(0x0DE1, st); glClearColor(0.2, 0.4, 0.6, 0.8); glClear(0x4000);
		if (k == 8) { glEnable(0x0BE2); glBlendFunc(1, 0x0303); } if (k == 9) { glEnable(0x0BE2); glBlendFunc(0x0302, 0x0303); }
		glDrawArrays(5, 0, 4); if (k == 8 || k == 9) glDrawArrays(5, 0, 4); glDisable(0x0BE2); glReadPixels(0, 0, W, H, 0x1908, 0x1401, px);
		U h = 2166136261u; for (int i = 0; i < W * H * 4; i++) h = (h ^ px[i]) * 16777619u; if (out) fwrite(px, 1, W * H * 4, out);
		double t = ms(); for (int i = 0; i < 20; i++) glDrawArrays(5, 0, 4); glFinish(); t = ms() - t; printf("%2d %08x %.2f ms err %x\n", k, h, t / 20, glGetError()); }
	if (out) fclose(out); return 0;
}
