// twiddle: how fast can the CPU reorder a picture into 8x8 / 16x16 blocks (RGBA8), with and without prefetch; block target stays in the cache, so this is the reading side
#include <arm_neon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
#define KEEP asm volatile("" :: "r"(o) : "memory")
static inline void t8(uint8_t *o, const uint8_t *r, long st) { static const uint8_t qx[] = { 0, 2, 8, 10 }, qy[] = { 0, 1, 4, 5 }; for (int y = 0; y < 4; y++, r += 2 * st) for (int i = 0; i < 2; i++) { uint32x4_t a = vreinterpretq_u32_u8(vld1q_u8(r + i * 16)), b = vreinterpretq_u32_u8(vld1q_u8(r + st + i * 16)); uint8_t *d = o + qy[y] * 16; vst1q_u8(d + qx[i * 2] * 16, vreinterpretq_u8_u32(vzip1q_u32(a, b))); vst1q_u8(d + qx[i * 2 + 1] * 16, vreinterpretq_u8_u32(vzip2q_u32(a, b))); } }
int main(void)
{
	uint8_t *p = aligned_alloc(4096, 2112 * 2112 * 4), *o = aligned_alloc(4096, 4096); memset(p, 1, 2112 * 2112 * 4); int z[] = { 512, 1000, 1024, 2000, 2048 };
	for (int s = 0; s < 5; s++) { int w = z[s] & ~15; long st = z[s] * 4; double mb = w * (double)w * 4 / 1048576; printf("%4d:", z[s]);
		for (int m = 0; m < 9; m++) { double best = 1e9; for (int k = 0; k < 5; k++) { double a = ms();
			if (m == 0) for (int y = 0; y < w; y++) for (int x = 0; x < w; x += 512) memcpy(o, p + y * st + x * 4, (w - x < 512 ? w - x : 512) * 4), ({ KEEP; });
			if (m == 1) for (int y = 0; y < w; y += 8) for (int x = 0; x < w; x += 8) { t8(o, p + y * st + x * 4, st); KEEP; }
			if (m >= 6) { static uint8_t buf[16384] __attribute__((aligned(64))); const int cw = 64 << (m - 6); for (int y = 0; y < w; y += 16) for (int cx = 0; cx < w; cx += cw) { int n = w - cx < cw ? w - cx : cw; for (int i = 0; i < 16; i++) memcpy(buf + i * cw * 4, p + (y + i) * st + cx * 4, n * 4); for (int x = 0; x < n; x += 16) { const uint8_t *r = buf + x * 4; long bs = cw * 4; t8(o, r, bs); t8(o + 512, r + 32, bs); t8(o + 256, r + 8 * bs, bs); t8(o + 768, r + 8 * bs + 32, bs); KEEP; } } }
			else if (m >= 2) { int ah = m == 2 ? 0 : 64 << (m - 3); for (int y = 0; y < w; y += 16) for (int x = 0; x < w; x += 16) { const uint8_t *r = p + y * st + x * 4; if (ah) for (int i = 0; i < 16; i++) __builtin_prefetch(r + i * st + ah, 0, 2); t8(o, r, st); t8(o + 512, r + 32, st); t8(o + 256, r + 8 * st, st); t8(o + 768, r + 8 * st + 32, st); KEEP; } }
			asm volatile("" ::: "memory"); double b = ms() - a; if (b < best) best = b; }
			printf(" %s %.0f", (const char *[]){ "copy", "8x8", "16x16", "+pf64", "+pf128", "+pf256", "strip64", "strip128", "strip256" }[m], mb / best * 1e3); } printf(" MB/s\n"); }
	return 0;
}
