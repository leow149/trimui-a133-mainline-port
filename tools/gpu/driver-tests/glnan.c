// glnan: min/max/clamp with NaN and infinity in either operand; a number must win against NaN
#include <math.h>
#include "gl.inc"
int main(void)
{
	glinit(); U f; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glViewport(0, 0, 16, 16); U rt = tex(16, 16, NULL); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0);
	static const F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, q);
	I (*gul)(U, const char *) = sym(hG, "glGetUniformLocation"); void (*u4)(I, F, F, F, F) = sym(hG, "glUniform4f"); void (*rp)(I, I, I, I, U, U, void *) = sym(hG, "glReadPixels");
	static const char *e[] = { "min(k.x,k.y)", "max(k.x,k.y)", "min(k.x*k.z,k.y*k.z)", "max(k.x*k.z,k.y*k.z)", "min(-k.x,abs(k.y))", "max(-k.x,abs(k.y))", "min(k.x*k.z,0.5)", "max(0.5,k.y*k.z)" };
	const F V[] = { NAN, -NAN, INFINITY, -INFINITY, 0, 1, -2, 0.25f, 3e30f }; int n = sizeof V / sizeof *V, bad = 0, tot = 0;
	for (int m = 0; m < 8; m++) { char s[900]; sprintf(s, "precision highp float; uniform vec4 k; void main(){ float r=%s; gl_FragColor=vec4(r==k.w?1.0:0.0, r!=r?1.0:0.0, 0.0, 1.0); }", e[m]);
		U p = prog(s); glUseProgram(p); int b = 0;
		for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) { F x = V[i], y = V[j]; if (m == 4 || m == 5) x = -x, y = fabsf(y); if (m == 6) y = 0.5f; if (m == 7) x = 0.5f;
			F r = m & 1 ? fmaxf(x, y) : fminf(x, y); u4(gul(p, "k"), V[i], V[j], 1, isnan(r) ? 0 : r); glDrawArrays(5, 0, 4); static unsigned char px[4]; rp(8, 8, 1, 1, 0x1908, 0x1401, px);
			tot++; if (isnan(r) ? px[1] != 255 : px[0] != 255) { if (!b++) printf("%s: a=%g b=%g wrong, expected %g, NaN result %d\n", e[m], V[i], V[j], r, px[1] == 255); bad++; } } }
	printf("glnan: %d of %d wrong\n", bad, tot); return 0;
}
