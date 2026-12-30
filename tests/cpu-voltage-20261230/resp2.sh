G=/sys/devices/system/cpu/cpufreq; P=$G/policy0; pgrep retroarch && exit 1; systemctl stop essway; sleep 6
trap 'echo ondemand > $P/scaling_governor; systemctl start essway' EXIT; zcat /proc/config.gz | grep "^CONFIG_HZ="
idle(){ a=$(awk '/^cpu /{print $2+$3+$4+$6+$7+$8, $5}' /proc/stat); c=$(cat $P/stats/total_trans); sleep 8; b=$(awk '/^cpu /{print $2+$3+$4+$6+$7+$8, $5}' /proc/stat); echo "at rest: busy $(echo $a $b | awk '{printf "%.2f %%", 100*($3-$1)/($3-$1+$4-$2)}'), $(( ($(cat $P/stats/total_trans)-c)/8 )) changes/s"; }
for g in ondemand schedutil; do echo $g > $P/scaling_governor; sleep 1; echo "== $g $(cat $G/$g/sampling_rate $G/$g/rate_limit_us 2>/dev/null)"; /tmp/burst3 224138; idle; done
