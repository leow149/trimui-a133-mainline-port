// gpuload SECONDS REF [hold]: GPU load whose pictures are compared pixel by pixel with REF (written if it doesn't exist).
// "hold" draws without reading back, for power measurements. EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
#include "../../tools/gpu/driver-tests/gl.inc"
#define W 720
#define H 1280
#define L(f) f = sym(hG, #f)
int main(int c, char **a)
{
	double secs = c > 1 ? atof(a[1]) : 10; int hold = c > 3, N[5] = { 1, 40, 4, 8, 1 }, T = 60000;
	glinit();
	L(glGenTextures); L(glBindTexture); L(glTexParameteri); L(glTexImage2D); L(glTexSubImage2D); L(glGenFramebuffers); L(glBindFramebuffer); L(glFramebufferTexture2D);
	L(glCheckFramebufferStatus); L(glViewport); L(glClear); L(glClearColor); L(glFinish); L(glReadPixels); L(glCreateShader); L(glShaderSource); L(glCompileShader); L(glGetShaderiv);
	L(glGetShaderInfoLog); L(glCreateProgram); L(glAttachShader); L(glBindAttribLocation); L(glLinkProgram); L(glUseProgram); L(glEnableVertexAttribArray); L(glVertexAttribPointer);
	L(glDrawArrays); L(glEnable); L(glDisable); L(glBlendFunc); L(glGetString); L(glGetError); L(glGenBuffers); L(glBindBuffer); L(glBufferData);
	if (!strstr(glGetString(0x1F01), "PowerVR")) { printf("not the GPU: %s\n", glGetString(0x1F01)); return 2; }
	const char *nm[] = { "shader", "blend8", "triangles", "scaled", "texmath" };
	size_t S = W * H * 4; unsigned char *px = malloc(S), *out = malloc(S), *ref = malloc(5 * S); for (int i = 0; i < W * H * 4; i++) px[i] = i * 7 + (i >> 9);
	U rt = tex(W, H, NULL), src = tex(W, H, px), small = tex(640, 480, px), fb; glGenFramebuffers(1, &fb); glBindFramebuffer(0x8D40, fb);
	glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("fbo\n"); return 2; } glViewport(0, 0, W, H);
	U pf = prog("precision mediump float; varying vec2 uv; void main(){ gl_FragColor=vec4(uv,0.4,1.0); }");
	U pt = prog("precision mediump float; varying vec2 uv; uniform sampler2D t; void main(){ gl_FragColor=texture2D(t,uv); }");
	U ph = prog("precision highp float; varying vec2 uv; void main(){ vec2 z=uv; for(int i=0;i<48;i++) z=vec2(z.x*z.x-z.y*z.y,2.0*z.x*z.y)*0.7+uv*0.3; gl_FragColor=vec4(z,0.0,1.0); }");
	U pm = prog("precision highp float; varying vec2 uv; uniform sampler2D t; void main(){ vec4 c=vec4(0.0); for(int i=0;i<6;i++) c+=texture2D(t,fract(uv*float(i+1)))*sqrt(uv.x*float(i)+0.1); gl_FragColor=c*0.2; }");
	F *v = malloc(T * 6 * sizeof(F)), q[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
	for (int i = 0; i < T; i++) { F x = (i % 300) / 150.f - 1, y = (i / 300) / 100.f - 1; F o[6] = { x, y, x + .006f, y, x, y + .009f }; memcpy(v + i * 6, o, 24); }
	U vb[2]; glGenBuffers(2, vb); glBindBuffer(0x8892, vb[1]); glBufferData(0x8892, T * 24, v, 0x88E4); glBindBuffer(0x8892, vb[0]); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0);
	U pr[5] = { ph, pt, pf, pt, pm }, tx[5] = { src, src, src, small, src }; FILE *f = c > 2 ? fopen(a[2], "rb") : NULL; int have = f && fread(ref, S, 5, f) == 5; if (f) fclose(f);
	double t0 = ms(), sum[5] = { 0 }, worst = 0; int cnt[5] = { 0 }, bad = 0, pics = 0, wr = !have;
	do for (int k = 0; k < 5; k++) {
		glBindBuffer(0x8892, vb[k == 2]); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL); glUseProgram(pr[k]); glBindTexture(0x0DE1, tx[k]);
		if (k == 1) glEnable(0x0BE2); else glDisable(0x0BE2); glBlendFunc(0x0302, 0x0303);
		double t = ms(); for (int i = 0; i < N[k]; i++) { glClearColor(.1f, .2f, .3f, 1); glClear(0x4000); for (int j = 0; j < (k == 1 ? 8 : 1); j++) glDrawArrays(k == 2 ? 4 : 5, 0, k == 2 ? T * 3 : 4); glFinish(); }
		double d = (ms() - t) / N[k]; sum[k] += d; cnt[k]++; if (d > worst) worst = d;
		if (hold) continue;
		glReadPixels(0, 0, W, H, 0x1908, 0x1401, out); pics++;
		if (!have) memcpy(ref + k * S, out, S); else if (memcmp(ref + k * S, out, S)) { long n = 0; for (size_t i = 0; i < S; i++) n += out[i] != ref[k * S + i]; if (bad++ < 3) printf("WRONG %s: %ld bytes after %.1f s\n", nm[k], n, (ms() - t0) / 1e3); }
		if (k == 4 && !have) have = 1;
	} while (ms() - t0 < secs * 1e3 && bad < 20);
	if (wr && !hold && c > 2 && (f = fopen(a[2], "wb"))) { fwrite(ref, S, 5, f); fclose(f); }
	printf("%s err %x wrong %d of %d, worst %.0f ms |", bad || glGetError() ? "BAD" : "OK", 0, bad, pics, worst); for (int k = 0; k < 5; k++) printf(" %s %.2f", nm[k], sum[k] / cnt[k]); printf("\n"); return bad ? 1 : 0;
}
