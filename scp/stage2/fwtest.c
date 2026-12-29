#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include "fw.h"
/* fwtest MODE SECS: run the firmware while Linux runs, print its log */
int main(int c,char**v){int m=c>1?atoi(v[1]):32,n=c>2?atoi(v[2]):8;int f=open("/dev/mem",O_RDWR|O_SYNC);volatile uint32_t*s=mmap(0,0x14000,3,1,f,0x100000),*r=mmap(0,4096,3,1,f,0x7000000);r[0x100]=0;usleep(1000);for(unsigned i=0;i<sizeof prog/4;i++)s[0x1000+i]=prog[i];s[0x40]=(0x4000-0x100)>>2;for(int i=0x12000/4;i<0x12800/4;i++)s[i]=0;s[0x4800]=m;sync();r[0x100]=1;for(int i=0x4840,k=0;k<n*10;k++,usleep(100000))for(;s[i]&&i<0x4a00;i+=3){printf("%08x %08x %08x\n",s[i],s[i+1],s[i+2]);fflush(stdout);}return 0;}
