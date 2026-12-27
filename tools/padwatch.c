/* padwatch SECS OUT: log changes of the speaker amplifier pin (PH6) and codec registers, ~1 ms resolution, CLOCK_BOOTTIME */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
static double t(void) { struct timespec s; clock_gettime(CLOCK_BOOTTIME, &s); return s.tv_sec + s.tv_nsec / 1e9; }
int main(int c, char **v)
{
	static const unsigned r[] = { 0x000, 0x010, 0x024, 0x028, 0x310, 0x318, 0x31c, 0x324, 0x340 };
	int fd = open("/dev/mem", O_RDONLY | O_SYNC); FILE *o = fopen(v[2], "w");
	volatile unsigned *p = mmap(0, 0x1000, 1, MAP_SHARED, fd, 0x0300b000), *a = mmap(0, 0x1000, 1, MAP_SHARED, fd, 0x05096000), *k = mmap(0, 0x1000, 1, MAP_SHARED, fd, 0x03001000);
	unsigned old[12]; int first = 1; double e = t() + atof(v[1]);
	while (t() < e) {
		unsigned n[12]; int i;
		n[0] = p[0x10c / 4] >> 6 & 1;
		n[1] = k[0xa50 / 4]; n[2] = k[0xa5c / 4];
		for (i = 0; i < 9; i++) n[3 + i] = a[r[i] / 4];
		for (i = 0; i < 12; i++) if (first || n[i] != old[i]) {
			if (i == 0) fprintf(o, "%.3f AMP %s\n", t(), n[0] ? "ON" : "off");
			else if (i < 3) fprintf(o, "%.3f ccu %03x %08x\n", t(), i == 1 ? 0xa50 : 0xa5c, n[i]);
			else fprintf(o, "%.3f codec %03x %08x -> %08x\n", t(), r[i - 3], first ? 0 : old[i], n[i]);
			fflush(o); old[i] = n[i];
		}
		first = 0; usleep(1000);
	}
}
