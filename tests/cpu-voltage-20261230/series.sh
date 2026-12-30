# series.sh ROUNDS: slider left (ondemand, no boost) against right (schedutil, game clamped to max, boost), alternating
export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; K=../../tools/perfkit/perfkit; B=/sys/devices/system/cpu/cpufreq
idle(){ for i in $(seq 60); do ssh $H 'systemctl is-active perfkit' | grep -qx active || break; sleep 5; done; sleep 4; }
one(){ # side game
  idle; if [ $1 = right ]; then ssh $H "echo 2088000 > $B/policy0/scaling_max_freq"; (ssh $H "sh /tmp/clampw.sh 45; cat $B/policy0/scaling_max_freq $B/policy0/scaling_governor" | sed "s/^/  $1 $2: /" &); g=schedutil; else ssh $H "echo 1800000 > $B/policy0/scaling_max_freq"; g=ondemand; fi
  timeout 500 $K run -l s$1 -n 1 -g $g $2 | sed "s/^/$1: /"; }
for r in $(seq $1); do for g in nfs conker; do [ $((r%2)) = 1 ] && o="left right" || o="right left"; for s in $o; do one $s $g; done; done; done
ssh $H "echo 1800000 > $B/policy0/scaling_max_freq"; echo SEND
