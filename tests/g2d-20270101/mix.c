// mix [SECONDS]: GPU frames (n textured layers, 1280x720) alone, with a 90 degree rotation by the GPU, and with one by the G2D in parallel; ms per frame, runs interleaved
#include "../../tools/gpu/driver-tests/gl.inc"
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>
static int fd = -1, busy;
#define X(r, p) do { if (ioctl(fd, r, p)) { printf("%s: %s\n", #r, strerror(errno)); exit(1); } } while (0)
static enum v4l2_buf_type ty[2] = { V4L2_BUF_TYPE_VIDEO_OUTPUT, V4L2_BUF_TYPE_VIDEO_CAPTURE };
static void g2d_init(void)
{
	for (int i = 0; i < 8; i++) { char p[32]; struct v4l2_capability c; sprintf(p, "/dev/video%d", i); int t = open(p, O_RDWR); if (t < 0) continue; if (!ioctl(t, VIDIOC_QUERYCAP, &c) && strstr((char *)c.driver, "rotate")) { fd = t; break; } close(t); } if (fd < 0) { printf("no rotate device\n"); exit(1); }
	struct v4l2_control c = { V4L2_CID_ROTATE, 90 }; X(VIDIOC_S_CTRL, &c);
	for (int i = 0; i < 2; i++) { struct v4l2_format f = { .type = ty[i] }; f.fmt.pix.pixelformat = V4L2_PIX_FMT_XBGR32; f.fmt.pix.width = i ? 720 : 1280; f.fmt.pix.height = i ? 1280 : 720; X(VIDIOC_S_FMT, &f); struct v4l2_requestbuffers r = { .count = i ? 3 : 1, .type = ty[i], .memory = V4L2_MEMORY_MMAP }; X(VIDIOC_REQBUFS, &r); if (i) for (U k = 0; k < r.count; k++) { struct v4l2_buffer b = { .type = ty[1], .memory = V4L2_MEMORY_MMAP, .index = k }; X(VIDIOC_QBUF, &b); } X(VIDIOC_STREAMON, &ty[i]); }
}
static void g2d_wait(void) { if (!busy) return; struct pollfd p = { fd, POLLIN, 0 }; if (poll(&p, 1, 2000) != 1) { printf("G2D timeout\n"); exit(1); } for (int i = 1; i >= 0; i--) { struct v4l2_buffer b = { .type = ty[i], .memory = V4L2_MEMORY_MMAP }; X(VIDIOC_DQBUF, &b); if (i) X(VIDIOC_QBUF, &b); } busy = 0; }
static void g2d_kick(void) { g2d_wait(); struct v4l2_buffer b = { .type = ty[0], .memory = V4L2_MEMORY_MMAP, .bytesused = 1280 * 720 * 4 }; X(VIDIOC_QBUF, &b); busy = 1; }
int main(int ac, char **av)
{
	double secs = ac > 1 ? atof(av[1]) : 1; glinit(); if (!strstr(glGetString(0x1F01), "PowerVR")) { printf("wrong renderer\n"); return 2; } g2d_init();
	F q[] = { -1, -1, 1, -1, -1, 1, 1, 1 }; U vb; glGenBuffers(1, &vb); glBindBuffer(0x8892, vb); glBufferData(0x8892, sizeof q, q, 0x88E4); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 2, 0x1406, 0, 0, NULL);
	U p[2] = { prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ gl_FragColor=texture2D(s,uv)*0.5; }"), prog("precision highp float; varying vec2 uv; uniform sampler2D s; void main(){ gl_FragColor=texture2D(s,vec2(uv.y,1.0-uv.x)); }") };
	unsigned char *px = malloc(1280 * 720 * 4); for (long i = 0; i < 1280 * 720 * 4; i++) px[i] = i * 2654435761u >> 24;
	U src = tex(1280, 720, px), r[2] = { tex(1280, 720, NULL), tex(720, 1280, NULL) }, f[2]; glGenFramebuffers(2, f); for (int i = 0; i < 2; i++) { glBindFramebuffer(0x8D40, f[i]); glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, r[i], 0); } glBlendFunc(1, 1);
	int layers[] = { 0, 1, 3, 6 }; const char *nm[3] = { "alone", "GPU turns", "G2D turns" };
	for (int l = 0; l < 4; l++) { double res[3][5]; for (int k = 0; k < 5; k++) for (int m = 0; m < 3; m++) { if (!l && !m) { res[m][k] = 0; continue; } int n = 0; double t0 = ms(), t; do { if (l) { glBindFramebuffer(0x8D40, f[0]); glViewport(0, 0, 1280, 720); glClear(0x4000); glUseProgram(p[0]); glBindTexture(0x0DE1, src); glEnable(0x0BE2); for (int i = 0; i < layers[l]; i++) glDrawArrays(5, 0, 4); glDisable(0x0BE2); }
				if (m == 1) { glBindFramebuffer(0x8D40, f[1]); glViewport(0, 0, 720, 1280); glClear(0x4000); glUseProgram(p[1]); glBindTexture(0x0DE1, l ? r[0] : src); glDrawArrays(5, 0, 4); } if (m == 2) g2d_kick(); if (l || m == 1) glFinish(); n++; t = ms() - t0; } while (t < secs * 1000); g2d_wait(); res[m][k] = (ms() - t0) / n; }
		printf("%d layers:", layers[l]); for (int m = 0; m < 3; m++) { qsort(res[m], 5, 8, cmp); printf("  %s %.2f ms (%.2f-%.2f)", nm[m], res[m][2], res[m][0], res[m][4]); } printf("\n"); fflush(stdout); }
	return 0;
}
