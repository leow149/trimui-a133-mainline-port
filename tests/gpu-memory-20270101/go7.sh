umount /tmp/frt37 2>/dev/null; systemctl stop essway; systemctl reset-failed brotest 2>/dev/null; L=/tmp/gm/log5.txt; rm -f $L
systemd-run -q --collect --unit=brotest -p RuntimeMaxSec=100 -p TimeoutStopSec=5 -p MemoryMax=680M -p MemorySwapMax=300M -p KillMode=control-group /bin/bash /tmp/gm/t7.sh $1
C=/sys/fs/cgroup/system.slice/brotest.service
for i in $(seq 1 18); do sleep 3; P=$(pidof frt_3.7) || { echo gone; break; }
echo "$((i*3))s cg $(($(cat $C/memory.current)/1048576)) swap $(($(cat $C/memory.swap.current)/1048576)) $(awk '/^(anon|file|shmem|kernel) /{printf "%s %d ",$1,$2/1048576}' $C/memory.stat) | $(awk '/RssAnon|RssFile|RssShmem|VmSwap/{printf "%s%d ",$1,$2/1024}' /proc/$P/status)| $(grep -a ^MEM $L | tail -1) imgs $(grep -ac ^IMG $L)"; done
export XDG_RUNTIME_DIR=/var/run/0-runtime-dir WAYLAND_DISPLAY=wayland-1 DBUS_SESSION_BUS_ADDRESS=unix:path=/var/run/0-runtime-dir/bus; rm -f /tmp/gm/c.png; (. /etc/profile; timeout 12 kwin-screenshot /tmp/gm/c.png) 2>&1 | tail -1; grep -a -i fps $L | tail -4
systemctl stop brotest 2>/dev/null; umount /tmp/frt37 2>/dev/null; systemctl start essway
grep -a ^ALLOC $L | sort | uniq -c | sort -k3 -rn | awk '{printf "%dx %.1f MB %s; ",$1,$3/1048576,$5} NR>22{exit}'; echo; grep -a ^ALLOC $L | awk '{n[$4]++;s[$4]+=$2} END{for(i in n)print "type",i,n[i],int(s[i]/1048576),"MB"}'; journalctl -u brotest -n 3 --no-pager | grep -i oom | cut -c1-120
