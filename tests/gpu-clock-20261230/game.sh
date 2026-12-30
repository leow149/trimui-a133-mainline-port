# game.sh MHZ UV GAME...: one monitored run per game at a fixed GPU clock; stops at the first problem
set -u; f=$1; v=$2; shift 2; export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; P=/sys/module/gvtest/parameters
ssh $H "systemctl is-active perfkit" | grep -qx active && { echo "a run is active"; exit 1; }
ssh $H "systemctl stop essway; sleep 2; [ $v -gt \$(cat $P/uv) ] && echo $v > $P/uv; echo ${f}000000 > $P/hz && echo $v > $P/uv; systemctl start essway; cat $P/hz $P/uv" | tr '\n' ' ' | grep -q "^${f}000000 $v " || { echo "clock not set"; exit 1; }
for g in "$@"; do
  L=gpu$f; out=run_${g}_${f}_$(date +%H%M%S).txt; mon=${out/run_/mon_}
  timeout 420 ../../tools/perfkit/perfkit run -l $L -n 1 -g schedutil $g > $out 2>&1 & pk=$!
  miss=0; r0=$(ssh $H 'dmesg | grep -c "Reset reason"'); while kill -0 $pk 2>/dev/null; do
    r=$(timeout 8 ssh -o ConnectTimeout=5 $H "echo \$(cat $P/hz $P/uv /sys/class/thermal/thermal_zone0/temp /sys/class/thermal/thermal_zone1/temp /sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq) \$(dmesg | grep -c 'Reset reason') \$(dmesg | grep -cE 'rcu: INFO|Oops|BUG:')" 2>/dev/null)
    if [ -z "$r" ]; then miss=$((miss+1)); [ $miss -ge 4 ] && { echo "NOT RESPONDING since about $(date +%T)"; kill $pk; exit 1; }; else miss=0; echo "$(date +%T) $r" >> $mon; case "$r" in *" 0") ;; *) echo "KERNEL ERROR: $r"; kill $pk; exit 1;; esac; fi; sleep 5; done
  grep -h ' fps ' $out | cut -c1-260 || { tail -5 $out; exit 1; }
  awk -v r0=$r0 -v f=$f '{h[$2]++; if($4>a)a=$4; if($5>b)b=$5; r=$7} END{printf "   %s: clock", f; for(i in h) printf " %s x%d", i, h[i]; printf ", hottest CPU %d GPU %d C, GPU hangs %d\n", a/1000, b/1000, r-r0}' $mon
done
