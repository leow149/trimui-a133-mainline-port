#!/bin/sh
# stall.sh OUT DELAY: samples with time stamps for 9 s, per thread and 100 ms, DELAY s after the emulator started
for i in $(seq 250); do P=$(pidof ppsspp retroarch drastic) && break; sleep 1; done; sleep $2
perf record -q -g -F 799 -p ${P%% *} -o /tmp/drv/s.data -- sleep 9 >/dev/null 2>&1
perf script -i /tmp/drv/s.data -F comm,tid,time,ip,sym,dso 2>/dev/null > $1; rm -f /tmp/drv/s.data; echo done >> $1.ok
