G=/sys/devices/system/cpu/cpufreq; P=$G/policy0; pgrep retroarch && exit 1; systemctl stop essway; sleep 2
wk(){ for p in /proc/[0-9]*; do read c < $p/comm 2>/dev/null; case $c in kworker/[0-3]:*H*) ;; kworker/[0-3]:*) renice -n $1 -p ${p#/proc/} >/dev/null 2>&1;; esac; done; }
trap 'wk 0; echo 95 > $G/ondemand/up_threshold; systemctl start essway' EXIT
b(){ echo "== $1"; /tmp/burst3 224138; }
wk -20; b "95 %, switching task first"; wk 0; echo 70 > $G/ondemand/up_threshold; b "70 %"; wk -20; b "70 %, switching task first"; echo 40 > $G/ondemand/up_threshold; b "40 %, switching task first"
cat /proc/sys/kernel/sched_base_slice_ns /sys/kernel/debug/sched/base_slice_ns 2>/dev/null
