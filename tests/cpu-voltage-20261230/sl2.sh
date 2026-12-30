P=/sys/devices/system/cpu/cpufreq; W=/sys/class/rtc/rtc0/wakealarm; st(){ evtest --query /dev/input/event4 EV_SW SW_TABLET_MODE; echo "$(date +%T) $1 slider=$? boost=$(cat $P/boost) max=$(cat $P/policy0/scaling_max_freq) sleeps=$(cat /sys/power/suspend_stats/success)/$(cat /sys/power/suspend_stats/fail)"; }
z(){ s0=$(cat /sys/power/suspend_stats/success); echo 0 > $W; echo +$1 > $W; systemctl suspend; n=0; while [ "$(cat /sys/power/suspend_stats/success)" = "$s0" ] && [ $n -lt 60 ]; do sleep 1; n=$((n+1)); done; sleep 2; }
sleep 60; st before; z 45; st after
for i in $(seq 120); do [ "$(cat $P/boost)" = 1 ] && break; sleep 1; done; st waited
for i in 1 2 3 4; do /tmp/bt2 25 4 > /tmp/bs & sleep 2; z 12; wait; st "cycle $i: $(tail -1 /tmp/bs | cut -c1-60)"; sleep 3; done; echo SLEND
