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
	for (int k = 0; k < 100; k++) {
		static char src[30000], b[28000]; int n = sprintf(b, "float w0=k[0].x,w1=k[0].y,w2=k[1].x,w3=k[1].w,w4=k[2].z,w5=k[2].x,w6=k[3].y,w7=k[3].w; float v0=uv.x,v1=uv.y,v2=uv.x*0.7+0.1,v3=0.9-uv.y,v4=0.3,v5=uv.x*uv.y,v6=0.55,v7=uv.y+0.2;");
		int len = 20 + k; int open = 0;
		for (int i = 0; i < len; i++) for (int uni = 1; uni >= 0; uni--) {
			char a = uni ? 'w' : 'v', c2 = uni ? 'w' : (X() & 1 ? 'w' : 'v'); int d = X() & 7, x = X() & 7, y = X() & 7, z = X() & 7; F cst = ((int)(X() % 19) - 9) * 0.1f;
			if (i % 4 == 3) { int q = (i / 4) & 7; n += sprintf(b + n, "%c%d=%c%d/(1.0+abs(%c%d))+0.01;", a, q, a, q, a, q); }
			switch (X() % 10) {
			case 0: n += sprintf(b + n, "%c%d=%c%d*%c%d;", a, d, a, x, c2, y); break;
			case 1: n += sprintf(b + n, "%c%d=%c%d*%c%d-%c%d;", a, d, c2, x, a, y, a, z); break;
			case 2: n += sprintf(b + n, "%c%d=clamp(%c%d+%c%d,0.0,1.0);", a, d, a, x, c2, y); break;
			case 3: n += sprintf(b + n, "%c%d=fract(%c%d*3.0)+%.2f;", a, d, c2, x, cst); break;
			case 4: n += sprintf(b + n, "%c%d=sqrt(abs(%c%d))-%c%d*0.5;", a, d, a, x, c2, y); break;
			case 5: n += sprintf(b + n, "%c%d=%c%d>%c%d?%c%d:%c%d*0.7;", a, d, c2, x, a, y, a, z, c2, x); break;
			case 6: n += sprintf(b + n, "if(w%d>%.2f){%c%d=%c%d*%.2f+%c%d;%c%d=max(%c%d,%c%d);}else{%c%d=floor(%c%d*4.0)*0.25;}", x, cst, a, d, a, y, cst, c2, z, a, z, a, d, c2, x, a, d, a, y); break;
			case 7: n += sprintf(b + n, "%c%d=k[int(mod(abs(w%d)*7.0,4.0))].y*%c%d;", a, d, x, a, y); break;
			case 8: n += sprintf(b + n, "%c%d=dot(k[%d].xyz,vec3(%c%d,%c%d,%c%d))*0.3;", a, d, X() & 3, a, x, c2, y, a, z); break;
			case 9: if (uni) n += sprintf(b + n, "for(int i=0;i<4;i++){if(i>=cnt)break;w%d=w%d*0.6+k[i].z;}", d, d); else n += sprintf(b + n, "v%d+=texture2D(t,uv*w%d+vec2(w%d,w%d)).x;", d, x, y, z); break; } }
		if (argc > 2) n = sprintf(b, "vec4 a=texture2D(t,uv*(1.0/k[%d].x)); if(a.%c<fract(k[%d].y*3.7)*%s) discard; float v0=a.x,v1=a.y,v5=uv.x,v6=0.5,v3=a.z,v7=0.7,v2=a.w,w2=0.4,w4=0.1,w1=0.2,w7=0.3;", k & 3, "xyzw"[k >> 4 & 3], k >> 2 & 3, k & 64 ? "uv.x" : "0.9");
		strcpy(b + n, "o=fract(abs(vec4(v0+w4+uv.x,v1-v5+w1,w2+v6,v3+w7*v7))*1.7);");
		sprintf(src, "precision highp float; precision highp int; varying vec2 uv; uniform sampler2D t; uniform vec4 k[4]; uniform int cnt; void main(){ vec4 o; %s gl_FragColor=o; }", b);
		U p = prog(src); glUseProgram(p); I l = gul(p, "k"), lc = gul(p, "cnt"); glBindTexture(0x0DE1, st); glClearColor(0.2, 0.4, 0.6, 0.8); glClear(0x4000);
		glEnable(0x0C11);
		for (int q2 = 0; q2 < 64; q2++) { F kv[16]; for (int j = 0; j < 16; j++) kv[j] = ((int)(X() % 2001) - 1000) * 0.0015f; int q3 = q2 & 15; if (q2 & 16) { for (int j = 0; j < 16; j++) kv[j] = 0.125f * (q3 + j); }
			sc((q3 & 3) * 64, (q3 >> 2) * 64 + (q2 >> 4) * 16, 64, 16); u4v(l, 4, kv); u1i(lc, q2 % 5); glDrawArrays(5, 0, 4); }
		glDisable(0x0C11); glReadPixels(0, 0, W, H, 0x1908, 0x1401, px);
		U h = 2166136261u; for (int i = 0; i < W * H * 4; i++) h = (h ^ px[i]) * 16777619u; if (out) fwrite(px, 1, W * H * 4, out);
		double t = ms(); for (int i = 0; i < 20; i++) glDrawArrays(5, 0, 4); glFinish(); t = ms() - t; printf("%2d %08x %.2f ms err %x\n", k, h, t / 20, glGetError()); } }
	if (out) fclose(out); return 0;
}
