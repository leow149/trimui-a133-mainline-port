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
	int sz[][2] = { {atoi(av[1]),atoi(av[2])} }; int N = atoi(av[3]), row = atoi(av[4]);
	for (int i = 0; i < 1; i++) { U f2[2], t[2]; glGenFramebuffers(2, f2); for (int j = 0; j < 2; j++) { t[j] = tex(sz[i][0], sz[i][1], NULL); glBindFramebuffer(0x8D40, f2[j]); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, t[j], 0); } glBindTexture(0x0DE1, 0); glViewport(0, 0, sz[i][0], sz[i][1]);
		double r[2000], c[2000], w; for (int k = 0; k < 30; k++) { glBindFramebuffer(0x8D40, f2[k & 1]); glClear(0x4000); glDrawArrays(5, 0, 4); glFinish(); }
		w = ms(); for (int k = 0; k < N; k++) { double a = ms(); glBindFramebuffer(0x8D40, f2[k & 1]); glClear(0x4000); glDrawArrays(5, 0, 4); glFlush(); c[k] = ms() - a; if (!row) glFinish(); r[k] = ms() - a; }
		glFinish(); double all = (ms() - w) / N; qsort(r, N, 8, cmp); qsort(c, N, 8, cmp);
		printf("%dx%d %s %.3f ms per pass, median %.3f, CPU part %.3f\n", sz[i][0], sz[i][1], row ? "in a row" : "one at a time", all, r[N/2], c[N/2]); }
	return 0;
}
