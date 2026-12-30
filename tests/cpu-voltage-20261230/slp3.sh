# sleep from full load with the boost, the slider changes while asleep on every second round
P=/sys/devices/system/cpu/cpufreq/policy0; W=/sys/class/rtc/rtc0/wakealarm; echo schedutil > $P/scaling_governor
st(){ evtest --query /dev/input/event4 EV_SW SW_TABLET_MODE; echo "$(date +%T) $1 slider=$? gov=$(cat $P/scaling_governor) max=$(cat $P/scaling_max_freq) clamp=$(cat /proc/sys/kernel/sched_util_clamp_min) sleeps=$(cat /sys/power/suspend_stats/success)/$(cat /sys/power/suspend_stats/fail)"; }
python3 /tmp/swev.py 1; sleep 2; st start
for i in 1 2 3 4 5 6; do uclampset -m 1024 /tmp/bt2 25 4 > /tmp/bs & sleep 2; s0=$(cat /sys/power/suspend_stats/success); echo 0 > $W; echo +12 > $W; systemctl suspend; n=0; while [ "$(cat /sys/power/suspend_stats/success)" = "$s0" ] && [ $n -lt 60 ]; do sleep 1; n=$((n+1)); done; wait; sleep 2; st "cycle $i: $(tail -1 /tmp/bs | cut -c1-70)"; sleep 4; done; echo SLEND
