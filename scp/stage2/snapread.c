/* prints what mode 512 recorded (see snap() in main.c) as "address value" */
#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/mman.h>
typedef uint32_t u32;
int main(void)
{
	static const struct { u32 a, n; } r[] = { { 0x03000000, 0x200 }, { 0x03001000, 0xd00 }, { 0x0300a000, 0x100 },
		{ 0x0300b000, 0x400 }, { 0x07010000, 0x400 }, { 0x07022000, 0x200 }, { 0x04020000, 0x100 }, { 0x04021000, 0x100 },
		{ 0x04022000, 0x100 }, { 0x05000400, 0x20 }, { 0x05096000, 0x340 }, { 0x05100400, 0x40 }, { 0x05101800, 0x20 },
		{ 0x05200800, 0x20 }, { 0x06504000, 0x100 }, { 0x06505000, 0x120 }, { 0x06511000, 0x200 }, { 0, 0 } };
	int fd = open("/dev/mem", O_RDONLY | O_SYNC);
	volatile u32 *s = mmap(0, 0x14000, PROT_READ, MAP_SHARED, fd, 0x100000);
	unsigned k = 0xc000 / 4;

	if ((void *)s == MAP_FAILED)
		return 1;
	for (int i = 0; r[i].n; i++)
		for (u32 j = 0; j < r[i].n; j += 4)
			printf("%08x %08x\n", r[i].a + j, s[k++]);
	return s[k] != 0x51a951a9;
}
