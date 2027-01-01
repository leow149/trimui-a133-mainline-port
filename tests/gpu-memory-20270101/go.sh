umount /tmp/frt37 2>/dev/null; rm -f /tmp/c1.png; systemctl stop essway; systemctl reset-failed brotest 2>/dev/null
systemd-run -q --collect --unit=brotest -p RuntimeMaxSec=300 -p TimeoutStopSec=5 -p MemoryMax=680M -p MemorySwapMax=300M -p KillMode=control-group /bin/bash /tmp/t6.sh $1
for i in $(seq 1 ${2:-9}); do sleep 5; P=$(pidof frt_3.7) || { echo gone; break; }; C=/sys/fs/cgroup/system.slice/brotest.service
echo "$((i*5))s cg $(($(cat $C/memory.current)/1048576)) avail $(awk '/MemAvail/{print int($2/1024)}' /proc/meminfo) cpu $(awk '{print ($14+$15)/100}' /proc/$P/stat) imgs $(grep -ac ^IMG /tmp/log5.txt) $(grep -av "^IMG\|store_string\|File must" /tmp/log5.txt | tail -n1 | cut -c1-80)"; done
