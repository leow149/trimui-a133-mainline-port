// glbin DIR: compiles our own small shaders with the system's OpenGL ES driver and saves each program binary, to learn
// how instructions are encoded from the compiler's output. Also checks that 8 blended layers are really all drawn.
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
	void (*gpb)(U, I, I *, U *, void *) = sym(hG, "glGetProgramBinary"); void (*gpv)(U, U, I *) = sym(hG, "glGetProgramiv");
	const char *dir = argc > 1 ? argv[1] : "."; char fn[300]; static unsigned char bin[1 << 20]; static unsigned char px[64 * 64 * 4];
	static const char *fs[] = {
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=texture2D(t,uv);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=vec4(uv,0.0,1.0);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b-c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=c*d-a*b;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=min(a*b,c*d);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=max(a*b,c*d);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b+c;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a+c;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b+c*(1.0-d);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*(1.0-b)+c*(1.0-d);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*(1.0-b)+c;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=-a*b+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b+c*(-d);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*a.w+c*(1.0-a.w);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a+c*(1.0-a.w);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a.wzyx*b+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a.yxwz*b+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a.xxxx*b+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b.wwww+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b.yyyy+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=b*a+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=c*b+a*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=d*c+b*a;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b+a*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=a*b+b*c;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=clamp(a*b+c*d,0.0,1.0);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=clamp(a*b+c,0.0,1.0);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=clamp(a,0.0,1.0)*b;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=vec4(a.x*b.x+c.x*d.x);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=vec4(a.y*b.x+c.x*d.x);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=vec4(a.x*b.y+c.x*d.x);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=vec4(a.x*b.x+c.y*d.x);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){gl_FragColor=vec4(a.x*b.x+c.x*d.y);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 x=texture2D(t,uv); gl_FragColor=x*a;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 x=texture2D(t,uv); gl_FragColor=x*a+c;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 x=texture2D(t,uv); gl_FragColor=x+c*(1.0-x.w);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 x=texture2D(t,uv); gl_FragColor=x*x.w+c*(1.0-x.w);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 x=texture2D(t,uv); gl_FragColor=x*b.w+c*(1.0-x.w);}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=texture2D(t,uv); gl_FragColor=x;}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=a; gl_FragColor=l;}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=texture2D(t,uv); gl_FragColor=x+l*(1.0-x.w);}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=texture2D(t,uv); gl_FragColor=x*x.w+l*(1.0-x.w);}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=texture2D(t,uv); gl_FragColor=x+l;}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=texture2D(t,uv); gl_FragColor=x*l;}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=a; gl_FragColor=l*a;}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=a; gl_FragColor=l*a+c;}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=a; gl_FragColor=a*a.w+l*(1.0-a.w);}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=a; gl_FragColor=a+l*(1.0-a.w);}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=a; gl_FragColor=a*b+l*d;}",
	"#extension GL_EXT_shader_framebuffer_fetch : require\nprecision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){vec4 l=gl_LastFragData[0]; vec4 x=a; gl_FragColor=l*b+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform highp vec4 a,b,c,d;void main(){gl_FragColor=a*b+c*d;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform highp vec4 a,b,c,d;void main(){gl_FragColor=a*b+c;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform highp vec4 a,b,c,d;void main(){gl_FragColor=a+c;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform highp vec4 a,b,c,d;void main(){gl_FragColor=a*b;}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){mediump vec2 z=uv; for(int i=0;i<24;i++) z=vec2(z.x*z.x-z.y*z.y,2.0*z.x*z.y)*0.7+a.xy; gl_FragColor=vec4(z,0.0,1.0);}",
	"precision mediump float; varying highp vec2 uv; uniform sampler2D t;uniform mediump vec4 a,b,c,d;void main(){highp vec2 z=uv; for(int i=0;i<24;i++) z=vec2(z.x*z.x-z.y*z.y,2.0*z.x*z.y)*0.7+a.xy; gl_FragColor=vec4(z,0.0,1.0);}",
	};
	printf("%s / %s\n%s\n", glGetString(0x1F01), glGetString(0x1F02), glGetString(0x1F03));
	U f, rt; glGenFramebuffers(1, &f); rt = tex(64, 64, NULL); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); glViewport(0, 0, 64, 64);
	static const F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, q);
	unsigned one = 0xff804020; U st = tex(1, 1, &one);
	for (int i = 0; i < sizeof(fs) / sizeof(*fs); i++) {
		U p = glCreateProgram(), v = glCreateShader(0x8B31), s = glCreateShader(0x8B30); I ok = 0, n = 0; U fmt = 0; char l[300] = "";
		const char *vs = "attribute vec2 p; varying highp vec2 uv; void main(){ uv=p*0.5+0.5; gl_Position=vec4(p,0.0,1.0); }";
		glShaderSource(v, 1, &vs, NULL); glCompileShader(v); glShaderSource(s, 1, &fs[i], NULL); glCompileShader(s); glGetShaderiv(s, 0x8B81, &ok);
		if (!ok) { glGetShaderInfoLog(s, 300, NULL, l); printf("%2d NOT COMPILED %s\n", i, l); continue; }
		glAttachShader(p, v); glAttachShader(p, s); glBindAttribLocation(p, 0, "p"); glLinkProgram(p); glUseProgram(p); glDrawArrays(5, 0, 4); glFinish();
		gpv(p, 0x8741, &n); if (n > 0 && n <= sizeof(bin)) gpb(p, sizeof(bin), &n, &fmt, bin); printf("%2d size %d format %x err %x  %s\n", i, n, fmt, glGetError(), strstr(fs[i], "main"));
		sprintf(fn, "%s/p%02d.bin", dir, i); P o = fopen(fn, "wb"); if (o) { fwrite(bin, 1, n > 0 ? n : 0, o); fclose(o); } }
	/* additive blending: every layer adds 10, so 8 layers must read back as 80 if all are drawn */
	unsigned ten = 0x0a0a0a0a; U tt = tex(1, 1, &ten); U p = prog("precision mediump float; varying highp vec2 uv; uniform sampler2D t; void main(){ gl_FragColor=texture2D(t,uv); }");
	glUseProgram(p); glBindTexture(0x0DE1, tt); glClearColor(0, 0, 0, 0); glClear(0x4000); glEnable(0x0BE2); glBlendFunc(1, 1); for (int i = 0; i < 8; i++) glDrawArrays(5, 0, 4);
	glReadPixels(0, 0, 64, 64, 0x1908, 0x1401, px); printf("8 layers of 10: %d (want 80)\n", px[4 * 700]);
	/* the same at full size, with 1 to 16 layers of 'over' blending of a 512x512 picture */
	static unsigned char pic[512 * 512 * 4]; for (int i = 0; i < sizeof(pic); i++) pic[i] = (i * 37) >> 3 & 127; U big = tex(720, 1280, NULL), pt = tex(512, 512, pic);
	glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, big, 0); glViewport(0, 0, 720, 1280); glBindTexture(0x0DE1, pt); glBlendFunc(1, 0x0303);
	for (int n = 1; n <= 16; n *= 2) { double v[15]; for (int k = 0; k < 15; k++) { double t0 = ms(); glClear(0x4000); for (int i = 0; i < n; i++) glDrawArrays(5, 0, 4); glFinish(); v[k] = ms() - t0; } qsort(v, 15, sizeof(double), cmp); printf("%2d layers over: %.2f ms\n", n, v[7]); }
	return 0;
}
