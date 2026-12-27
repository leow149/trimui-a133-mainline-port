/* uf SECS: count frames and TCON0 underflows (GINT0 bit 9, cleared by writing 0, ones are ignored) */
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
int main(int c, char **v)
{
	int fd = open("/dev/mem", O_RDWR | O_SYNC), n = 0, k = 0;
	volatile unsigned *p = mmap(0, 0x1000, 3, MAP_SHARED, fd, 0x06511000);
	time_t e = time(0) + atoi(v[1]);
	while (time(0) < e) { unsigned g = p[1]; if (g & 0x200) { n++; p[1] = (g | 0xffff) & ~0x200u; } k++; usleep(4000); }
	printf("underflows %d in %s s (%d polls) gint0 %x\n", n, v[1], k, p[1]);
}
