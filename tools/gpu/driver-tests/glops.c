// glops OUT: targeted shaders (rounding, array layers, integer, selects), 32 pictures. Compare two drivers like glcrc.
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
static const char *sh[] = {
"o=vec4(trunc(uv.x*20.0-10.0),trunc(uv.y*20.0-10.0),trunc(k[0].x*uv.x*9.0),trunc(-uv.y*3.0))*0.1+0.5;",
"ivec2 i=ivec2(uv*512.0-128.0); o=vec4(i.x&255,i.y&255,(i.x*i.y)&255,255)/255.0;",
"float a=trunc(uv.x*4.0-2.0); o=vec4(1.0/a>0.0?1.0:0.0,a==0.0?1.0:0.0,abs(a)*0.4,1.0);",
"vec2 v=(uv*64.0-32.0)*0.25; o=vec4(trunc(v)-floor(v),trunc(v)*0.05+0.5);",
"float b=k[1].x*1e9*(uv.x-0.5); o=vec4(trunc(b)==b?1.0:0.0,trunc(uv.x*3.0+k[0].y)*0.2+0.5,uv);",
"o=texelFetch(t,ivec2(uv*300.0-20.0)&255,0);",
"o=texelFetch(t,clamp(ivec2(uv*300.0+k[0].xy*50.0),ivec2(0),ivec2(255)),0);",
"o=texture(ar,vec3(uv,0.0));",
"o=texture(ar,vec3(uv.yx,0.4));",
"o=texture(ar,vec3(uv,-3.0));",
"o=texture(ar,vec3(uv,0.6));",
"o=texture(ar,vec3(uv,1.0));",
"o=texture(ar,vec3(uv,k[0].x*4.0));",
"o=texture(ar,vec3(uv,uv.x*4.0));",
"o=texture(ar,vec3(uv,9.0));",
"o=texture(ar,vec3(uv*2.0,0.0),1.0)+textureLod(ar,vec3(uv,0.0),0.0)*0.25;",
"o=textureLod(ar,vec3(uv,0.0),1.0);",
"o=textureLod(ar,vec3(uv,2.0),k[1].x*2.0);",
"o=texelFetch(ar,ivec3(ivec2(uv*63.0),0),0);",
"o=texelFetch(ar,ivec3(ivec2(uv*63.0),2),0);",
"o=texelFetch(ar,ivec3(ivec2(uv*31.0),0),1);",
"vec4 a=texture(ar,vec3(uv,0.0)); vec4 b=texture(ar,vec3(uv,3.0)); o=a*k[0].x+b*(1.0-k[0].x);",
"o=vec4(uv*1234.5-617.1,uv.x*0.123,uv.y*7.77); o=fract(o*3.21+vec4(0.11,0.22,0.33,0.44));",
"vec3 c=vec3(uv,0.7); c=c*k[0].x+k[0].y; c=c*k[1].x+k[1].y; c=clamp(c,0.13,0.87); c=c*k[2].z+0.37; o=vec4(c,1.0);",
"float s=0.0; if(uv.x>0.31){s=uv.x*3.3-uv.y; s=fract(s*17.7)+0.013; if(uv.y>0.41){s=s*k[0].x+0.77; s-=floor(s*0.51)*1.93;} else s=s*1.23-uv.y*0.45;} o=vec4(s,fract(s*2.9),uv);",
"float h=dot(floor(uv*64.0),vec2(12.9898,78.233)); float n=fract(sin(h)*43758.5453); if(n<0.2) discard; o=vec4(n,n*n,uv.x,1.0);",
"vec2 m=vec2(64.0,48.0); vec2 q=uv*400.0-133.0; vec2 w=q-m*floor(q/m); vec2 z=mod(q,m*2.0); vec2 r=mix(w,m*2.0-z-1.0,step(m,z)); o=vec4(w/m,r/m*0.5+0.25);",
"vec2 q=uv*200.0-50.0; q=clamp(q,k[0].xy*20.0,k[1].xy*60.0+64.0); vec2 f=fract(q); ivec2 i=ivec2(floor(q)); vec4 a=texelFetch(t,i&255,0),b=texelFetch(t,(i+ivec2(1,0))&255,0),c=texelFetch(t,(i+ivec2(0,1))&255,0); o=f.x+f.y<1.0?a+(b-a)*f.x+(c-a)*f.y:b*0.5+c*0.5;",
"o=vec4(roundEven(uv*9.0-4.5),round(uv*7.0-3.0))*0.1+0.5;",
"o=vec4(ceil(uv*9.0-4.5),floor(uv*7.0-3.0))*0.1+0.5;",
"float s=uv.x; for(int i=0;i<cnt;i++){ if(s>0.61) s=s*0.57+0.031; else {s=s*1.37+k[i&3].x*0.21; s=abs(s)-0.017;} } o=vec4(s,s*s,uv);",
"uint u=uint(uv.x*65535.0)^(uint(uv.y*65535.0)<<16); u=u*1664525u+1013904223u; u^=u>>16; o=vec4(u&255u,(u>>8)&255u,(u>>16)&255u,255u)/255.0;" };
	void (*t3)(U, I, I, I, I, I, I, U, U, const void *) = sym(hG, "glTexImage3D"); void (*at)(U) = sym(hG, "glActiveTexture"); U ta; at(0x84C1); glGenTextures(1, &ta); glBindTexture(0x8C1A, ta);
	for (int l = 0; l < 7; l++) { static unsigned char a3[64 * 64 * 4 * 4]; int w = 64 >> l; for (int i = 0; i < w * w * 4 * 4; i++) a3[i] = (i * 41 + l * 57 + i / (w * w * 4) * 60 + (i >> 6) * 19); t3(0x8C1A, l, 0x8058, w, w, 4, 0, 0x1908, 0x1401, a3); }
	glTexParameteri(0x8C1A, 0x2801, 0x2703); glTexParameteri(0x8C1A, 0x2800, 0x2601); at(0x84C0);
	for (int k = 0; k < (int)(sizeof sh / sizeof *sh); k++) { static char src[4000];
		sprintf(src, "#version 300 es\nprecision highp float; precision highp int; precision highp sampler2DArray; in vec2 uv; out vec4 o; uniform sampler2D t; uniform sampler2DArray ar; uniform vec4 k[4]; uniform int cnt; void main(){ o=vec4(0.0); %s }", sh[k]);
		U p = prog(src); glUseProgram(p); I l = gul(p, "k"); { I a2 = gul(p, "ar"); if (a2 >= 0) u1i(a2, 1); } I lc = gul(p, "cnt"); glBindTexture(0x0DE1, st); glClearColor(0.2, 0.4, 0.6, 0.8); glClear(0x4000);
		glEnable(0x0C11);
		for (int q2 = 0; q2 < 64; q2++) { F kv[16]; for (int j = 0; j < 16; j++) kv[j] = ((int)(X() % 2001) - 1000) * 0.0015f; int q3 = q2 & 15; if (q2 & 16) { for (int j = 0; j < 16; j++) kv[j] = 0.125f * (q3 + j); }
			sc((q3 & 3) * 64, (q3 >> 2) * 64 + (q2 >> 4) * 16, 64, 16); u4v(l, 4, kv); u1i(lc, q2 % 5); glDrawArrays(5, 0, 4); }
		glDisable(0x0C11); glReadPixels(0, 0, W, H, 0x1908, 0x1401, px);
		U h = 2166136261u; for (int i = 0; i < W * H * 4; i++) h = (h ^ px[i]) * 16777619u; if (out) fwrite(px, 1, W * H * 4, out);
		double t = ms(); for (int i = 0; i < 20; i++) glDrawArrays(5, 0, 4); glFinish(); t = ms() - t; printf("%2d %08x %.2f ms err %x\n", k, h, t / 20, glGetError()); } }
	if (out) fclose(out); return 0;
}
