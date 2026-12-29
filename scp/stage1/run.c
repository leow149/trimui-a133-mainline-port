/* run MODE HOLD_US: load the AR100 program into SRAM A2, run it, check the DRAM contents. Volatile, needs root. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/watchdog.h>
#include "stage1.h"
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static volatile uint32_t*map(int f,unsigned long a,int n){void*p=mmap(0,n,3,MAP_SHARED,f,a);if(p==MAP_FAILED){perror("mmap");exit(1);}return p;}
#define SZ (128u<<20)
int main(int c,char**v)
{
	int mode=atoi(v[1]),us=atoi(v[2]),f=open("/dev/mem",O_RDWR|O_SYNC),wd,to=10,bad=0;
	volatile uint32_t*s=map(f,0x100000,0x14000),*r=map(f,0x7000000,0x1000);
	uint32_t*b=mmap(0,SZ,3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_POPULATE,-1,0),x=0x12345678;double t,l,gap=0,t0;
	if(b==MAP_FAILED){perror("buf");return 1;}
	for(unsigned i=0;i<SZ/4;i++){x^=x<<13;x^=x>>17;x^=x<<5;b[i]=x;}
	r[0x100]=0;usleep(1000);			/* AR100 in reset */
	for(unsigned i=0;i<sizeof prog/4;i++)s[0x4000/4+i]=prog[i];
	for(unsigned i=0;i<sizeof prog/4;i++)if(s[0x4000/4+i]!=prog[i])bad++;
	s[0x100/4]=((0x4000-0x100)>>2);		/* l.j 0x4000; the delay slot reads as l.nop */
	printf("load bad %d vector %08x %08x\n",bad,s[0x100/4],s[0x104/4]);if(bad||s[0x100/4]!=0xfc0)return 1;
	for(int i=0;i<128;i++)s[0x5000/4+i]=0;
	s[0x4f00/4]=mode;s[0x4f04/4]=us*24;s[0x4f08/4]=0;
	sync();wd=open("/dev/watchdog0",O_WRONLY);if(wd<0){perror("watchdog");return 1;}ioctl(wd,WDIOC_SETTIMEOUT,&to);
	fflush(stdout);t0=l=now();r[0x100]=1;
	do{b[(x++*4099u)%(SZ/4)]^=0;t=now();if(t-l>gap)gap=t-l;l=t;}while(t-t0<us/1000.+60);
	r[0x100]=0;
	bad=0;x=0x12345678;for(unsigned i=0;i<SZ/4;i++){x^=x<<13;x^=x>>17;x^=x<<5;if(b[i]!=x)bad++;}
	if(write(wd,"V",1)!=1)perror("V");close(wd);
	printf("mode %d hold %d us: done %08x, longest stall %.2f ms, DRAM words wrong %d\n",mode,us,s[0x4f08/4],gap,bad);
	uint32_t p=0;for(int i=0;s[0x5004/4+i];i+=3){uint32_t k=s[0x5008/4+i];printf("  %02x +%.1f us %08x\n",s[0x5004/4+i],p?(k-p)/24.:0.,s[0x500c/4+i]);p=k;}
	return bad!=0;
}
