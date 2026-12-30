G=/sys/devices/system/cpu/cpufreq; P=$G/policy0; pgrep retroarch && exit 1; systemctl stop essway; sleep 2; old=$(cat $G/ondemand/sampling_rate)
trap 'echo ondemand > $P/scaling_governor; echo $old > $G/ondemand/sampling_rate; systemctl start essway' EXIT
zcat /proc/config.gz | grep -E '^CONFIG_HZ=|UCLAMP|CPU_FREQ_GOV.*=|CPU_IDLE=|PREEMPT_DYNAMIC'; ls $G/ondemand; ls /sys/devices/system/cpu/cpu0/cpuidle 2>/dev/null
b(){ echo "== $1"; t0=$(awk '{print $1}' $P/stats/total_trans); /tmp/burst3 224138; echo "changes $(( $(cat $P/stats/total_trans)-t0 ))"; }
b "ondemand $old"; for r in 3000 1000; do echo $r > $G/ondemand/sampling_rate; b "ondemand $(cat $G/ondemand/sampling_rate)"; done
echo performance > $P/scaling_governor; b performance
