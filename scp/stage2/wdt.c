#include <stdio.h>
#include <stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include "fw.h"
int main(void){int f=open("/dev/mem",O_RDWR|O_SYNC);volatile uint32_t*s=mmap(0,0x14000,3,1,f,0x100000),*r=mmap(0,4096,3,1,f,0x7000000);r[0x100]=0;usleep(1000);for(unsigned i=0;i<sizeof prog/4;i++)s[0x1000+i]=prog[i];s[0x40]=(0x4000-0x100)>>2;for(int i=0x12000/4;i<0x12800/4;i++)s[i]=0;s[0x4800]=32;sync();r[0x100]=1;usleep(300000);for(int i=0x4840;s[i];i+=3)if((s[i]>>24)==0x7d)printf("%08x %08x\n",s[i],s[i+2]);for(int i=1;i<9;i++){sleep(1);printf("alive %d s\n",i);fflush(stdout);}return 0;}
