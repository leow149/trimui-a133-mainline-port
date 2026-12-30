# pow.sh MODE SECS F:V... : on the handheld. MODE load4, load1 or idle. Prints lines that the laptop stamps with its own clock.
P=/sys/devices/system/cpu/cpufreq/policy0; U=/sys/module/vtest/parameters/uv; T=/sys/class/thermal/thermal_zone0/temp; B=/sys/class/power_supply/axp20x-battery
mkdir /tmp/lock 2>/dev/null || { echo BUSY; exit 1; }; trap 'echo 1187500 > $U; echo 408000 > $P/scaling_setspeed; rmdir /tmp/lock' EXIT; trap 'exit 1' HUP TERM INT PIPE
M=$1; S=$2; shift 2
for X; do F=${X%:*}; V=${X#*:}; echo 1187500 > $U; [ $F -gt 1800000 ] && echo 1250000 > $U; echo 408000 > $P/scaling_setspeed
  for i in $(seq 40); do [ $(cat $T) -lt 58000 ] && break; sleep 1; done; echo $F > $P/scaling_setspeed; echo $V > $U; sleep .3
  echo "BEGIN $M $F $V $(cat $T) $(cat $B/status | tr ' ' _)"; case $M in idle) sleep $S; R="ok";; *) R=$(/tmp/bt $S ${M#load} | tail -1);; esac
  echo "FIN $M $F $V $(cat $T) $(cat $U) $(cat $P/scaling_cur_freq) $R"; done
