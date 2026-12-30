// glbench: single-purpose GPU tests, off-screen, no emulator. Prints one rate per test (median of the frames in about 0.8 s).
// EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
#define main unused_main
#include "../../tools/gpu/driver-tests/gl.inc"
#undef main
#define L(f) f = sym(hG, #f)
G(void, glDispatchCompute, (U, U, U)); G(void, glBindBufferBase, (U, U, U)); G(void, glMemoryBarrier, (U));
G(void, glGetProgramiv, (U, U, I *)); G(void, glUniform1f, (I, F)); G(I, glGetUniformLocation, (U, const char *));
#define W 1024
static U comp(const char *s)
{
	U p = glCreateProgram(), c = glCreateShader(0x91B9); I ok; char l[400];
	glShaderSource(c, 1, &s, NULL); glCompileShader(c); glGetShaderiv(c, 0x8B81, &ok); if (!ok) { glGetShaderInfoLog(c, 400, NULL, l); printf("compute: %s\n", l); exit(1); }
	glAttachShader(p, c); glLinkProgram(p); glGetProgramiv(p, 0x8B82, &ok); if (!ok) { printf("link\n"); exit(1); } return p;
}
int main(void)
{
	glinit();
	L(glGenTextures); L(glBindTexture); L(glTexParameteri); L(glTexImage2D); L(glGenFramebuffers); L(glBindFramebuffer); L(glFramebufferTexture2D);
	L(glCheckFramebufferStatus); L(glViewport); L(glClear); L(glClearColor); L(glFinish); L(glReadPixels); L(glCreateShader); L(glShaderSource); L(glCompileShader); L(glGetShaderiv);
	L(glGetShaderInfoLog); L(glCreateProgram); L(glAttachShader); L(glBindAttribLocation); L(glLinkProgram); L(glUseProgram); L(glEnableVertexAttribArray); L(glVertexAttribPointer);
	L(glDrawArrays); L(glEnable); L(glDisable); L(glBlendFunc); L(glGetString); L(glGetError); L(glGenBuffers); L(glBindBuffer); L(glBufferData);
	L(glDispatchCompute); L(glBindBufferBase); L(glMemoryBarrier); L(glGetProgramiv); L(glUniform1f); L(glGetUniformLocation);
	if (!strstr(glGetString(0x1F01), "PowerVR")) { printf("not the GPU: %s\n", glGetString(0x1F01)); return 2; }
	unsigned char *px = malloc(2048 * 2048 * 4); for (int i = 0; i < 2048 * 2048 * 4; i++) px[i] = i * 7 + (i >> 9);
	U rt = tex(W, W, NULL), small = tex(32, 32, px), big = tex(2048, 2048, px), fb; glGenFramebuffers(1, &fb); glBindFramebuffer(0x8D40, fb);
	glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("fbo\n"); return 2; } glViewport(0, 0, W, W);
