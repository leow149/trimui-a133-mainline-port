// glops.c W H [SECONDS [ALPHA BITS]] (0 0: fullscreen): draws in a window in many ways and prints a checksum per OpenGL operation that reads it or draws over it.
// Same size, different angle (MESA_EGL_WL_STORE_ROTATION): every line must be the same. The pattern has a different colour in every pixel.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include "xdg.h"
static struct wl_compositor *comp; static struct xdg_wm_base *wm; static int W, H, conf; static unsigned char *px;
static void ping(void *d, struct xdg_wm_base *b, uint32_t s) { xdg_wm_base_pong(b, s); }
static const struct xdg_wm_base_listener wml = {ping};
static void glob(void *d, struct wl_registry *r, uint32_t n, const char *i, uint32_t v) {
   if (!strcmp(i, "wl_compositor")) comp = wl_registry_bind(r, n, &wl_compositor_interface, 4);
   if (!strcmp(i, "xdg_wm_base")) { wm = wl_registry_bind(r, n, &xdg_wm_base_interface, 1); xdg_wm_base_add_listener(wm, &wml, 0); } }
static void gone(void *d, struct wl_registry *r, uint32_t n) {}
static const struct wl_registry_listener rl = {glob, gone};
static void sconf(void *d, struct xdg_surface *s, uint32_t n) { xdg_surface_ack_configure(s, n); conf = 1; }
static const struct xdg_surface_listener sl = {sconf};
static void tconf(void *d, struct xdg_toplevel *t, int32_t w, int32_t h, struct wl_array *a) { if (!W && w) { W = w; H = h; } }
static void tclose(void *d, struct xdg_toplevel *t) { exit(1); }
static const struct xdg_toplevel_listener tl = {tconf, tclose};
static void sum(const char *n, int w, int h) { if (getenv("DUMP") && !strcmp(getenv("DUMP"), n)) { FILE *o = fopen(getenv("DUMPFILE"), "wb"); fwrite(px, 4, w * h, o); fclose(o); } unsigned long long s = 14695981039346656037ull; for (int i = 0; i < w * h * 4; i++) s = (s ^ px[i]) * 1099511628211ull;
   printf("%-34s %016llx%s\n", n, s, glGetError() ? " GL ERROR" : ""); }
static GLuint prog(const char *f) { GLuint p = glCreateProgram(); const char *v = "#version 300 es\nvoid main(){vec2 p=vec2(gl_VertexID&1,gl_VertexID>>1)*4.0-1.0;gl_Position=vec4(p,0,1);}";
   for (int i = 0; i < 2; i++) { GLuint s = glCreateShader(i ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER); glShaderSource(s, 1, i ? &f : &v, 0); glCompileShader(s); glAttachShader(p, s); }
   glLinkProgram(p); GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { puts("shader error"); exit(1); } return p; }
static GLuint tex, fbo, p1, p2;
static void draw(GLuint p) { glUseProgram(p); glDrawArrays(GL_TRIANGLES, 0, 3); }
static void target(void) { glBindFramebuffer(GL_FRAMEBUFFER, fbo); glDisable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glBindFramebuffer(GL_READ_FRAMEBUFFER, 0); }
static void readfbo(const char *n) { glBindFramebuffer(GL_FRAMEBUFFER, fbo); glDisable(GL_SCISSOR_TEST); memset(px, 0, W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px); sum(n, W, H); glBindFramebuffer(GL_FRAMEBUFFER, 0); }
int main(int c, char **v) { setvbuf(stdout, 0, _IOLBF, 0);
   W = atoi(v[1]); H = atoi(v[2]); int full = !W, hold = c > 3 ? atoi(v[3]) : 0, alpha = c > 4 ? atoi(v[4]) : 8;
   struct wl_display *d = wl_display_connect(0); struct wl_registry *r = wl_display_get_registry(d); wl_registry_add_listener(r, &rl, 0); wl_display_roundtrip(d);
   struct wl_surface *s = wl_compositor_create_surface(comp); struct xdg_surface *x = xdg_wm_base_get_xdg_surface(wm, s); xdg_surface_add_listener(x, &sl, 0);
   struct xdg_toplevel *t = xdg_surface_get_toplevel(x); xdg_toplevel_add_listener(t, &tl, 0); xdg_toplevel_set_app_id(t, "glops"); if (full) xdg_toplevel_set_fullscreen(t, 0);
   wl_surface_commit(s); while (!conf) wl_display_dispatch(d);
   if (!W) { W = 1280; H = 720; }
   EGLDisplay e = eglGetDisplay((EGLNativeDisplayType)d); eglInitialize(e, 0, 0); eglBindAPI(EGL_OPENGL_ES_API); EGLConfig cf; EGLint n;
   EGLint ca[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, alpha, EGL_DEPTH_SIZE, 24, EGL_NONE}, xa[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
   EGLConfig all[64]; eglChooseConfig(e, ca, all, 64, &n); cf = all[0]; for (int i = 0; i < n; i++) { EGLint q; eglGetConfigAttrib(e, all[i], EGL_ALPHA_SIZE, &q); EGLint z; eglGetConfigAttrib(e, all[i], EGL_RED_SIZE, &z); if (q == alpha && z == 8) { cf = all[i]; break; } } EGLContext g = eglCreateContext(e, cf, 0, xa);
   struct wl_egl_window *w = wl_egl_window_create(s, W, H); EGLSurface es = eglCreateWindowSurface(e, cf, (EGLNativeWindowType)w, 0); eglMakeCurrent(e, es, es, g);
   fprintf(stderr, "%dx%d %s framebuffer fetch: %s\n", W, H, glGetString(GL_RENDERER), strstr((char *)glGetString(GL_EXTENSIONS), "framebuffer_fetch") ? "yes" : "no");
   px = malloc(W * H * 16); GLuint va; glGenVertexArrays(1, &va); glBindVertexArray(va); glPixelStorei(GL_PACK_ALIGNMENT, 1);
   p1 = prog("#version 300 es\nprecision highp float;out vec4 o;void main(){ivec2 p=ivec2(gl_FragCoord);o=vec4(p.x&255,p.y&255,((p.x>>8)&7)|(((p.y>>8)&7)<<4)|8,255)/255.0;}");
   p2 = prog("#version 300 es\nprecision highp float;out vec4 o;void main(){o=vec4(1,0.5,0.25,0.5);}");
   glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, W, H); glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
   glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); glBindFramebuffer(GL_FRAMEBUFFER, 0);
   int a = W / 4 + 3, b = H / 3 + 5, cw = W / 2 - 7, ch = H / 2 - 9;
