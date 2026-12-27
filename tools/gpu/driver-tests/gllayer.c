// gllayer: cost per blended layer for shaders with different needs, 720x1280 RGBA8888
#include "gl.inc"
int main(int argc, char **argv)
{
	glinit(); U f; glGenFramebuffers(1, &f); glBindFramebuffer(0x8D40, f); glViewport(0, 0, 720, 1280); U rt = tex(720, 1280, NULL); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, rt, 0);
	static unsigned char pic[512 * 512 * 4]; for (int i = 0; i < sizeof(pic); i++) pic[i] = (i * 37) >> 3 & 127; U pt = tex(512, 512, pic), one = tex(1, 1, pic);
	static const F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, q);
	I (*gul)(U, const char *) = sym(hG, "glGetUniformLocation"); void (*u4)(I, F, F, F, F) = sym(hG, "glUniform4f");
	static const char *fs[][2] = { { "constant", "gl_FragColor=vec4(0.1,0.2,0.3,0.5);" }, { "uniform", "gl_FragColor=a;" }, { "varying", "gl_FragColor=vec4(uv,0.0,0.5);" }, { "fragcoord", "gl_FragColor=vec4(gl_FragCoord.xy*0.001,0.0,0.5);" },
		{ "tex 512", "gl_FragColor=texture2D(t,uv);" }, { "tex 1x1", "gl_FragColor=texture2D(t,uv);" }, { "tex const uv", "gl_FragColor=texture2D(t,vec2(0.3,0.4));" }, { "varying+16 mul", "vec4 x=vec4(uv,uv); for(int i=0;i<4;i++) x=x*x+a; gl_FragColor=x;" } };
	glClearColor(0, 0, 0, 0); void (*en)(U) = argc > 1 && argv[1][0] == 'n' ? glDisable : glEnable;
	for (int s = 0; s < 8; s++) { char src[600]; sprintf(src, "precision mediump float; varying highp vec2 uv; uniform sampler2D t; uniform mediump vec4 a; void main(){ %s }", fs[s][1]); U p = prog(src); glUseProgram(p); I l = gul(p, "a"); if (l >= 0) u4(l, .1f, .2f, .3f, .5f);
		glBindTexture(0x0DE1, s == 5 ? one : pt); en(0x0BE2); glBlendFunc(1, 0x303); double r[2]; for (int k = 0; k < 2; k++) { double v[9]; for (int j = 0; j < 9; j++) { double t0 = ms(); glClear(0x4000); for (int i = 0; i < (k ? 9 : 1); i++) glDrawArrays(5, 0, 4); glFinish(); v[j] = ms() - t0; } qsort(v, 9, 8, cmp); r[k] = v[4]; }
		printf("%-16s 1 layer %6.2f  9 layers %6.2f  per layer %5.2f ms\n", fs[s][0], r[0], r[1], (r[1] - r[0]) / 8); }
	return 0;
}
