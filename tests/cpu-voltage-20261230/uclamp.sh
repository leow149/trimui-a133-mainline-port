# response of schedutil with and without a minimum clamp for one cgroup; restores everything at the end
G=/sys/devices/system/cpu/cpufreq; P=$G/policy0; pgrep retroarch && exit 1; C=/sys/fs/cgroup/uctest; systemctl stop essway; sleep 4
trap 'echo $$ > /sys/fs/cgroup/cgroup.procs; rmdir $C; echo ondemand > $P/scaling_governor; systemctl start essway' EXIT
zcat /proc/config.gz | grep -E "^CONFIG_HZ=|UCLAMP_TASK"; grep -q cpu /sys/fs/cgroup/cgroup.subtree_control || echo +cpu > /sys/fs/cgroup/cgroup.subtree_control
mkdir -p $C; ls $C | grep uclamp
idle(){ a=$(awk '{s+=$1*$2; t+=$2} END{print s, t}' $P/stats/time_in_state); c=$(cat $P/stats/total_trans); sleep 6; b=$(awk '{s+=$1*$2; t+=$2} END{print s, t}' $P/stats/time_in_state); echo "at rest: mean $(echo $a $b | awk '{printf "%d MHz", ($3-$1)/($4-$2)/1000}'), $(( ($(cat $P/stats/total_trans)-c)/6 )) changes/s"; }
echo schedutil > $P/scaling_governor; sleep 1
for m in 0 60 max; do echo $m > $C/cpu.uclamp.min; echo "== schedutil, clamp $m"; (sh -c "echo \$\$ > $C/cgroup.procs; exec /tmp/burst3 224138"); idle; done
(sh -c "echo \$\$ > $C/cgroup.procs; exec /tmp/tl") | head -8
