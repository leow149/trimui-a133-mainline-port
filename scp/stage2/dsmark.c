#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
/* dsmark: let TF-A (branch a133-2.16-suspend) offer system suspend after the next restart, once */
int main(void)
{
	int f = open("/dev/mem", O_RDWR | O_SYNC);
	volatile uint32_t *rtc = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, f, 0x07000000);

	if (rtc == MAP_FAILED) { perror("mmap"); return 1; }
	rtc[0x11c / 4] = 0x44534c50;
	printf("%08x\n", rtc[0x11c / 4]);
	return 0;
}
