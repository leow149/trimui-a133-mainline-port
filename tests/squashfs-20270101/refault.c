// refault SECS THREADS FILE...: time to get one dropped 4 KiB page of a mapped file back, random pages, page cache of the file dropped each time
#define _GNU_SOURCE
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
static double end; static char **files; static int nfiles;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec / 1e9; }
struct job { int id, n; float *ms; };
static void *run(void *a)
{
	struct job *j = a; struct stat s; unsigned seed = 7 + j->id; volatile unsigned char sum = 0;
	int fd = open(files[j->id % nfiles], O_RDONLY); fstat(fd, &s); size_t pages = s.st_size / 4096;
	unsigned char *m = mmap(0, s.st_size, PROT_READ | PROT_EXEC, MAP_PRIVATE, fd, 0);
	while (now() < end && j->n < 100000) {
		madvise(m, s.st_size, MADV_DONTNEED); posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);
		size_t p = ((size_t)rand_r(&seed) * 7919u) % pages; double t = now(); sum += m[p * 4096]; j->ms[j->n++] = (now() - t) * 1e3;
	}
	return 0;
}
static int cmp(const void *a, const void *b) { float x = *(float *)a, y = *(float *)b; return x < y ? -1 : x > y; }
int main(int c, char **v)
{
	double secs = atof(v[1]); int t = atoi(v[2]), n = 0; files = v + 3; nfiles = c - 3; end = now() + secs;
	pthread_t th[16]; struct job j[16]; float *all = malloc(1600000 * 4);
	for (int i = 0; i < t; i++) { j[i] = (struct job){ i, 0, malloc(400000) }; pthread_create(&th[i], 0, run, &j[i]); }
	for (int i = 0; i < t; i++) { pthread_join(th[i], 0); for (int k = 0; k < j[i].n; k++) all[n++] = j[i].ms[k]; }
	qsort(all, n, 4, cmp);
	printf("%d threads: %6.0f pages/s, ms median %6.2f  95%% %6.2f  max %6.2f\n", t, n / secs, all[n / 2], all[n * 95 / 100], all[n - 1]);
}
