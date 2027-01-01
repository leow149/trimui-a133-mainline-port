// where PID LOG OUT: when the last "Project FPS" line in LOG is older than 4 s, note where the main thread is (pc, lr, 24 return addresses)
#define _GNU_SOURCE
#include <elf.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ptrace.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
struct regs { unsigned long long x[31], sp, pc, pstate; };
int main(int c, char **v)
{
	int pid = atoi(v[1]), n = 0; char p[64], b[4096]; FILE *o = fopen(v[3], "w"), *f;
	while (!kill(pid, 0) && n < 600) {
		struct stat s; struct regs r; struct iovec io = { &r, sizeof r }; int st;
		if (stat(v[2], &s) || time(0) - s.st_mtime < 4) { sleep(1); continue; }
		if (!n) {
			snprintf(p, 64, "/proc/%d/maps", pid); f = fopen(p, "r");
			while (f && fgets(b, sizeof b, f)) if (strstr(b, "r-xp")) fprintf(o, "MAP %s", b);
			if (f) fclose(f);
		}
		if (ptrace(PTRACE_SEIZE, pid, 0, 0)) break;
		ptrace(PTRACE_INTERRUPT, pid, 0, 0); waitpid(pid, &st, __WALL);
		ptrace(PTRACE_GETREGSET, pid, (void *)NT_PRSTATUS, &io);
		fprintf(o, "S %ld %llx %llx", (long)time(0), r.pc, r.x[30]);
		unsigned long long fp = r.x[29], q[2];
		for (int i = 0; i < 24 && fp; i++) {
			struct iovec l = { q, 16 }, m = { (void *)fp, 16 };
			if (process_vm_readv(pid, &l, 1, &m, 1, 0) != 16 || q[0] <= fp) break;
			fprintf(o, " %llx", q[1]); fp = q[0];
		}
		ptrace(PTRACE_DETACH, pid, 0, 0);
		fprintf(o, "\n"); fflush(o); n++; usleep(250000);
	}
}