#define FRESH glBindFramebuffer(GL_FRAMEBUFFER, 0); glDisable(GL_SCISSOR_TEST); glDisable(GL_BLEND); glViewport(0, 0, W, H); draw(p1)
#define READ(n) memset(px, 0, W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px); sum(n, W, H)
   FRESH; READ("read all");
   FRESH; memset(px, 0, W * H * 4); glReadPixels(a, b, cw, ch, GL_RGBA, GL_UNSIGNED_BYTE, px); sum("read part", cw, ch);
   FRESH; GLuint pbo; glGenBuffers(1, &pbo); glBindBuffer(GL_PIXEL_PACK_BUFFER, pbo); glBufferData(GL_PIXEL_PACK_BUFFER, W * H * 4, 0, GL_STREAM_READ); glReadPixels(a, b, cw, ch, GL_RGBA, GL_UNSIGNED_BYTE, 0);
   void *m = glMapBufferRange(GL_PIXEL_PACK_BUFFER, 0, cw * ch * 4, GL_MAP_READ_BIT); memcpy(px, m, cw * ch * 4); glUnmapBuffer(GL_PIXEL_PACK_BUFFER); glBindBuffer(GL_PIXEL_PACK_BUFFER, 0); sum("read part into a buffer", cw, ch);
   FRESH; glEnable(GL_SCISSOR_TEST); glScissor(a, b, cw, ch); glClearColor(0.2, 0.4, 0.6, 1); glClear(GL_COLOR_BUFFER_BIT); READ("clear a part");
   FRESH; READ("read, then"); glEnable(GL_SCISSOR_TEST); glScissor(a, b, cw, ch); draw(p2); READ("  draw a part over it");
   glDisable(GL_SCISSOR_TEST); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glViewport(a / 2, b / 2, cw, ch); draw(p2); READ("  blend, small viewport");
   FRESH; target(); glBindFramebuffer(GL_FRAMEBUFFER, 0); FRESH; glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, W, H); readfbo("copy to texture");
   target(); FRESH; glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 11, 7, a, b, cw, ch); readfbo("copy a part to texture");
   struct { const char *n; int s[4], d[4], sc; GLenum f; } bl[] = {
      {"blit", {0, 0, W, H}, {0, 0, W, H}, 0, GL_NEAREST}, {"blit, cut", {0, 0, W, H}, {0, 0, W, H}, 1, GL_NEAREST}, {"blit, flipped", {0, 0, W, H}, {0, H, W, 0}, 0, GL_NEAREST},
      {"blit, flipped, cut", {0, 0, W, H}, {W, 0, 0, H}, 1, GL_NEAREST}, {"blit, part, smaller", {a, b, a + cw, b + ch}, {0, 0, W / 4, H / 4}, 0, GL_NEAREST},
      {"blit, part, larger, cut", {a, b, a + cw / 2, b + ch / 2}, {0, 0, W, H}, 1, GL_NEAREST}, {"blit, part, larger, smooth, cut", {a, b, a + cw / 2, b + ch / 2}, {0, 0, W, H}, 1, GL_LINEAR}};
   for (unsigned i = 0; i < sizeof(bl) / sizeof(*bl); i++) { target(); FRESH; glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fbo); if (bl[i].sc) { glEnable(GL_SCISSOR_TEST); glScissor(a, b, cw, ch); }
      glBlitFramebuffer(bl[i].s[0], bl[i].s[1], bl[i].s[2], bl[i].s[3], bl[i].d[0], bl[i].d[1], bl[i].d[2], bl[i].d[3], GL_COLOR_BUFFER_BIT, bl[i].f); readfbo(bl[i].n); }
   FRESH; glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, W, H); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo); glEnable(GL_SCISSOR_TEST); glScissor(a, b, cw, ch);
   glBlitFramebuffer(0, 0, W, H, 0, H, W, 0, GL_COLOR_BUFFER_BIT, GL_NEAREST); glBindFramebuffer(GL_FRAMEBUFFER, 0); glDisable(GL_SCISSOR_TEST); READ("blit into the window, cut");
   for (int i = 0; i < 5; i++) { FRESH; eglSwapBuffers(e, es); } FRESH; READ("after 5 pictures");
   if (!full) { wl_egl_window_resize(w, W - 38, H - 21, 0, 0); eglSwapBuffers(e, es); W -= 38; H -= 21; FRESH; READ("after a resize"); }
   FRESH; glEnable(GL_SCISSOR_TEST); glScissor(0, 0, W / 3, H / 3); draw(p2); glDisable(GL_SCISSOR_TEST); // orange: bottom left
   eglSwapBuffers(e, es); for (int i = 0; i < hold * 20; i++) { FRESH; glEnable(GL_SCISSOR_TEST); glScissor(0, 0, W / 3, H / 3); draw(p2); eglSwapBuffers(e, es); usleep(40000); }
   return 0; }
