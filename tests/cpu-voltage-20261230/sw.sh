# sustained load at 1.8 GHz, then random speed changes under full load; the voltage follows the device tree
P=/sys/devices/system/cpu/cpufreq/policy0; T=/sys/class/thermal/thermal_zone0/temp; v(){ for r in /sys/class/regulator/regulator.*; do [ "$(cat $r/name)" = vdd-cpu ] && cat $r/microvolts; done; }
systemctl stop essway batteryplus powerstate smbd nmbd wsdd2 2>/dev/null; echo 0 > /sys/class/backlight/backlight/brightness; echo 0 > /sys/class/power_supply/axp20x-battery/constant_charge_current_max; echo u > /proc/sysrq-trigger; echo userspace > $P/scaling_governor
for f in $(cat $P/scaling_available_frequencies); do echo $f > $P/scaling_setspeed; sleep .1; echo "OPP $f $(v)"; done; echo 408000 > $P/scaling_setspeed
for i in $(seq 60); do [ $(cat $T) -lt 58000 ] && break; sleep 1; done; echo 1800000 > $P/scaling_setspeed; echo "BEGIN sustained 1800000 $(v) $(cat $T) -"; R=$(/tmp/bt 120 4 | tail -1); echo "FIN sustained 1800000 $(v) $(cat $T) $(v) $(cat $P/scaling_cur_freq) $R"
[ -n "$1" ] && for n in 4 2; do echo "BEGIN switch$n 0 0 $(cat $T) -"; R=$(/tmp/bt $1 $n switch | tail -1); echo "FIN switch$n 0 0 $(cat $T) 0 0 $R"; done
echo 1920000 > /sys/class/power_supply/axp20x-battery/constant_charge_current_max; echo ENDSW
