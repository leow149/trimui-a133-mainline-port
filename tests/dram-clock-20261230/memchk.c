// memchk MB SECS: 4 threads write changing patterns to their part of the memory, then read them back; counts wrong words
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>
static size_t n; static double end; static long bits[4][32], bad[4], rounds[4]; static uint64_t *m;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static inline uint64_t pat(uint64_t i, uint64_t r) { switch (r % 5) { case 0: return i * 0x9E3779B97F4A7C15ull + r; case 1: return i & 1 ? ~0ull : 0; case 2: return i & 1 ? 0xAAAAAAAAAAAAAAAAull : 0x5555555555555555ull; case 3: return 1ull << (i + r) % 64; default: return ~(i * 0xD1B54A32D192ED03ull) ^ r; } }
static void *w(void *a) { long t = (long)a; uint64_t *p = m + n * t; for (uint64_t r = t; now() < end; r++, rounds[t]++) { for (size_t i = 0; i < n; i++) p[i] = pat(i, r); for (size_t i = 0; i < n; i++) if (p[i] != pat(i, r)) if (bits[t][__builtin_ctzll(p[i] ^ pat(i, r)) & 31]++, bad[t]++ < 1) printf("WRONG thread %ld word %zu %016lx instead of %016lx\n", t, i, (long)p[i], (long)pat(i, r)); } return 0; }
int main(int c, char **v)
{
	size_t mb = atoi(v[1]); n = (mb << 20) / 32; m = malloc(mb << 20); end = now() + atof(v[2]); pthread_t h[4]; long b = 0, r = 0;
	if (!m) return 2; for (long i = 0; i < 4; i++) pthread_create(h + i, 0, w, (void *)i); for (int i = 0; i < 4; i++) { pthread_join(h[i], 0); b += bad[i]; r += rounds[i]; }
	for (int k = 0; k < 32; k++) { long s = bits[0][k] + bits[1][k] + bits[2][k] + bits[3][k]; if (s) printf("data line %d: %ld\n", k, s); }
	printf("memchk %zu MB: %ld wrong words, %ld passes over a quarter\n", mb, b, r); return b > 0;
}
