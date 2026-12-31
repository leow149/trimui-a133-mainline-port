// glbench: single-purpose GPU tests, off-screen, no emulator. Prints one rate per test (median of the frames in about 0.8 s).
// EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
#define main unused_main
#include "../../tools/gpu/driver-tests/gl.inc"
#undef main
#define L(f) f = sym(hG, #f)
G(void, glDispatchCompute, (U, U, U)); G(void, glBindBufferBase, (U, U, U)); G(void, glMemoryBarrier, (U));
G(void, glGetProgramiv, (U, U, I *)); G(void, glUniform1f, (I, F)); G(I, glGetUniformLocation, (U, const char *));
#define W 1024
G(void, glFlush, (void));
static U comp(const char *s)
{
	U p = glCreateProgram(), c = glCreateShader(0x91B9); I ok; char l[400];
	glShaderSource(c, 1, &s, NULL); glCompileShader(c); glGetShaderiv(c, 0x8B81, &ok); if (!ok) { glGetShaderInfoLog(c, 400, NULL, l); printf("compute: %s\n", l); exit(1); }
	glAttachShader(p, c); glLinkProgram(p); glGetProgramiv(p, 0x8B82, &ok); if (!ok) { printf("link\n"); exit(1); } return p;
}
static U prog3(const char *fs)
{
	const char *vs = "#version 300 es\nin vec2 p; out vec2 uv; void main(){ uv=p; gl_Position=vec4(p,0.0,1.0); }"; U p = glCreateProgram(); I ok; char l[400];
	for (int k = 0; k < 2; k++) { U s = glCreateShader(k ? 0x8B30 : 0x8B31); glShaderSource(s, 1, k ? &fs : &vs, NULL); glCompileShader(s); glGetShaderiv(s, 0x8B81, &ok); if (!ok) { glGetShaderInfoLog(s, 400, NULL, l); printf("shader: %s\n", l); exit(1); } glAttachShader(p, s); }
	glBindAttribLocation(p, 0, "p"); glLinkProgram(p); glGetProgramiv(p, 0x8B82, &ok); if (!ok) { printf("link\n"); exit(1); } return p;
}
int main(int ac, char **av)
{
	glinit();
	L(glGenTextures); L(glBindTexture); L(glTexParameteri); L(glTexImage2D); L(glGenFramebuffers); L(glBindFramebuffer); L(glFramebufferTexture2D);
	L(glCheckFramebufferStatus); L(glViewport); L(glClear); L(glClearColor); L(glFinish); L(glReadPixels); L(glCreateShader); L(glShaderSource); L(glCompileShader); L(glGetShaderiv);
	L(glGetShaderInfoLog); L(glCreateProgram); L(glAttachShader); L(glBindAttribLocation); L(glLinkProgram); L(glUseProgram); L(glEnableVertexAttribArray); L(glVertexAttribPointer);
	L(glDrawArrays); L(glEnable); L(glDisable); L(glBlendFunc); L(glGetString); L(glGetError); L(glGenBuffers); L(glBindBuffer); L(glBufferData);
	L(glFlush); L(glDispatchCompute); L(glBindBufferBase); L(glMemoryBarrier); L(glGetProgramiv); L(glUniform1f); L(glGetUniformLocation);
	if (!strstr(glGetString(0x1F01), "PowerVR")) { printf("not the GPU: %s\n", glGetString(0x1F01)); return 2; }
	unsigned char *px = malloc(2048 * 2048 * 4); for (int i = 0; i < 2048 * 2048 * 4; i++) px[i] = i * 7 + (i >> 9);
	U rt = tex(W, W, NULL), small = tex(32, 32, px), big = tex(2048, 2048, px), fb; glGenFramebuffers(1, &fb); glBindFramebuffer(0x8D40, fb);
	glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("fbo\n"); return 2; } glViewport(0, 0, W, W);
	U p0 = prog("precision mediump float; varying vec2 uv; void main(){ gl_FragColor=vec4(uv,0.4,1.0); }"); F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
	U vb; glGenBuffers(1, &vb); glBindBuffer(0x8892, vb); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL); glUseProgram(p0);
	p0 = prog("precision highp float; varying vec2 uv; void main(){ vec2 v=abs(uv)*0.45; gl_FragColor=vec4(v,v.y*0.5+0.1,v.x*0.7+0.05); }"); glUseProgram(p0);
	if (ac > 2) { char *t = calloc(1, 20000); FILE *g = fopen(av[2], "rb"); fread(t, 1, 19999, g); fclose(g); p0 = prog3(t); glUseProgram(p0); }
	double r[40]; for (int k = 0; k < 24; k++) { double a = ms(); glClear(0x4000); glDrawArrays(5, 0, 4); glFinish(); r[k] = ms() - a; } qsort(r + 4, 20, 8, cmp);
	unsigned char *o = malloc(W * W * 4); glReadPixels(0, 0, W, W, 0x1908, 0x1401, o); FILE *f = fopen(av[1], "wb"); fwrite(o, 4, W * W, f); fclose(f);
	printf("%s median %.3f ms, pixels", av[1], r[14]); for (int k = 0; k < 5; k++) { unsigned char *q = o + 4 * (W * (k * 200 + 60) + k * 190 + 100); printf(" %02x%02x%02x%02x", q[0], q[1], q[2], q[3]); } printf(" error %x\n", glGetError()); return 0;
}
