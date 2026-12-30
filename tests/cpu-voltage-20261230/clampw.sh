S=/sys/fs/cgroup/games.slice; f(){ find $S -mindepth 1 -type d 2>/dev/null; }
for i in $(seq 150); do [ -n "$(f)" ] && [ -d /sys/fs/cgroup/system.slice/perfkit.service ] && break; sleep .2; done
for i in $(seq ${1:-60}); do echo +cpu > $S/cgroup.subtree_control; echo max > $S/cpu.uclamp.min; for d in $(f); do echo max > $d/cpu.uclamp.min; done; sleep 1; done 2>/dev/null
for d in $(f); do echo "clamp $(cat $d/cpu.uclamp.min) $(for p in $(cat $d/cgroup.procs); do cat /proc/$p/comm; done | sort -u | tr '\n' ' ')"; done
