// rot [RUNS]: rotate 1280x720 and other sizes with the G2D (V4L2, sun8i-rotate), compare every pixel with a rotation by the CPU, print the time per frame
#include <errno.h>
#include <fcntl.h>
#include <linux/videodev2.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static double cpu(void) { struct timespec t; clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static int cmp(const void *a, const void *b) { double d = *(double *)a - *(double *)b; return (d > 0) - (d < 0); }
#define X(r, p) do { if (ioctl(fd, r, p)) { printf("%s: %s\n", #r, strerror(errno)); return 1; } } while (0)
static int run(int fd, int w, int h, int rot, int n)
{
	struct v4l2_control c = { V4L2_CID_ROTATE, rot }; X(VIDIOC_S_CTRL, &c); enum v4l2_buf_type ty[2] = { V4L2_BUF_TYPE_VIDEO_OUTPUT, V4L2_BUF_TYPE_VIDEO_CAPTURE }; struct v4l2_format f[2]; uint32_t *m[2], *cm[8]; size_t len[2]; int nc = 0;
	for (int i = 0; i < 2; i++) { memset(&f[i], 0, sizeof f[i]); f[i].type = ty[i]; f[i].fmt.pix.pixelformat = V4L2_PIX_FMT_XBGR32; f[i].fmt.pix.field = V4L2_FIELD_NONE; f[i].fmt.pix.width = i && rot % 180 ? h : w; f[i].fmt.pix.height = i && rot % 180 ? w : h; X(VIDIOC_S_FMT, &f[i]);
		struct v4l2_requestbuffers r = { .count = i ? 3 : 1, .type = ty[i], .memory = V4L2_MEMORY_MMAP }; X(VIDIOC_REQBUFS, &r); struct v4l2_buffer b = { .type = ty[i], .memory = V4L2_MEMORY_MMAP }; X(VIDIOC_QUERYBUF, &b); len[i] = b.length; m[i] = mmap(NULL, b.length, 3, MAP_SHARED, fd, b.m.offset); if (m[i] == MAP_FAILED) { perror("mmap"); return 1; }
		if (i) for (nc = 0; nc < (int)r.count && nc < 8; nc++) { b.index = nc; X(VIDIOC_QUERYBUF, &b); cm[nc] = mmap(NULL, b.length, 3, MAP_SHARED, fd, b.m.offset); if (cm[nc] == MAP_FAILED) { perror("mmap"); return 1; } memset(cm[nc], 0x55, b.length); X(VIDIOC_QBUF, &b); } }
	int ow = f[1].fmt.pix.width, oh = f[1].fmt.pix.height, sp = f[0].fmt.pix.bytesperline / 4, dp = f[1].fmt.pix.bytesperline / 4; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) m[0][y * sp + x] = 0xff000000 | x << 12 | y;
	for (int i = 0; i < 2; i++) X(VIDIOC_STREAMON, &ty[i]); uint32_t *o = malloc(len[1]); double *v = malloc(n * 8), c0 = cpu(), t0 = ms();
	for (int k = 0; k < n; k++) { double a = ms(); struct v4l2_buffer b[2] = { { .type = ty[0], .memory = V4L2_MEMORY_MMAP, .bytesused = len[0] }, { .type = ty[1], .memory = V4L2_MEMORY_MMAP } }; X(VIDIOC_QBUF, &b[0]); struct pollfd p = { fd, POLLIN, 0 }; if (poll(&p, 1, 2000) != 1) { printf("%dx%d %d: no interrupt within 2 s\n", w, h, rot); return 2; } X(VIDIOC_DQBUF, &b[1]); X(VIDIOC_DQBUF, &b[0]); if (b[1].flags & V4L2_BUF_FLAG_ERROR) printf("error flag\n"); v[k] = ms() - a; if (k == n - 1) memcpy(o, cm[b[1].index], len[1]); X(VIDIOC_QBUF, &b[1]); }
	double wall = ms() - t0, cp = cpu() - c0; long bad = 0; int fx = -1, fy = -1; uint32_t got = 0, want = 0;
	for (int y = 0; y < oh; y++) for (int x = 0; x < ow; x++) { int sx = rot == 90 ? y : rot == 180 ? w - 1 - x : rot == 270 ? w - 1 - y : x, sy = rot == 90 ? h - 1 - x : rot == 180 ? h - 1 - y : rot == 270 ? x : y; uint32_t e = 0xff000000 | sx << 12 | sy; if ((o[y * dp + x] ^ e) & 0xffffff && !bad++) fx = x, fy = y, got = o[y * dp + x], want = e; }
	qsort(v, n, 8, cmp); printf("%4dx%-4d %3d -> %4dx%-4d: %ld wrong", w, h, rot, ow, oh, bad); if (bad) printf(" (first %d,%d %08x, expected %08x)", fx, fy, got, want); printf(", median %.2f ms, max %.2f ms, CPU %.2f ms per frame (%.0f %%)\n", v[n / 2], v[n - 1], cp / n, 100 * cp / wall);
	for (int i = 0; i < nc; i++) munmap(cm[i], len[1]); for (int i = 0; i < 2; i++) { X(VIDIOC_STREAMOFF, &ty[i]); munmap(m[i], len[i]); struct v4l2_requestbuffers r = { .count = 0, .type = ty[i], .memory = V4L2_MEMORY_MMAP }; X(VIDIOC_REQBUFS, &r); } free(v); free(o); return bad != 0;
}
int main(int ac, char **av)
{
	int n = ac > 1 ? atoi(av[1]) : 200, fd = -1; for (int i = 0; i < 8; i++) { char p[32]; struct v4l2_capability c; sprintf(p, "/dev/video%d", i); int t = open(p, O_RDWR); if (t < 0) continue; if (!ioctl(t, VIDIOC_QUERYCAP, &c) && strstr((char *)c.driver, "rotate")) { fd = t; printf("%s %s\n", p, c.driver); break; } close(t); } if (fd < 0) { printf("no rotate device\n"); return 1; }
	int z[][2] = { {1280,720},{720,1280},{640,360},{64,48} }, rc = 0; for (int s = 0; s < 4; s++) for (int r = 0; r < 360; r += 90) { int e = run(fd, z[s][0], z[s][1], r, n); if (e == 2) return 2; rc |= e; } return rc;
}
