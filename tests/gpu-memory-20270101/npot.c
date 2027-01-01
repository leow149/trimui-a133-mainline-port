// npot pic|speed: odd-sized textures, checksum per case (compare with and without PVR_NPOT_LINEAR) or drawing speed
#include "../../tools/gpu/driver-tests/gl.inc"
static unsigned crc(const unsigned char *p, long n) { unsigned h = 2166136261u; for (long i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u; return h; }
static U fbo(U t) { U f; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, t, 0); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("fbo\n"); exit(2); } return f; }
static void wrap(int w, int l) { glTexParameteri(0x0DE1, 0x2802, w); glTexParameteri(0x0DE1, 0x2803, w); glTexParameteri(0x0DE1, 0x2801, l); glTexParameteri(0x0DE1, 0x2800, l); }
int main(int ac, char **av)
{
	glinit(); G(void, glDeleteTextures, (I, const U *)); G(void, glDeleteFramebuffers, (I, const U *)); G(void, glPixelStorei, (U, I)); L(glDeleteTextures); L(glDeleteFramebuffers); L(glPixelStorei); glPixelStorei(0x0CF5, 1);
	if (!strstr(glGetString(0x1F01), "PowerVR")) { printf("not the GPU: %s\n", glGetString(0x1F01)); return 2; }
	unsigned char *px = malloc(2100 * 2100 * 4), *o = malloc(2100 * 1100 * 4); srand(5); for (long i = 0; i < 2100 * 2100 * 4; i++) px[i] = rand() >> 7;
	F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; U vb; glGenBuffers(1, &vb); glBindBuffer(0x8892, vb); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL);
	U p[3] = { prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ gl_FragColor=texture2D(s,uv); }"),
		prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ gl_FragColor=texture2D(s,uv*2.7-0.8); }"),
		prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ vec2 v=uv-0.5; gl_FragColor=texture2D(s,vec2(v.x*0.8-v.y*0.6,v.x*0.6+v.y*0.8)+0.5); }") };
	int sz[][2] = { {150,150},{139,77},{250,250},{257,129},{300,200},{333,517},{513,513},{640,360},{869,253},{1025,600},{1280,720},{1366,768},{1920,1080},{2047,1025},{2070,1080} }, fm[][4] = { {0x1908,0x1401,4},{0x1907,0x8363,2},{0x1907,0x1401,3},{0x1908,0x8033,2},{0x1909,0x1401,1} };
	if (!strcmp(av[1], "pic")) {
		for (int s = 0; s < 15; s++) for (int f = 0; f < 5; f++) { int w = sz[s][0], h = sz[s][1]; U t = tex(1, 1, px);
			glTexImage2D(0x0DE1, 0, fm[f][0], w, h, 0, fm[f][0], fm[f][1], px + s * 97); glTexSubImage2D(0x0DE1, 0, w / 3, h / 5, w / 2 + 1, h / 2 + 1, fm[f][0], fm[f][1], px + 4099);
			for (int big = 0; big < 2; big++) { int W = big ? 1280 : 256, H = big ? 720 : 256; U r = tex(W, H, NULL), fb = fbo(r); glViewport(0, 0, W, H); printf("%dx%d f%d rt%d", w, h, f, big);
				for (int k = 0; k < 6; k++) { int wr[] = { 0x812F, 0x2901, 0x8370 }; glBindTexture(0x0DE1, t); wrap(wr[k / 2], k & 1 ? 0x2601 : 0x2600); glUseProgram(p[k ? 1 + (k & 1) * (k > 3) : 0]); glClearColor(0, 0, 0, 0); glClear(0x4000); glDrawArrays(5, 0, 4); glReadPixels(0, 0, W, H, 0x1908, 0x1401, o); printf(" %08x", crc(o, W * H * 4L)); }
				printf("\n"); glDeleteFramebuffers(1, &fb); glDeleteTextures(1, &r); }
			if (!f) { U a = tex(w, h, NULL), b = tex(w, h, NULL), fa = fbo(a), fc = fbo(b); glViewport(0, 0, w, h); glUseProgram(p[0]); glBindFramebuffer(0x8D40, fa); glBindTexture(0x0DE1, t); wrap(0x812F, 0x2600); glDrawArrays(5, 0, 4);
				glBindFramebuffer(0x8D40, fc); glBindTexture(0x0DE1, a); wrap(0x812F, 0x2600); glDrawArrays(5, 0, 4); glEnable(0x0BE2); glBlendFunc(0x0302, 0x0303); glUseProgram(p[2]); glDrawArrays(5, 0, 4); glDisable(0x0BE2); glReadPixels(0, 0, w, h, 0x1908, 0x1401, o); printf("%dx%d chain %08x\n", w, h, crc(o, w * h * 4L));
				glDeleteFramebuffers(1, &fa); glDeleteFramebuffers(1, &fc); glDeleteTextures(1, &a); glDeleteTextures(1, &b); }
			glDeleteTextures(1, &t); }
		printf("error %x\n", glGetError()); return 0; }
	int ts[][2] = { {150,150},{869,253},{1280,720},{1920,1080} };
	for (int big = 0; big < 2; big++) { int W = big ? 1280 : 1024, H = big ? 720 : 512; U r = tex(W, H, NULL); fbo(r); glViewport(0, 0, W, H);
		for (int s = 0; s < 4; s++) { U t = tex(ts[s][0], ts[s][1], px); for (int k = 0; k < 3; k++) { glBindTexture(0x0DE1, t); wrap(k == 1 ? 0x2901 : 0x812F, 0x2601); glUseProgram(p[k]); double v[24];
			for (int i = 0; i < 24; i++) { double a = ms(); glClear(0x4000); glEnable(0x0BE2); glBlendFunc(0x0302, 0x0303); for (int j = 0; j < 8; j++) glDrawArrays(5, 0, 4); glFinish(); v[i] = ms() - a; } qsort(v + 4, 20, 8, cmp);
			printf("rt %dx%d tex %dx%d %s: %.2f ms\n", W, H, ts[s][0], ts[s][1], k == 0 ? "straight" : k == 1 ? "tiled" : "rotated", v[14]); } } }
	return 0;
}
