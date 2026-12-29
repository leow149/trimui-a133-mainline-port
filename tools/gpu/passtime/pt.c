#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <poll.h>
#include <pthread.h>
#include <sys/syscall.h>
#include <drm/drm.h>
#include <linux/sync_file.h>
#include "pvr_drm.h"
static int real(int fd, unsigned long r, void *a) { return syscall(SYS_ioctl, fd, r, a); }
struct ev { int fd; uint64_t sub; unsigned char type; unsigned hwrt, w, h, slen, bg; };
static struct ev q[1 << 16]; static volatile unsigned head, tail; static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static struct { unsigned h, w, he; } rt[256]; static unsigned nrt; static FILE *out, *dep;
static uint64_t now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
static void *drain(void *x)
{
	for (;;) {
		if (tail == head) { usleep(2000); continue; }
		struct ev e = q[tail & 0xffff]; struct pollfd p = { e.fd, POLLIN }; poll(&p, 1, 2000);
		struct sync_fence_info fi[4] = {}; struct sync_file_info i = { .num_fences = 4, .sync_fence_info = (uintptr_t)fi }; uint64_t ts = 0;
		if (!real(e.fd, SYNC_IOC_FILE_INFO, &i)) for (unsigned k = 0; k < i.num_fences; k++) if (fi[k].timestamp_ns > ts) ts = fi[k].timestamp_ns;
		fprintf(out, "%d %llu %llu %u %u %u %u\n", e.type, (unsigned long long)e.sub, (unsigned long long)ts, e.hwrt, e.w, e.h, e.slen);
		close(e.fd); __sync_synchronize(); tail++;
	}
	return 0;
}
static void init(void)
{
	char n[64]; snprintf(n, sizeof n, "/tmp/pt/%d.txt", getpid()); out = fopen(n, "w"); if (!out) return;
	snprintf(n, sizeof n, "/tmp/pt/%d.dep", getpid()); dep = fopen(n, "w");
	setvbuf(out, 0, _IOFBF, 1 << 16); pthread_t t; pthread_create(&t, 0, drain, 0);
}
int ioctl(int fd, unsigned long r, ...)
{
	va_list v; va_start(v, r); void *a = va_arg(v, void *); va_end(v);
	uint64_t t0 = now(); int ret = syscall(SYS_ioctl, fd, r, a);
	if (ret) return ret;
	if ((unsigned)r == (unsigned)DRM_IOCTL_PVR_CREATE_HWRT_DATASET) {
		struct drm_pvr_ioctl_create_hwrt_dataset_args *c = a;
		pthread_mutex_lock(&m); unsigned i; for (i = 0; i < nrt && rt[i].h != c->handle; i++); if (i < 256) { rt[i].h = c->handle; rt[i].w = c->width; rt[i].he = c->height; if (i == nrt) nrt++; } pthread_mutex_unlock(&m);
	} else if ((unsigned)r == (unsigned)DRM_IOCTL_PVR_SUBMIT_JOBS) {
		static pthread_once_t o = PTHREAD_ONCE_INIT; pthread_once(&o, init); if (!out) return ret;
		struct drm_pvr_ioctl_submit_jobs_args *s = a;
		for (unsigned j = 0; j < s->jobs.count; j++) {
			struct drm_pvr_job *b = (void *)(uintptr_t)(s->jobs.array + (uint64_t)j * s->jobs.stride);
			if (dep) { pthread_mutex_lock(&m); unsigned w=0,h=0; for (unsigned i = 0; i < nrt; i++) if (rt[i].h == b->hwrt.set_handle) { w = rt[i].w; h = rt[i].he; }
				fprintf(dep, "%llu %d %ux%u d%u", (unsigned long long)t0, b->type, w, h, b->hwrt.data_index);
				for (unsigned k = 0; k < b->sync_ops.count; k++) { struct drm_pvr_sync_op *y = (void *)(uintptr_t)(b->sync_ops.array + (uint64_t)k * b->sync_ops.stride); fprintf(dep, " %c%u:%llu", y->flags & DRM_PVR_SYNC_OP_FLAG_SIGNAL ? 'S' : 'W', y->handle, (unsigned long long)y->value); }
				fputc('\n', dep); pthread_mutex_unlock(&m); }
			for (unsigned k = 0; k < b->sync_ops.count; k++) {
				struct drm_pvr_sync_op *y = (void *)(uintptr_t)(b->sync_ops.array + (uint64_t)k * b->sync_ops.stride);
				if (!(y->flags & DRM_PVR_SYNC_OP_FLAG_SIGNAL)) continue;
				struct drm_syncobj_create c = {}; if (real(fd, DRM_IOCTL_SYNCOBJ_CREATE, &c)) break;
				struct drm_syncobj_transfer x = { .src_handle = y->handle, .dst_handle = c.handle, .src_point = y->value };
				struct drm_syncobj_handle g = { .handle = c.handle, .flags = DRM_SYNCOBJ_HANDLE_TO_FD_FLAGS_EXPORT_SYNC_FILE, .fd = -1 };
				if (!real(fd, DRM_IOCTL_SYNCOBJ_TRANSFER, &x) && !real(fd, DRM_IOCTL_SYNCOBJ_HANDLE_TO_FD, &g) && head - tail < 4096) {
					pthread_mutex_lock(&m); struct ev *e = &q[head & 0xffff]; *e = (struct ev){ g.fd, t0, b->type, b->hwrt.set_handle, 0, 0, b->cmd_stream_len, 0 };
					for (unsigned i = 0; i < nrt; i++) if (rt[i].h == e->hwrt) { e->w = rt[i].w; e->h = rt[i].he; }
					__sync_synchronize(); head++; pthread_mutex_unlock(&m);
				} else if (g.fd >= 0) close(g.fd);
				struct drm_syncobj_destroy z = { .handle = c.handle }; real(fd, DRM_IOCTL_SYNCOBJ_DESTROY, &z); break;
			}
		}
	}
	return ret;
}
