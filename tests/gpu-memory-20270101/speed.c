// speed up|draw: upload time into new and existing textures, drawing time of large textures at several scales (median of the runs)
#include "../../tools/gpu/driver-tests/gl.inc"
G(void, glDeleteTextures, (I, const U *)); G(void, glPixelStorei, (U, I)); static double med(double *v, int n) { qsort(v, n, 8, cmp); return v[n / 2]; }
int main(int ac, char **av)
{
	glinit(); L(glDeleteTextures); L(glPixelStorei); if (!strstr(glGetString(0x1F01), "PowerVR")) return 2; unsigned char *px = malloc(2100 * 2100 * 4); for (long i = 0; i < 2100 * 2100 * 4; i++) px[i] = i * 2654435761u >> 24;
	F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; U vb; glGenBuffers(1, &vb); glBindBuffer(0x8892, vb); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL);
	U p[2] = { prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ gl_FragColor=texture2D(s,uv); }"), prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ vec2 v=uv-0.5; gl_FragColor=texture2D(s,vec2(v.y,v.x)+0.5); }") };
	U r = tex(1280, 720, NULL), f; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, r, 0);
	if (!strcmp(av[1], "up")) { int z[][2] = { {128,128},{256,256},{512,512},{1024,1024},{2048,2048},{640,360},{1280,720},{1920,1080} }; glUseProgram(p[0]); glViewport(0, 0, 16, 16);
		for (int s = 0; s < 8; s++) { int w = z[s][0], h = z[s][1]; double a[9], b[9], c[9], mb = w * (double)h * 4 / 1048576; for (int k = 0; k < 9; k++) { double t0 = ms(); U t = tex(w, h, px + k * 4); double t1 = ms(); glDrawArrays(5, 0, 4); glFinish(); double t2 = ms(); glTexSubImage2D(0x0DE1, 0, 0, 0, w, h, 0x1908, 0x1401, px + k * 8); glDrawArrays(5, 0, 4); glFinish(); double t3 = ms(); a[k] = t1 - t0; b[k] = t2 - t0; c[k] = t3 - t2; glDeleteTextures(1, &t); glFinish(); }
			double A = med(a, 9), B = med(b, 9), C = med(c, 9); printf("%4dx%-4d new: call %.2f ms, done %.2f ms (%.0f MB/s) | existing: done %.2f ms (%.0f MB/s)\n", w, h, A, B, mb / B * 1e3, C, mb / C * 1e3); } return 0; }
	int z[][2] = { {1920,1080},{1280,720},{2048,1100},{1100,1100},{640,360},{1024,1024} }, o[][2] = { {1280,720},{640,360},{320,180} };
	for (int s = 0; s < 6; s++) { U t = tex(z[s][0], z[s][1], px); glClearColor(0, 0, 0, 0); printf("%4dx%-4d", z[s][0], z[s][1]); for (int l = 0; l < 2; l++) for (int k = 0; k < 2; k++) for (int j = 0; j < 3; j++) { glTexParameteri(0x0DE1, 0x2801, l ? 0x2600 : 0x2601); glViewport(0, 0, o[j][0], o[j][1]); glUseProgram(p[k]); double v[13]; int n = 4 << (2 * j); for (int i = 0; i < 13; i++) { double a = ms(); glClear(0x4000); glEnable(0x0BE2); glBlendFunc(1, 1); for (int d = 0; d < n; d++) glDrawArrays(5, 0, 4); glFinish(); v[i] = ms() - a; }
		printf(" %s%s%d:%.1f", l ? "n" : "l", k ? "r" : "s", o[j][0], med(v + 1, 12)); } printf("\n"); glDeleteTextures(1, &t); }
	return 0;
}
