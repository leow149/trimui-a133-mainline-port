# right1.sh GAME LABEL: one run with 2088 MHz, schedutil and the game clamped to max; exit 1 on any problem
set -u; game=$1; label=$2; export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; P=/sys/devices/system/cpu/cpufreq/policy0; out=right_$label.txt; mon=mon_$label.txt; : > $out; : > $mon
ssh -o ConnectTimeout=5 $H "echo 2088000 > $P/scaling_max_freq; systemctl is-active perfkit" | grep -qx active && { echo "a run is active"; exit 1; }
timeout 420 ../../tools/perfkit/perfkit run -l $label -n 1 -g schedutil $game > $out 2>&1 & pk=$!
(sleep 3; ssh $H 'sh /tmp/clampw.sh 45' > clamp_$label.txt 2>&1) &
miss=0; while kill -0 $pk 2>/dev/null; do
  r=$(timeout 8 ssh -o ConnectTimeout=5 $H "echo \$(cut -d. -f1 /proc/uptime) \$(cat $P/scaling_cur_freq $P/scaling_governor $P/scaling_max_freq /sys/class/thermal/thermal_zone0/temp /sys/class/regulator/regulator.21/microvolts); dmesg | grep -cE 'rcu: INFO|Oops|BUG:'" 2>/dev/null | tr '\n' ' ')
  if [ -z "$r" ]; then miss=$((miss+1)); echo "$(date +%T) no answer" >> $mon; [ $miss -ge 4 ] && { echo "NOT RESPONDING since about $(date +%T)"; kill $pk; exit 1; }; else miss=0; echo "$(date +%T) $r" >> $mon; case "$r" in *" 0 ") ;; *) echo "KERNEL ERROR: $r"; kill $pk; exit 1;; esac; fi; sleep 4; done
cat clamp_$label.txt; cut -c1-300 $out; grep -q ' fps ' $out
