# fin1.sh GAME LABEL right|toggle: one run with the real slider code; exit 1 on any problem
set -u; game=$1; label=$2; mode=$3; export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; P=/sys/devices/system/cpu/cpufreq/policy0; out=fin_$label.txt; mon=mon_$label.txt; : > $out; : > $mon
ssh -o ConnectTimeout=5 $H "systemctl is-active perfkit" | grep -qx active && { echo "a run is active"; exit 1; }
ssh $H "python3 /tmp/swev.py 0; python3 /tmp/swev.py 1; sleep 1.5; cat $P/scaling_max_freq" | grep -qx 2088000 || { echo "slider has no effect"; exit 1; }
timeout 420 ../../tools/perfkit/perfkit run -l $label -n 1 -g schedutil $game > $out 2>&1 & pk=$!
miss=0; v=1; n=0; while kill -0 $pk 2>/dev/null; do n=$((n+1)); t=:; [ $mode = toggle ] && [ $((n%2)) = 0 ] && { v=$((1-v)); t="python3 /tmp/swev.py $v; sleep .7"; }
  r=$(timeout 10 ssh -o ConnectTimeout=5 $H "$t; echo \$(cut -d. -f1 /proc/uptime) want $v \$(cat $P/scaling_cur_freq $P/scaling_governor $P/scaling_max_freq /proc/sys/kernel/sched_util_clamp_min /sys/class/thermal/thermal_zone0/temp) \$(for p in \$(pgrep 'ppsspp|retroarch' | head -1); do uclampset -p \$p | grep -oE '[0-9]+.*' | tail -1; done); dmesg | grep -cE 'rcu: INFO|Oops|BUG:'" 2>/dev/null | tr '\n' ' ')
  if [ -z "$r" ]; then miss=$((miss+1)); echo "$(date +%T) no answer" >> $mon; [ $miss -ge 4 ] && { echo "NOT RESPONDING since about $(date +%T)"; kill $pk; exit 1; }; else miss=0; echo "$(date +%T) $r" >> $mon; case "$r" in *" 0 ") ;; *) echo "KERNEL ERROR: $r"; kill $pk; exit 1;; esac; fi; sleep 4; done
cut -c1-300 $out; grep -q ' fps ' $out
