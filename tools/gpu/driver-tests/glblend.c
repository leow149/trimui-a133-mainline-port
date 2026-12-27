// glblend: draws one textured quad over known pixels with every blend mode and checks each result against the formula.
#include "gl.inc"
static const U fac[] = { 0, 1, 0x300, 0x301, 0x302, 0x303, 0x306, 0x307, 0x304, 0x305, 0x308, 0x8001, 0x8002 };
static const char *fn_[] = { "0", "1", "Sc", "1-Sc", "Sa", "1-Sa", "Dc", "1-Dc", "Da", "1-Da", "SaSat", "Cc", "1-Cc" };
static const U eq[] = { 0x8006, 0x800A, 0x800B, 0x8007, 0x8008 }; static const char *en[] = { "add", "sub", "rsub", "min", "max" };
#define N 64
static unsigned char S_[N * 4], D_[N * 4], O_[N * 4]; static const F CC[4] = { .2f, .4f, .6f, .8f };
static F fa(int f, int c, const F *s, const F *d) { switch (f) { case 0: return 0; case 1: return 1; case 2: return s[c]; case 3: return 1 - s[c]; case 4: return s[3]; case 5: return 1 - s[3]; case 6: return d[c]; case 7: return 1 - d[c]; case 8: return d[3]; case 9: return 1 - d[3]; case 10: return c == 3 ? 1 : (s[3] < 1 - d[3] ? s[3] : 1 - d[3]); case 11: return CC[c]; default: return 1 - CC[c]; } }
static F op(int e, F s, F d, F fs, F fd) { F r = e == 0 ? s * fs + d * fd : e == 1 ? s * fs - d * fd : e == 2 ? d * fd - s * fs : e == 3 ? (s < d ? s : d) : (s > d ? s : d); return r < 0 ? 0 : r > 1 ? 1 : r; }
int main(int argc, char **argv)
{
	glinit(); void (*bfs)(U, U, U, U) = sym(hG, "glBlendFuncSeparate"); void (*bes)(U, U) = sym(hG, "glBlendEquationSeparate"); void (*bc)(F, F, F, F) = sym(hG, "glBlendColor"); void (*cm)(unsigned char, unsigned char, unsigned char, unsigned char) = sym(hG, "glColorMask");
	unsigned r = 12345; for (int i = 0; i < N * 4; i++) { r = r * 1103515245 + 12345; S_[i] = r >> 16; r = r * 1103515245 + 12345; D_[i] = r >> 16; } for (int i = 0; i < 4; i++) { S_[i] = 0; S_[4 + i] = 255; D_[8 + i] = 0; D_[12 + i] = 255; }
	U st = tex(N, 1, S_), dt = tex(N, 1, D_), f; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glViewport(0, 0, N, 1);
	static const F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, q); bc(CC[0], CC[1], CC[2], CC[3]);
	U p = prog("precision highp float; varying vec2 uv; uniform sampler2D t; void main(){ gl_FragColor=texture2D(t,uv); }"), p2 = prog("precision highp float; varying vec2 uv; uniform sampler2D t; void main(){ gl_FragColor=texture2D(t,uv)*3.0-1.0; }");
	int bad = 0, tot = 0, only = argc > 1 ? atoi(argv[1]) : -1, big = 0; r = 99;
	for (int fm = 0; fm < 2; fm++) { U rt; glGenTextures(1, &rt); glBindTexture(0x0DE1, rt); glTexParameteri(0x0DE1, 0x2801, 0x2600); glTexParameteri(0x0DE1, 0x2800, 0x2600); glTexImage2D(0x0DE1, 0, fm ? 0x1907 : 0x1908, N, 1, 0, fm ? 0x1907 : 0x1908, fm ? 0x8363 : 0x1401, NULL);
		glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0); if (glCheckFramebufferStatus(0x8D40) != 0x8CD5) { printf("fb\n"); return 1; }
		for (int t = 0; t < 5 * 13 * 13 / 3 + 130; t++) { int e, ea, a, b, a2, b2, m = 15, un = 0; if (t < 169) { a = a2 = t / 13; b = b2 = t % 13; e = ea = 0; } else {
#define R(n) (r = r * 1103515245 + 12345, (r >> 16) % (n))
				a = R(13); b = R(13); a2 = R(13); b2 = R(13); e = R(5); ea = R(5); if (R(4) == 0) m = R(16); un = R(3) == 0; }
			if (only >= 0 && t != only) continue;
			glDisable(0x0BE2); cm(1, 1, 1, 1); glUseProgram(p); glBindTexture(0x0DE1, dt); glDrawArrays(5, 0, 4);
			unsigned char d0[N * 4]; glReadPixels(0, 0, N, 1, 0x1908, 0x1401, d0);
			glEnable(0x0BE2); bfs(fac[a], fac[b], fac[a2], fac[b2]); bes(eq[e], eq[ea]); cm(m & 1, m >> 1 & 1, m >> 2 & 1, m >> 3 & 1); glUseProgram(un ? p2 : p); glBindTexture(0x0DE1, st); glDrawArrays(5, 0, 4); glReadPixels(0, 0, N, 1, 0x1908, 0x1401, O_);
			int nb = 0, w = 0, wi = 0; for (int i = 0; i < N; i++) { F s[4], d[4]; for (int c = 0; c < 4; c++) { s[c] = S_[i * 4 + c] / 255.f; if (un) { s[c] = s[c] * 3 - 1; s[c] = s[c] < 0 ? 0 : s[c] > 1 ? 1 : s[c]; } d[c] = d0[i * 4 + c] / 255.f; }
				for (int c = 0; c < (fm ? 3 : 4); c++) { F x = op(c == 3 ? ea : e, s[c], d[c], fa(c == 3 ? a2 : a, c, s, d), fa(c == 3 ? b2 : b, c, s, d)); if (!(m >> c & 1)) x = d[c];
					F df = x * 255 - O_[i * 4 + c]; df = df < 0 ? -df : df; F tol = fm ? (c == 1 ? 5.6f : 9.6f) : 1.6f; if (df > tol) { nb++; if (df > w) { w = df; wi = i * 4 + c; } } } }
			tot++; if (nb) { bad++; if (big++ < 25) printf("BAD %s #%d rgb %s(%s,%s) a %s(%s,%s) mask %x range %d: %d wrong, worst %d at %d.%c src %02x dst %02x got %02x\n", fm ? "565" : "8888", t, en[e], fn_[a], fn_[b], en[ea], fn_[a2], fn_[b2], m, un, nb, w, wi / 4, "RGBA"[wi & 3], S_[wi], d0[wi], O_[wi]); } } }
	printf("glblend: %d of %d combinations wrong, GL error %x\n", bad, tot, glGetError()); return bad != 0;
}
