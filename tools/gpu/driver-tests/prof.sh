#!/bin/sh
# prof.sh OUT DELAY: whole-system CPU profile of 8 s, DELAY s after the emulator started
for i in $(seq 250); do P=$(pidof ppsspp retroarch drastic) && break; sleep 1; done; sleep $2
c() { cat /sys/devices/system/cpu/cpu0/cpufreq/stats/time_in_state | tr '\n' ' '; echo; }
c > $1; perf record -q -a -F 799 -o /tmp/drv/p.data -- sleep 8 >/dev/null 2>&1; c >> $1
for s in comm,dso comm,dso,sym; do echo "== $s" >> $1; perf report -i /tmp/drv/p.data --sort $s --stdio 2>/dev/null | grep -v "^#" | grep -v "^$" | head -45 >> $1; done; rm -f /tmp/drv/p.data
