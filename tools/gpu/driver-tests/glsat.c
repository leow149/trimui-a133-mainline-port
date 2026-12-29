// glsat: does clamp(x,0,1) with constants (saturate modifier) equal min(max(x,u0),u1) with uniforms, bit by bit?
#include "gl.inc"
int main(void)
{
	glinit(); U f; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glViewport(0, 0, 256, 16); U rt = tex(256, 16, NULL); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0);
	static const F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, q);
	I (*gul)(U, const char *) = sym(hG, "glGetUniformLocation"); void (*u4)(I, F, F, F, F) = sym(hG, "glUniform4f"); void (*rp)(I, I, I, I, U, U, void *) = sym(hG, "glReadPixels");
	static const char *form[][3] = { { "add", "k.x+t*k.y", "" }, { "mul", "(k.x+t*k.y)*k.z", "" }, { "mad", "k.x*k.z+t*k.y", "" }, { "plain", "e0", "float e0=k.x+t*k.y; e0=fract(e0*0.25)*4.0;" } };
	static const F K[][3] = { { 1, 5.9604645e-8f, 1 }, { 0, 1e-9f, 1 }, { 0, 1e-41f, 1 }, { 0.5, 0.01f, 1 }, { 1, 0.0123f, 0.37f }, { 1, 5.9604645e-8f, 0.99999994f } };
	int tot = 0; for (int m = 0; m < 4; m++) { char s[900]; sprintf(s, "precision highp float; uniform vec4 k; uniform vec4 b; void main(){ float t=floor(gl_FragCoord.x)-128.0; %s float s=clamp(%s,0.0,1.0); float r=min(max(%s,b.x),b.y); float d=(s-r)*b.z; gl_FragColor=vec4(s==r?1.0:0.0, d>0.0?1.0:0.0, abs(d)/255.0, r); }", form[m][2], form[m][1], form[m][1]);
		U p = prog(s); glUseProgram(p);
		for (int c = 0; c < 6; c++) { u4(gul(p, "k"), K[c][0], K[c][1], K[c][2], 0); u4(gul(p, "b"), 0, 1, 16777216.0f, 0); glDrawArrays(5, 0, 4); static unsigned char px[256 * 4]; rp(0, 0, 256, 1, 0x1908, 0x1401, px); int n = 0, first = -1; for (int i = 0; i < 256; i++) if (px[i * 4] != 255) { if (!n++) first = i; }
			tot += n; printf("%-6s x around %g step %g times %g: %3d of 256 differ", form[m][0], K[c][0], K[c][1], K[c][2], n); if (n) printf("; first at t=%d: difference %s%d/2^24, min/max result %d/255", first - 128, px[first * 4 + 1] ? "+" : "-", px[first * 4 + 2], px[first * 4 + 3]); printf("\n"); } }
	printf("total %d\n", tot); return 0;
}
