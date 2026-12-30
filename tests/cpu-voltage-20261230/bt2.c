/* boosttest SECS THREADS [switch]: result-checked load on all cores, clock set through cpufreq by the caller.
 * With "switch" the clock changes every 5..50 ms (userspace governor). Stops at the first error or at 104 C.
 * Feeds the watchdog when it can be opened, so that a hang resets the board. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <fcntl.h>
#include <sched.h>
#include <time.h>
#include <sys/ioctl.h>
#include <linux/watchdog.h>
#define NT 4
#define M 96
#define BUF (1<<15)
#define P "/sys/devices/system/cpu/cpufreq/policy0/"
static volatile int run=1; static volatile long iters[NT],errs[NT]; static uint64_t ref;
static uint64_t work(double *a,double *b,double *c,uint64_t *u){
	uint64_t h=0x9e3779b97f4a7c15ull; int i,j,k;
	for(i=0;i<M*M;i++){ a[i]=(i%17)*0.37+1; b[i]=(i%23)*0.21-2; c[i]=0; }
	for(i=0;i<M;i++) for(k=0;k<M;k++){ double t=a[i*M+k]; for(j=0;j<M;j++) c[i*M+j]+=t*b[k*M+j]; }
	for(i=0;i<M*M;i++){ uint64_t x; memcpy(&x,&c[i],8); h=(h^x)*0x100000001b3ull; h^=h>>29; }
	for(i=0;i<BUF;i++){ h^=h<<13; h^=h>>7; h^=h<<17; u[i]=h; }
	for(k=0;k<3;k++) for(i=0;i<BUF;i++){ uint64_t x=u[(u[i]>>20)&(BUF-1)]; h=(h+x)*0xff51afd7ed558ccdull; h^=h>>(x&31); if(h&1) h+=x/((h>>40)|1); }
	return h;
}
static void *thr(void *p){ long id=(long)p; cpu_set_t s; CPU_ZERO(&s); CPU_SET(id,&s); sched_setaffinity(0,sizeof s,&s);
	double *a=aligned_alloc(64,3*M*M*8+64); uint64_t *u=aligned_alloc(64,BUF*8);
	while(run){ if(work(a,a+M*M,a+2*M*M,u)!=ref) errs[id]++; iters[id]++; } return 0; }
static long rdl(const char *f){ long v=0; FILE *h=fopen(f,"r"); if(h){ if(fscanf(h,"%ld",&v)!=1) v=0; fclose(h);} return v; }
static double now(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }
int main(int ac,char **av){
	static const char *F[]={"408000","600000","816000","1008000","1200000","1416000","1608000","1800000","1992000","2088000"};
	int secs=atoi(av[1]),n=atoi(av[2]),sw=ac>3,wd=open("/dev/watchdog",O_WRONLY),i; setvbuf(stdout,0,_IOLBF,0);
	double *a=aligned_alloc(64,3*M*M*8+64); uint64_t *u=aligned_alloc(64,BUF*8); ref=work(a,a+M*M,a+2*M*M,u);
	if(ref!=REF){ printf("reference differs: %#llx\n",(unsigned long long)ref); if(REF) return 1; }
	if(wd>=0){ i=16; ioctl(wd,WDIOC_SETTIMEOUT,&i); }
	pthread_t t[NT]; for(long k=0;k<n;k++) pthread_create(&t[k],0,thr,(void*)k);
	double t0=now(),nx=t0+5; long last=0,tm=0,sn=0; int why=0; unsigned rs=1;
	while(now()-t0<secs){ if(sw){ int fd=open(P "scaling_setspeed",O_WRONLY); const char *f=F[(rand_r(&rs)&1)?9:rand_r(&rs)%10]; if(write(fd,f,strlen(f))>0) sn++; close(fd); usleep(5000+rand_r(&rs)%45000); } else usleep(200000);
		long c=rdl("/sys/class/thermal/thermal_zone0/temp"),it=0,e=0; if(c>tm) tm=c; for(i=0;i<n;i++){ it+=iters[i]; e+=errs[i]; } if(wd>=0) ioctl(wd,WDIOC_KEEPALIVE,0);
		if(now()>nx){ printf("%4.0fs %ld kHz %ld mC %.1f it/s err %ld\n",now()-t0,rdl(P "scaling_cur_freq"),c,(it-last)/5.0,e); last=it; nx+=5; }
		if(e){ why=1; break; } if(c>=104000){ why=2; break; } }
	double el=now()-t0; run=0; long it=0,e=0; for(i=0;i<n;i++){ pthread_join(t[i],0); it+=iters[i]; e+=errs[i]; }
	printf("RESULT %s %.0fs %d threads %.1f it/s errors %ld max %ld mC switches %ld\n",why==1?"CALC ERRORS":why==2?"TOO HOT":"ok",el,n,it/el,e,tm,sn);
	if(wd>=0){ if(write(wd,"V",1)<0) perror("wd"); close(wd); } return why; }
