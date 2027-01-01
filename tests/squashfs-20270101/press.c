// press LOG SECS MB...: takes MB of memory away in steps, SECS each with 8 s pause, and reports the frames in LOG ("Project FPS: N" per second)
#define _GNU_SOURCE
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
static long val(const char *file, const char *key)
{
	static char b[8192]; int f = open(file, O_RDONLY), n = read(f, b, sizeof b - 1); close(f); b[n > 0 ? n : 0] = 0;
	char *p = strstr(b, key); return p ? atol(p + strlen(key)) : -1;
}
int main(int c, char **v)
{
	static char b[65536], out[8192]; int f = open("/proc/self/oom_score_adj", O_WRONLY), o = 0; if (write(f, "1000", 4) < 0) return 1; close(f);
	mlockall(MCL_CURRENT); f = open(v[1], O_RDONLY); lseek(f, 0, SEEK_END); double secs = atof(v[2]);
	o += sprintf(out, "%6s %6s %8s %8s %8s %7s\n", "MB", "fps", "gap s", "majflt/s", "avail MB", "time");
	for (int i = 3; i < c; i++) {
		size_t want = atol(v[i]) << 20, got = 0; char *m = want ? mmap(0, want, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0) : 0;
		unsigned seed = 1; double t0 = now(), last = t0, gap = 0, frames = 0; long mf = val("/proc/vmstat", "\npgmajfault "), low = 1 << 30;
		if (read(f, b, sizeof b) < 0) return 1;
		while (now() - t0 < secs) {
			for (int k = 0; k < 2 && got < want; k++, got += 1 << 20) { // 2 MB each 50 ms, random so that it stays what it is
				for (size_t q = 0; q < 1 << 20; q += 4) *(unsigned *)(m + got + q) = rand_r(&seed);
				mlock(m + got, 1 << 20);
			}
			int n = read(f, b, sizeof b - 1); double t = now();
			if (n > 0) { b[n] = 0; for (char *p = b; (p = strstr(p, "Project FPS: ")); p += 13) { frames += atof(p + 13); if (t - last > gap) gap = t - last; last = t; } }
			long a = val("/proc/meminfo", "MemAvailable:") / 1024; if (a < low) low = a;
			if (t - last > 15) break;
			usleep(50000);
		}
		double t = now(); if (t - last > gap) gap = t - last;
		o += sprintf(out + o, "%6s %6.1f %8.1f %8.0f %8ld %7.0f\n", v[i], frames / (t - t0), gap, (val("/proc/vmstat", "\npgmajfault ") - mf) / (t - t0), low, t - t0);
		if (want) munmap(m, want); sleep(8);
	}
	fputs(out, stdout);
}
