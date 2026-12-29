// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * vbmon SECONDS OUTFILE: at every vertical blank, record which framebuffer each
 * active plane shows. A new one means that the screen shows a new picture.
 * Needs no DRM master, so it works next to any compositor or game.
 * Output: "seq time_us fb0 fb1 ..." per vblank, one column per plane.
 */
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <drm/drm.h>
#include <drm/drm_mode.h>

#define MAXP 8

struct rec { uint32_t seq; int64_t us; uint32_t fb[MAXP]; };

static volatile sig_atomic_t stop;
static void on_stop(int s) { (void)s; stop = 1; }

static int xioctl(int fd, unsigned long req, void *arg)
{
	int r;

	do
		r = ioctl(fd, req, arg);
	while (r < 0 && (errno == EINTR || errno == EAGAIN) && !stop);
	return r;
}

/* The display controller is the card that has planes with a CRTC */
static int open_card(uint32_t *planes, int *n)
{
	char path[32];

	for (int i = 0; i < 4; i++) {
		struct drm_set_client_cap cap = { DRM_CLIENT_CAP_UNIVERSAL_PLANES, 1 };
		struct drm_mode_get_plane_res res = { 0 };
		uint32_t ids[64];
		int fd;

		snprintf(path, sizeof(path), "/dev/dri/card%d", i);
		fd = open(path, O_RDWR | O_CLOEXEC);
		if (fd < 0)
			continue;
		ioctl(fd, DRM_IOCTL_SET_CLIENT_CAP, &cap);
		/* If no other program is master, we became it: give it up */
		ioctl(fd, DRM_IOCTL_DROP_MASTER, 0);
		res.plane_id_ptr = (uintptr_t)ids;
		res.count_planes = 64;
		if (!ioctl(fd, DRM_IOCTL_MODE_GETPLANERESOURCES, &res) && res.count_planes) {
			*n = res.count_planes < MAXP ? res.count_planes : MAXP;
			memcpy(planes, ids, *n * sizeof(*ids));
			return fd;
		}
		close(fd);
	}
	return -1;
}

int main(int argc, char **argv)
{
	struct sched_param sp = { .sched_priority = 20 };
	uint32_t planes[MAXP];
	struct rec *r;
	size_t max, k = 0;
	int fd, n = 0;
	double secs;
	FILE *f;

	if (argc != 3)
		return fprintf(stderr, "usage: vbmon SECONDS OUTFILE\n"), 2;
	secs = atof(argv[1]);
	max = secs * 130 + 100;
	r = calloc(max, sizeof(*r));
	fd = open_card(planes, &n);
	if (fd < 0 || !r)
		return fprintf(stderr, "vbmon: no display controller\n"), 1;
	signal(SIGTERM, on_stop);
	signal(SIGINT, on_stop);
	memset(r, 0, max * sizeof(*r));
	mlockall(MCL_CURRENT);
	sched_setscheduler(0, SCHED_FIFO, &sp);

	while (!stop && k < max) {
		union drm_wait_vblank vb = { .request = { .type = _DRM_VBLANK_RELATIVE, .sequence = 1 } };

		if (xioctl(fd, DRM_IOCTL_WAIT_VBLANK, &vb)) {
			struct timespec ts = { 0, 16000000 };

			if (stop)
				break;
			nanosleep(&ts, NULL);	/* display off */
			continue;
		}
		r[k].seq = vb.reply.sequence;
		r[k].us = vb.reply.tval_sec * 1000000LL + vb.reply.tval_usec;
		for (int i = 0; i < n; i++) {
			struct drm_mode_get_plane p = { .plane_id = planes[i] };

			if (!xioctl(fd, DRM_IOCTL_MODE_GETPLANE, &p) && p.crtc_id)
				r[k].fb[i] = p.fb_id;
		}
		k++;
		if (r[k - 1].us - r[0].us > secs * 1e6)
			break;
	}
	f = fopen(argv[2], "w");
	if (!f)
		return perror(argv[2]), 1;
	for (size_t i = 0; i < k; i++) {
		fprintf(f, "%u %lld", r[i].seq, (long long)r[i].us);
		for (int p = 0; p < n; p++)
			fprintf(f, " %u", r[i].fb[p]);
		fputc('\n', f);
	}
	return fclose(f) ? 1 : 0;
}
