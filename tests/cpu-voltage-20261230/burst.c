/* burst: how long does a fixed amount of work take after 300 ms of rest? Work is given in ms at 1.8 GHz. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
static double now(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec*1e3+t.tv_nsec*1e-6; }
static uint64_t h=1; static void w(long n){ while(n--){ h=h*0xff51afd7ed558ccdull+1; h^=h>>29; } __asm__ volatile(""::"r"(h)); }
static int cmp(const void*a,const void*b){ double x=*(double*)a-*(double*)b; return (x>0)-(x<0); }
int main(int c,char**v){ static const int D[]={5,20,100,500,2000}; long u=atol(v[1]);
	if(!u){ double b=1e9; for(int i=0;i<8;i++){ double t=now(); w(20000000); t=now()-t; if(t<b) b=t; } printf("%ld\n",(long)(20000000/b)); return 0; }
	for(int d=0;d<5;d++){ int n=D[d]>=500?6:25; double r[25],q[25]; for(int i=0;i<n;i++){ usleep(300000); double t0=now(),f=0; long k=(long)D[d]*5;
		for(long j=0;j<k;j++){ double a=now(); w(u/5); a=now()-a; if(!f&&a<0.215) f=now()-t0; } r[i]=now()-t0; q[i]=f?f:999; }
		qsort(r,n,8,cmp); qsort(q,n,8,cmp); printf("work %d ms: median %.1f worst %.1f | 1.7+ GHz after %.1f\n",D[d],r[n/2],r[n-1],q[n/2]); } return 0; }
