/* run MODE HOLD_MS [WAKE_S]: start the AR100 program, suspend (s2idle, RTC wakeup after WAKE_S, default 9), then check 128 MB of DRAM. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/watchdog.h>
#include "fw.h"
#define SZ (128u<<20)
#define NEXT(x) (x^=x<<13,x^=x>>17,x^=x<<5)
static int put(const char*p,const char*s){int f=open(p,O_WRONLY);int r=write(f,s,strlen(s));if(r<0)perror(p);close(f);return r;}
int main(int c,char**v)
{
	int mode=atoi(v[1]),ms=atoi(v[2]),f=open("/dev/mem",O_RDWR|O_SYNC),wd,to=16,bad=0;
	volatile uint32_t*s=mmap(0,0x14000,3,MAP_SHARED,f,0x100000),*r=mmap(0,0x21000,3,MAP_SHARED,f,0x7000000);
	uint32_t*b=mmap(0,SZ,3,MAP_PRIVATE|MAP_ANONYMOUS|MAP_POPULATE,-1,0),x=0x12345678;
	if((void*)s==MAP_FAILED||(void*)r==MAP_FAILED||b==MAP_FAILED){perror("mmap");return 1;}
	mlockall(MCL_CURRENT);
	for(unsigned i=0;i<SZ/4;i++)b[i]=NEXT(x);
	r[0x100]=0;usleep(1000);
	for(unsigned i=0;i<sizeof prog/4;i++)s[0x1000+i]=prog[i];
	for(unsigned i=0;i<sizeof prog/4;i++)bad+=s[0x1000+i]!=prog[i];
	s[0x40]=(0x4000-0x100)>>2;
	if(bad||s[0x40]!=0xfc0){printf("load failed\n");return 1;}
	for(int i=0x12000/4;i<0x12800/4;i++)s[i]=0;
	s[0x4800]=mode;s[0x4801]=ms*24000;
	put("/sys/class/rtc/rtc0/wakealarm","0");{char w[9];snprintf(w,9,"+%s",c>3?v[3]:"9");put("/sys/class/rtc/rtc0/wakealarm",w);}
	sync();wd=open("/dev/watchdog0",O_WRONLY);ioctl(wd,WDIOC_SETTIMEOUT,&to);
	r[0x100]=1;
	/* the USB controller refuses now and then, shortly after boot */
	int sys=atoi(v[1])&128;	/* with our TF-A, after a restart with the mark in RTC 0x0700011c */
	if(sys)put("/sys/power/mem_sleep","deep");
	for(int i=0;i<4&&put("/sys/power/state",sys?"mem":"freeze")<0;i++)usleep(700000);
	ioctl(wd,WDIOC_KEEPALIVE,0);
	if(sys)r[0x20418/4]=0x16aa0000;	/* watchdog off */
	if(sys)put("/sys/power/mem_sleep","s2idle");
	for(int i=0;i<120&&s[0x4802]!=0x600d600d;i++)usleep(100000);
	r[0x100]=0;
	bad=0;x=0x12345678;for(unsigned i=0;i<SZ/4;i++)bad+=b[i]!=NEXT(x);
	if(write(wd,"V",1)!=1)perror("V");close(wd);
	printf("mode %d hold %d ms: done %08x, DRAM words wrong %d\n",mode,ms,s[0x4802],bad);
	uint32_t p=s[0x4841];for(int i=0x4840;i<0x4840+0x180&&(s[i]||s[i+1]);i+=3){printf("%08x %10.1f ms %08x\n",s[i],(s[i+1]-p)/24000.,s[i+2]);}
	return bad!=0;
}
