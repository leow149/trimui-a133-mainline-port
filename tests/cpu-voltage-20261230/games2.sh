export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; K=../../tools/perfkit/perfkit; M=/sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq
for i in $(seq 400); do pgrep -f 'sh games[.]sh' >/dev/null || break; sleep 5; done
for r in 1 2; do for c in "1800000 b18" "2088000 b21"; do set -- $c; ssh $H "echo $1 > $M"; timeout 600 $K run -l $2 -n 1 -g ondemand mph | sed "s/^/$2 /"; done; done; ssh $H "echo 2088000 > $M"
