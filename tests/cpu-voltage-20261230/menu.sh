G=/sys/devices/system/cpu/cpufreq/policy0; S=/sys/fs/cgroup/system.slice; U="$S/essway.service $S/kwin.service"
pgrep "retroarch|ppsspp" && exit 1
c(){ echo +cpu > /sys/fs/cgroup/cgroup.subtree_control; echo +cpu > $S/cgroup.subtree_control; echo $1 > $S/cpu.uclamp.min; for u in $U; do echo $1 > $u/cpu.uclamp.min; done; }
trap 'c 0; echo ondemand > $G/scaling_governor' EXIT
m(){ sleep 2; n=$(cat $G/stats/total_trans); a=$(awk '{s+=$1*$2; t+=$2} END{print s, t}' $G/stats/time_in_state); sleep 9; b=$(awk '{s+=$1*$2; t+=$2} END{print s, t}' $G/stats/time_in_state); echo "$1: mean $(echo $a $b | awk '{printf "%d", ($3-$1)/($4-$2)/1000}') MHz, $(( ($(cat $G/stats/total_trans)-n)/9 )) changes/s, $(cat $G/scaling_governor), clamp $(cat $S/essway.service/cpu.uclamp.min)"; }
for u in $U; do echo "$u: $(for p in $(cat $u/cgroup.procs); do cat /proc/$p/comm; done | sort -u | tr '\n' ' ')"; done
c 0; m ondemand; echo schedutil > $G/scaling_governor; m schedutil; c max; m "schedutil, menu marked"
