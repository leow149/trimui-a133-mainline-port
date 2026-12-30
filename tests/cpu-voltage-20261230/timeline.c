/* timeline: speed of small chunks after 300 ms of rest */
#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
static double now(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1e3+t.tv_nsec*1e-6; }
static uint64_t h=1; static void w(long n){ while(n--){ h=h*0xff51afd7ed558ccdull+1; h^=h>>29; } __asm__ volatile(""::"r"(h)); }
int main(void){ static double T[3000]; for(int r=0;r<14;r++){ usleep(300000+r*370); double t0=now(); int n=0; while(n<3000){ w(5603); T[n]=now()-t0; if(T[n++]>14) break; }
  printf("run %2d:",r); double p=0; int l=-1; for(int i=0;i<n;i++){ int m=45.0/(T[i]-p); if(l<0||m>l*1.25||m<l*0.3){ printf(" %.2f:%d%s",p,m,m<l*0.3?"!":""); if(m>=l*0.3) l=m; } p=T[i]; } printf("\n"); } }
