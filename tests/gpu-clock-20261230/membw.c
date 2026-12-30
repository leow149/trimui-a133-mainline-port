// membw: CPU memory rates (write, read, copy) with 1 and 4 threads, 32 MiB per thread, in MB/s
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <arm_neon.h>
#define N (32u << 20)
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static int mode; static pthread_barrier_t b; static volatile unsigned long sink;
static void *w(void *a) { char *s = a, *d = s + N; pthread_barrier_wait(&b); for (int r = 0; r < 6; r++) { if (mode == 0) memset(s, r, N); else if (mode == 2) memcpy(d, s, N); else { uint64x2_t x = vdupq_n_u64(0); for (char *p = s; p < s + N; p += 64) { __builtin_prefetch(p + 512); uint8x16x4_t q = vld1q_u8_x4((void *)p); x ^= vreinterpretq_u64_u8(q.val[0] ^ q.val[1] ^ q.val[2] ^ q.val[3]); } sink += vgetq_lane_u64(x, 0); } } pthread_barrier_wait(&b); return 0; }
int main(void)
{
	const char *n[] = { "cpu write", "cpu read", "cpu copy" }; char *m[4]; for (int i = 0; i < 4; i++) { m[i] = aligned_alloc(4096, 2 * N); memset(m[i], 1, 2 * N); }
	for (mode = 0; mode < 3; mode++) for (int t = 1; t < 5; t += 3) { pthread_t h[4]; pthread_barrier_init(&b, 0, t + 1); for (int i = 0; i < t; i++) pthread_create(h + i, 0, w, m[i]); pthread_barrier_wait(&b); double a = now(); pthread_barrier_wait(&b); a = now() - a; for (int i = 0; i < t; i++) pthread_join(h[i], 0); char l[30]; sprintf(l, "%s, %d thr", n[mode], t); printf("%-22s %9.2f MB/s     (counted once)\n", l, 6. * t * N / a / 1e6); }
}
