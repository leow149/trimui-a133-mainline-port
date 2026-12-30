# dev.sh prep | step KHZ SECS UV... : on the handheld. Every voltage is announced before it is set.
P=/sys/devices/system/cpu/cpufreq; Q=$P/policy0; U=/sys/module/vtest/parameters/uv; T=/sys/class/thermal/thermal_zone0/temp
safe(){ [ $1 -gt 1800000 ] && echo 1250000 || echo 1187500; }
case $1 in
prep) systemctl stop essway batteryplus powerstate 2>/dev/null; insmod /tmp/vtest.ko || exit 1; echo 1 > $P/boost; echo userspace > $Q/scaling_governor
  echo 408000 > $Q/scaling_setspeed; echo 1008000 > $Q/scaling_setspeed
  sync; echo u > /proc/sysrq-trigger; sleep 1; grep mmcblk0p2 /proc/mounts | head -1 | cut -d' ' -f4; grep -c vtest: /dev/null; dmesg | grep vtest: | tail -14; cat $Q/scaling_boost_frequencies $U;;
step) mkdir /tmp/lock 2>/dev/null || { echo BUSY; exit 1; }; trap "echo \$(safe \$F) > $U; rmdir /tmp/lock" EXIT; trap "exit 1" HUP TERM INT PIPE; F=$2; S=$3; shift 3; echo $(safe $F) > $U || exit 1; echo $F > $Q/scaling_setspeed; sleep .2; echo "at $(cat $Q/scaling_cur_freq) kHz"
  [ -n "$COOL" ]; for V; do [ -n "$COOL" ] && { echo $(safe $F) > $U; echo 408000 > $Q/scaling_setspeed; for i in $(seq 60); do [ $(cat $T) -lt $COOL ] && break; sleep 1; done; echo $F > $Q/scaling_setspeed; }; echo "TRY $F $V"; sleep .15; echo $V > $U || { echo "SETFAIL"; continue; }; R=$(/tmp/bt $S 4 | tail -1); C=$(cat $Q/scaling_cur_freq); G=$(cat $U); L=$(cat /sys/class/thermal/cooling_device0/cur_state)
    echo "GOT $F $V read=$G cur=$C lim=$L $R"; case "$R" in *"RESULT ok"*) ;; *) echo $(safe $F) > $U; echo "END $F $V"; break;; esac; done; echo $(safe $F) > $U;;
esac
