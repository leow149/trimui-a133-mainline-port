// mips: uploads every mip level of odd-sized textures, reads each level back through texelFetch and compares it with the uploaded data
#include "../../tools/gpu/driver-tests/gl.inc"
G(I, glGetUniformLocation, (U, const char *)); G(void, glUniform1i, (I, I)); G(void, glDeleteTextures, (I, const U *)); G(void, glDeleteFramebuffers, (I, const U *)); G(void, glPixelStorei, (U, I));
static U pair(const char *v, const char *f) { U p = glCreateProgram(), s[2] = { glCreateShader(0x8B31), glCreateShader(0x8B30) }; const char *c[2] = { v, f }; I ok; char l[400]; for (int i = 0; i < 2; i++) { glShaderSource(s[i], 1, &c[i], NULL); glCompileShader(s[i]); glGetShaderiv(s[i], 0x8B81, &ok); if (!ok) { glGetShaderInfoLog(s[i], 400, NULL, l); printf("shader %s\n", l); exit(1); } glAttachShader(p, s[i]); } glBindAttribLocation(p, 0, "p"); glLinkProgram(p); return p; }
static unsigned char val(int l, int x, int y, int k) { return (unsigned char)(x * 7 + y * 13 + l * 31 + k * 57 + (x * y >> 3)); }
int main(void)
{
	glinit(); L(glGetUniformLocation); L(glUniform1i); L(glDeleteTextures); L(glDeleteFramebuffers); L(glPixelStorei); glPixelStorei(0x0CF5, 1); printf("%s\n", glGetString(0x1F01));
	F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; U vb; glGenBuffers(1, &vb); glBindBuffer(0x8892, vb); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL);
	U p = pair("#version 300 es\nin vec2 p; void main(){ gl_Position=vec4(p,0.0,1.0); }", "#version 300 es\nprecision highp float; precision highp int; uniform highp sampler2D s; uniform int l; out vec4 c; void main(){ c=texelFetch(s,ivec2(gl_FragCoord.xy),l); }"); glUseProgram(p); I ul = glGetUniformLocation(p, "l");
	int sz[][2] = { {150,150},{139,77},{250,250},{257,129},{129,257},{257,257},{300,200},{333,517},{513,257},{513,65},{640,360},{1025,600},{1280,720} }; unsigned char *d = malloc(2048 * 2048 * 4), *o = malloc(2048 * 2048 * 4); long sum = 0;
	for (int n = 0; n < 13; n++) for (int sub = 0; sub < 2; sub++) { int W = sz[n][0], H = sz[n][1], levels = 0; U t = tex(1, 1, d); glTexParameteri(0x0DE1, 0x2801, 0x2700); glTexParameteri(0x0DE1, 0x2800, 0x2600);
		for (int w = W, h = H;; levels++) { for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) for (int k = 0; k < 4; k++) d[(y * w + x) * 4 + k] = val(levels, x, y, k); glTexImage2D(0x0DE1, levels, 0x1908, w, h, 0, 0x1908, 0x1401, d); if (w == 1 && h == 1) break; w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1; }
		if (sub) { for (int y = 0; y < H / 8; y++) for (int x = 0; x < W / 8; x++) for (int k = 0; k < 4; k++) d[(y * (W / 8) + x) * 4 + k] = val(99, x + 3, y + 5, k); glTexSubImage2D(0x0DE1, 2, 3, 5, W / 8, H / 8, 0x1908, 0x1401, d); }
		for (int l = 0; l <= levels; l++) { int w = W >> l ? W >> l : 1, h = H >> l ? H >> l : 1; U r = tex(w, h, NULL), fb; glGenFramebuffers(1, &fb); glBindFramebuffer(0x8D40, fb); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, r, 0); glViewport(0, 0, w, h); glBindTexture(0x0DE1, t); glUniform1i(ul, l); glDrawArrays(5, 0, 4); glReadPixels(0, 0, w, h, 0x1908, 0x1401, o);
			long bad = 0; int fx = -1, fy = -1; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { int in = sub && l == 2 && x >= 3 && x < 3 + W / 8 && y >= 5 && y < 5 + H / 8, b = 0; for (int k = 0; k < 4; k++) b |= o[(y * w + x) * 4 + k] != val(in ? 99 : l, x, y, k); if (b && !bad++) fx = x, fy = y; }
			if (bad) printf("%dx%d sub%d level %d (%dx%d): %ld wrong, first %d,%d\n", W, H, sub, l, w, h, bad, fx, fy); sum += bad; glDeleteFramebuffers(1, &fb); glDeleteTextures(1, &r); }
		glDeleteTextures(1, &t); }
	printf("sum %ld error %x\n", sum, glGetError()); return sum != 0;
}
