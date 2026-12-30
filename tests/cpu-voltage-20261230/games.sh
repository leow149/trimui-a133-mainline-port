export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; K=../../tools/perfkit/perfkit
for i in $(seq 40); do ssh $H 'grep -q GOVEND /tmp/gov.out' && break; sleep 5; done; ssh $H 'cat /tmp/gov.out' > gov.txt; sleep 15
for r in 1 2; do for c in "1800000 ondemand b18" "2088000 ondemand b21" "2088000 schedutil b21s"; do set -- $c
 ssh $H "echo $1 > /sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq"
 timeout 900 $K run -l $3 -n 1 -g $2 conker nfs gt | sed "s/^/$3 $(ssh $H 'cat /sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq') /"; done; done
ssh $H 'echo 2088000 > /sys/devices/system/cpu/cpufreq/policy0/scaling_max_freq'
