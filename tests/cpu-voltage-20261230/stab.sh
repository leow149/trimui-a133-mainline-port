P=/sys/devices/system/cpu/cpufreq/policy0; T=/sys/class/thermal/thermal_zone0/temp; B=/tmp/bt2
cool(){ echo 408000 > $P/scaling_setspeed; for i in $(seq 90); do [ $(cat $T) -lt 58000 ] && break; sleep 1; done; }
peak(){ cool; echo "== $1 kHz, $2 threads, start $(cat $T)"; echo $1 > $P/scaling_setspeed; $B $3 $2 > /tmp/o & s=$(cut -d. -f1 /proc/uptime); l=; while kill -0 $! 2>/dev/null; do f=$(cat $P/scaling_cur_freq); [ "$f" = "$l" ] || echo "$(( $(cut -d. -f1 /proc/uptime)-s ))s $f $(cat $T)"; l=$f; sleep .5; done | head -14; tail -1 /tmp/o; }
peak 2088000 1 45; peak 2088000 2 45; peak 2088000 4 60; peak 1992000 4 45
cool; echo "== switching"; $B 150 4 switch | tail -1; $B 100 2 switch | tail -1; echo "== burst"
echo userspace > $P/scaling_governor; cool; echo STABEND
