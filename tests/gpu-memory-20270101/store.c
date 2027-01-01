// store: compute shaders write into odd-sized pictures (imageStore) that were uploaded and drawn before; every pixel is checked
#include "../../tools/gpu/driver-tests/gl.inc"
G(void, glTexStorage2D, (U, I, U, I, I)); G(void, glBindImageTexture, (U, U, I, unsigned char, I, U, U)); G(void, glDispatchCompute, (U, U, U)); G(void, glMemoryBarrier, (U));
G(void, glDeleteTextures, (I, const U *)); G(void, glDeleteFramebuffers, (I, const U *)); G(I, glGetUniformLocation, (U, const char *)); G(void, glUniform1i, (I, I)); G(void, glActiveTexture, (U));
static U comp(const char *src) { U p = glCreateProgram(), s = glCreateShader(0x91B9); I ok; char l[400]; glShaderSource(s, 1, &src, NULL); glCompileShader(s); glGetShaderiv(s, 0x8B81, &ok); if (!ok) { glGetShaderInfoLog(s, 400, NULL, l); printf("compute: %s\n", l); exit(1); } glAttachShader(p, s); glLinkProgram(p); return p; }
static U immut(int w, int h, U f) { U t; glGenTextures(1, &t); glBindTexture(0x0DE1, t); glTexStorage2D(0x0DE1, 1, f, w, h); glTexParameteri(0x0DE1, 0x2801, 0x2600); glTexParameteri(0x0DE1, 0x2800, 0x2600); return t; }
static unsigned char *px, *o; static U draw;
static void up(int x, int y, int i, unsigned char *c) { c[0] = x * 7 + i; c[1] = y * 5; c[2] = x + y * 3; c[3] = 255 - (x ^ y); }   // uploaded
static void wr(int x, int y, unsigned char *c) { c[0] = x; c[1] = y; c[2] = (x * 3 + y * 11) & 255; c[3] = (x >> 8) * 16 + (y >> 8); } // written by the shader
// draws t 1:1 into a fresh target, reads it back and counts pixels that differ from what was uploaded (i) or written (mask)
static long check(U t, int w, int h, int i, int all, int sub)
{
	U r = tex(w, h, NULL), fb; glGenFramebuffers(1, &fb); glBindFramebuffer(0x8D40, fb); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, r, 0); glViewport(0, 0, w, h);
	glBindTexture(0x0DE1, t); glUseProgram(draw); glDrawArrays(5, 0, 4); memset(o, 0, w * h * 4L); glReadPixels(0, 0, w, h, 0x1908, 0x1401, o); long bad = 0;
	for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { unsigned char c[4]; int s = all == 2 || (all == 1 && (x + y) % 3 == 0); if (sub && x >= w / 4 && x < w / 4 + w / 3 && y >= h / 4 && y < h / 4 + h / 3) up(x, y, 99, c); else if (s) wr(x, y, c); else up(x, y, i, c); bad += memcmp(c, o + (y * (long)w + x) * 4, 4) != 0; }
	glDeleteFramebuffers(1, &fb); glDeleteTextures(1, &r); return bad;
}
int main(void)
{
	glinit(); L(glTexStorage2D); L(glBindImageTexture); L(glDispatchCompute); L(glMemoryBarrier); L(glDeleteTextures); L(glDeleteFramebuffers); L(glGetUniformLocation); L(glUniform1i); L(glActiveTexture); G(void, glPixelStorei, (U, I)); L(glPixelStorei); glPixelStorei(0x0CF5, 1);
	printf("%s | %s\n", glGetString(0x1F01), glGetString(0x1F02)); if (!strstr(glGetString(0x1F01), "PowerVR")) return 2;
	px = malloc(2100 * 1100 * 4); o = malloc(2100 * 1100 * 4); F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; U vb; glGenBuffers(1, &vb); glBindBuffer(0x8892, vb); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL);
	draw = prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ gl_FragColor=texture2D(s,uv); }");
	#define HEAD "#version 310 es\nprecision highp float; precision highp int; precision highp image2D; layout(local_size_x=8,local_size_y=8) in;\n"
	#define VAL "ivec2 p=ivec2(gl_GlobalInvocationID.xy); ivec4 v=ivec4(p.x&255,p.y&255,(p.x*3+p.y*11)&255,((p.x>>8)*16+(p.y>>8))&255);"
	U some = comp(HEAD "layout(rgba8,binding=0) writeonly uniform image2D a; void main(){ " VAL " if(all(lessThan(p,imageSize(a))) && (p.x+p.y)%3==0) imageStore(a,p,vec4(v)/255.0); }");
	U all = comp(HEAD "layout(rgba8,binding=0) writeonly uniform image2D a; void main(){ " VAL " if(all(lessThan(p,imageSize(a)))) imageStore(a,p,vec4(v)/255.0); }");
	U copy = comp(HEAD "layout(rgba8,binding=0) readonly uniform image2D a; layout(rgba8,binding=1) writeonly uniform image2D b; void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); if(all(lessThan(p,imageSize(b)))) imageStore(b,p,imageLoad(a,p)); }");
	U r32 = comp(HEAD "layout(r32f,binding=0) writeonly uniform image2D a; void main(){ ivec2 p=ivec2(gl_GlobalInvocationID.xy); if(all(lessThan(p,imageSize(a)))) imageStore(a,p,vec4(float((p.x*3+p.y*7)&255)/255.0)); }");
	int sz[][2] = { {139,77},{150,150},{256,256},{257,129},{300,200},{333,517},{640,360},{869,253},{1025,600},{1280,720},{1920,1080},{2070,1080} }; long sum = 0;
	for (int s = 0; s < 12; s++) { int w = sz[s][0], h = sz[s][1]; long b[7]; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) up(x, y, s, px + (y * (long)w + x) * 4);
		U t = immut(w, h, 0x8058); glTexSubImage2D(0x0DE1, 0, 0, 0, w, h, 0x1908, 0x1401, px); b[0] = check(t, w, h, s, 0, 0);                                            // uploaded only
		glUseProgram(some); glBindImageTexture(0, t, 0, 0, 0, 0x88B9, 0x8058); glDispatchCompute((w + 7) / 8, (h + 7) / 8, 1); glMemoryBarrier(~0u); b[1] = check(t, w, h, s, 1, 0); // a third of the pixels written
		unsigned char *p2 = malloc(w * h * 4L); int sw = w / 3, sh = h / 3; for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) up(x + w / 4, y + h / 4, 99, p2 + (y * (long)sw + x) * 4);
		glBindTexture(0x0DE1, t); glTexSubImage2D(0x0DE1, 0, w / 4, h / 4, sw, sh, 0x1908, 0x1401, p2); free(p2); b[2] = check(t, w, h, s, 1, 1);                               // uploaded into it again
		U c = immut(w, h, 0x8058); glUseProgram(copy); glBindImageTexture(0, t, 0, 0, 0, 0x88B8, 0x8058); glBindImageTexture(1, c, 0, 0, 0, 0x88B9, 0x8058); glDispatchCompute((w + 7) / 8, (h + 7) / 8, 1); glMemoryBarrier(~0u); b[3] = check(c, w, h, s, 1, 1); // read and copied by a shader
		U n = immut(w, h, 0x8058); glUseProgram(all); glBindImageTexture(0, n, 0, 0, 0, 0x88B9, 0x8058); glDispatchCompute((w + 7) / 8, (h + 7) / 8, 1); glMemoryBarrier(~0u); b[4] = check(n, w, h, s, 2, 0);  // never uploaded
		U f; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, n, 0); glViewport(0, 0, w, h); glBindTexture(0x0DE1, c); glUseProgram(draw); glDrawArrays(5, 0, 4); b[5] = check(n, w, h, s, 1, 1); glDeleteFramebuffers(1, &f); // drawn into
		U e = immut(w, h, 0x822E), r = tex(w, h, NULL), g; glUseProgram(r32); glBindImageTexture(0, e, 0, 0, 0, 0x88B9, 0x822E); glDispatchCompute((w + 7) / 8, (h + 7) / 8, 1); glMemoryBarrier(~0u); glGenFramebuffers(1, &g); glBindFramebuffer(0x8D40, g); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, r, 0); glBindTexture(0x0DE1, e); glUseProgram(draw); glDrawArrays(5, 0, 4); glReadPixels(0, 0, w, h, 0x1908, 0x1401, o); b[6] = 0; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) b[6] += o[(y * (long)w + x) * 4] != ((x * 3 + y * 7) & 255); glDeleteFramebuffers(1, &g);
		printf("%4dx%-4d wrong pixels: upload %ld, part written %ld, upload again %ld, copied %ld, all written %ld, drawn into %ld, r32f %ld\n", w, h, b[0], b[1], b[2], b[3], b[4], b[5], b[6]); for (int k = 0; k < 7; k++) sum += b[k];
		U d[] = { t, c, n, e, r }; glDeleteTextures(5, d); }
	printf("sum %ld error %x\n", sum, glGetError()); return sum != 0;
}