#define FS "varying vec2 uv; uniform sampler2D t; void main(){ "
	U p[10] = { prog("precision mediump float; " FS "gl_FragColor=vec4(uv,0.4,0.5); }"), prog("precision mediump float; " FS "gl_FragColor=texture2D(t,uv*0.02); }"),
		prog("precision highp float; " FS "gl_FragColor=texture2D(t,uv); }"), prog("precision highp float; " FS "gl_FragColor=texture2D(t,fract(uv*vec2(377.3,611.7))); }"),
		prog("precision highp float; " FS "vec4 a=uv.xyxy,b=uv.yyxx*0.5; for(int i=0;i<64;i++){a=a*b+uv.x;b=b*a+uv.y;} gl_FragColor=a+b; }"),
		prog("precision mediump float; " FS "gl_FragColor=vec4(0.2,0.6,0.4,1.0); }"), 0,
		comp("#version 310 es\nlayout(local_size_x=32) in; layout(std430,binding=0) buffer B{vec4 d[];}; void main(){ uint g=gl_GlobalInvocationID.x; vec4 a=vec4(float(g)*0.00001),b=a*0.5; for(int i=0;i<256;i++){a=a*b+0.1;b=b*a+0.2;} d[g]=a+b; }"),
		comp("#version 310 es\nlayout(local_size_x=32) in; layout(std430,binding=0) buffer B{uvec4 d[];}; void main(){ uint g=gl_GlobalInvocationID.x; uvec4 a=uvec4(g),b=a+7u; for(int i=0;i<256;i++){a=a*b+3u;b=b^a;} d[g]=a+b; }"),
		comp("#version 310 es\nlayout(local_size_x=32) in; layout(std430,binding=0) buffer B{vec4 d[];}; layout(std430,binding=1) buffer C{vec4 s[];}; void main(){ uint g=gl_GlobalInvocationID.x; d[g]=s[g]; }") };
	const int T = 60000, CN = 32 * 1024, MB = 8 << 20; F *v = malloc(T * 24), q[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
	for (int i = 0; i < T; i++) { F a = (i % 300) / 150.f - 1, b = (i / 300) / 100.f - 1; F o[6] = { a, b, a + .006f, b, a, b + .009f }; memcpy(v + i * 6, o, 24); }
	U vb[4]; glGenBuffers(4, vb); glBindBuffer(0x8892, vb[1]); glBufferData(0x8892, T * 24, v, 0x88E4); glBindBuffer(0x8892, vb[0]); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0);
	for (int i = 2; i < 4; i++) { glBindBuffer(0x90D2, vb[i]); glBufferData(0x90D2, MB, px, 0x88E4); glBindBufferBase(0x90D2, i - 2, vb[i]); }
	const double M = (double)W * W / 1e6;
	struct { const char *n; int p, reps, blend; U t; double work; const char *u; } k[] = {
		{ "fill, blended", 0, 48, 1, small, 48 * M, "Mpixel/s" }, { "texture, cached", 1, 24, 1, small, 24 * M, "Mtexel/s" }, { "texture, 1:2 from RAM", 2, 12, 1, big, 12 * M, "Mtexel/s" },
		{ "texture, random RAM", 3, 2, 1, big, 2 * M, "Mtexel/s" }, { "pixel shader float", 4, 1, 0, small, M * 64 * 16 / 1e3, "GFLOP/s" }, { "triangles", 5, 4, 0, small, 4 * .06, "Mtri/s" }, { 0 },
		{ "compute float", 7, 1, 0, 0, CN / 1e9 * 256 * 16, "GFLOP/s" }, { "compute integer", 8, 1, 0, 0, CN / 1e9 * 256 * 12, "GIOP/s" }, { "compute copy", 9, 4, 0, 0, 4 * 2. * MB / 1e6, "MB/s" } };
	for (int i = 0; i < 10; i++) {
		if (!k[i].n) continue; double r[400]; int n = 0; glUseProgram(p[k[i].p]);
		if (i < 7) { glBindTexture(0x0DE1, k[i].t); glBindBuffer(0x8892, vb[i == 5]); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL); if (k[i].blend) glEnable(0x0BE2); else glDisable(0x0BE2); glBlendFunc(0x0302, 0x0303); }
		double t0 = ms(); while (n < 400 && (ms() - t0 < 800 || n < 8)) { double t = ms();
			if (i < 7) { glClearColor(0, 0, 0, 1); glClear(0x4000); for (int j = 0; j < k[i].reps; j++) glDrawArrays(i == 5 ? 4 : 5, 0, i == 5 ? T * 3 : 4); }
			else for (int j = 0; j < k[i].reps; j++) { glDispatchCompute((i == 9 ? MB / 16 : CN) / 32, 1, 1); glMemoryBarrier(0xFFFFFFFF); }
			glFinish(); r[n++] = ms() - t; }
		qsort(r + 2, n - 2, sizeof *r, cmp); double m = r[2 + (n - 2) / 2]; printf("%-22s %9.2f %-8s (%.2f ms, n %d)\n", k[i].n, k[i].work / m * 1e3, k[i].u, m, n);
	}
	printf("error %x\n", glGetError()); return 0;
}
