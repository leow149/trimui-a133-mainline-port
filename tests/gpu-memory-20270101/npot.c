// npot pic|speed: odd-sized textures, checksum per case (compare with and without PVR_NPOT_LINEAR) or drawing speed
#include <unistd.h>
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
	if (!strcmp(av[1], "more")) {
		G(void, glGenerateMipmap, (U)); G(void, glCompressedTexImage2D, (U, I, U, I, I, I, I, const void *)); G(void, glFlush, (void)); L(glGenerateMipmap); L(glCompressedTexImage2D); L(glFlush);
		U r = tex(512, 512, NULL), fb = fbo(r), cp = prog("precision highp float; varying vec2 uv; uniform samplerCube s; void main(){ gl_FragColor=textureCube(s,vec3(uv*3.0-1.5,1.0-uv.x)); }"); glViewport(0, 0, 512, 512); glBindFramebuffer(0x8D40, fb);
		#define RD(n) if (ac > 2) usleep(30000); glReadPixels(0, 0, 512, 512, 0x1908, 0x1401, o); printf("%s %dx%d %08x\n", n, w, h, crc(o, 512 * 512 * 4L))
		for (int s = 0; s < 13; s++) { int w = sz[s][0], h = sz[s][1]; U t;
			for (int f = 0; f < 5; f++) { t = tex(1, 1, px); wrap(0x2901, 0x2600); glTexParameteri(0x0DE1, 0x2801, 0x2700); for (int l = 0, a = w, b = h; ; l++) { glTexImage2D(0x0DE1, l, fm[f][0], a, b, 0, fm[f][0], fm[f][1], px + l * 5003); if (a == 1 && b == 1) break; a = a > 1 ? a / 2 : 1; b = b > 1 ? b / 2 : 1; }
				glTexSubImage2D(0x0DE1, 2, 3, 5, w / 8, h / 8, fm[f][0], fm[f][1], px + 77); for (int z = 0; z < 5; z++) { char c[200]; static U zp[5]; if (!zp[z]) { sprintf(c, "precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ gl_FragColor=texture2D(s,uv*%d.0); }", 1 << z); zp[z] = prog(c); } glUseProgram(zp[z]); glDrawArrays(5, 0, 4); RD("mip"); } glDeleteTextures(1, &t); }
			t = tex(w, h, px); wrap(0x812F, 0x2600); glUseProgram(p[0]); glEnable(0x0BE2); glBlendFunc(0x0302, 0x0303); for (int k = 0; k < 40; k++) { glTexSubImage2D(0x0DE1, 0, k, k / 2, w / 2, h / 3, 0x1908, 0x1401, px + k * 801); glDrawArrays(5, 0, 4); if (k % 7 == 3) glFlush(); if (k % 11 == 5) glFinish(); } glDisable(0x0BE2); RD("change"); glDeleteTextures(1, &t);
			for (int k = 0; k < 12; k++) { t = tex(w, h, px + k * 1201); glUseProgram(p[2]); glDrawArrays(5, 0, 4); RD("recycle"); glDeleteTextures(1, &t); }
			t = tex(1, 1, px); wrap(0x2901, 0x2600); glCompressedTexImage2D(0x0DE1, 0, 0x9278, w, h, 0, ((w + 3) / 4) * ((h + 3) / 4) * 16, px); glUseProgram(p[1]); glDrawArrays(5, 0, 4); RD("etc2a"); glCompressedTexImage2D(0x0DE1, 0, 0x9274, w, h, 0, ((w + 3) / 4) * ((h + 3) / 4) * 8, px); glDrawArrays(5, 0, 4); RD("etc2"); glDeleteTextures(1, &t);
			U cu; glGenTextures(1, &cu); glBindTexture(0x8513, cu); glTexParameteri(0x8513, 0x2801, 0x2600); glTexParameteri(0x8513, 0x2800, 0x2600); for (int f = 0; f < 6; f++) glTexImage2D(0x8515 + f, 0, 0x1908, w < 700 ? w : 700, w < 700 ? w : 700, 0, 0x1908, 0x1401, px + f * 3001); glUseProgram(cp); glDrawArrays(5, 0, 4); RD("cube"); glDeleteTextures(1, &cu);
			t = tex(w, h, px); glGenerateMipmap(0x0DE1); glTexParameteri(0x0DE1, 0x2801, 0x2703); glUseProgram(p[2]); glDrawArrays(5, 0, 4); RD("genmip"); glDeleteTextures(1, &t); }
		printf("error %x\n", glGetError()); return 0; }
	if (!strcmp(av[1], "up")) { int u[][2] = { {96,96},{250,250},{1024,1024},{1920,1080} }; U r = tex(64, 64, NULL); fbo(r); glViewport(0, 0, 64, 64); glUseProgram(p[0]);
		for (int s = 0; s < 4; s++) for (int f = 0; f < 2; f++) { int w = u[s][0], h = u[s][1], n = 24 * 1024 * 1024 / (w * h * 4) + 1; if (n > 400) n = 400; U *t = malloc(n * 4); double v[5]; for (int k = 0; k < 5; k++) { double a = ms(); for (int i = 0; i < n; i++) { t[i] = tex(w, h, NULL); glTexImage2D(0x0DE1, 0, fm[f][0], w, h, 0, fm[f][0], fm[f][1], px + i * 64); } double b = ms() - a; glDrawArrays(5, 0, 4); glFinish(); v[k] = ms() - a; glDeleteTextures(n, t); glFinish(); (void)b; } qsort(v, 5, 8, cmp); printf("upload %dx%d %s: %.0f MB/s\n", w, h, f ? "565" : "rgba", n * (double)w * h * fm[f][2] / 1048576 / v[2] * 1e3); } return 0; }
	int ts[][2] = { {150,150},{869,253},{1280,720},{1920,1080} };
	for (int big = 0; big < 2; big++) { int W = big ? 1280 : 1024, H = big ? 720 : 512; U r = tex(W, H, NULL); fbo(r); glViewport(0, 0, W, H);
		for (int s = 0; s < 4; s++) { U t = tex(ts[s][0], ts[s][1], px); for (int k = 0; k < 3; k++) { glBindTexture(0x0DE1, t); wrap(k == 1 ? 0x2901 : 0x812F, 0x2601); glUseProgram(p[k]); double v[24];
			for (int i = 0; i < 24; i++) { double a = ms(); glClear(0x4000); glEnable(0x0BE2); glBlendFunc(0x0302, 0x0303); for (int j = 0; j < 8; j++) glDrawArrays(5, 0, 4); glFinish(); v[i] = ms() - a; } qsort(v + 4, 20, 8, cmp);
			printf("rt %dx%d tex %dx%d %s: %.2f ms\n", W, H, ts[s][0], ts[s][1], k == 0 ? "straight" : k == 1 ? "tiled" : "rotated", v[14]); } } }
	return 0;
}
