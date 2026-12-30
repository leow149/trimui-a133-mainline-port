P=/sys/devices/system/cpu/cpufreq/policy0; C=/sys/fs/cgroup/uctest; systemctl stop essway; sleep 3; grep -q cpu /sys/fs/cgroup/cgroup.subtree_control || echo +cpu > /sys/fs/cgroup/cgroup.subtree_control; mkdir -p $C
trap 'rmdir $C; echo ondemand > $P/scaling_governor; echo 2088000 > $P/scaling_max_freq; systemctl start essway' EXIT
echo max > $C/cpu.uclamp.min; echo schedutil > $P/scaling_governor
for m in 2088000 1800000; do echo $m > $P/scaling_max_freq; echo "limit $m"; (sh -c "echo \$\$ > $C/cgroup.procs; exec /tmp/tl") | head -6; done
