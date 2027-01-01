#!/bin/bash
# record.sh LOG: one line per second while the game runs
sleep 2; L=$1; P=$(pidof frt_3.7) || exit
echo "time fps avail_mb swap_used_mb rss_mb game_swap_mb game_cpu_pct total_cpu_pct majfault_s temp_c mhz gfx_mb" > ${L}.csv
${D:-/storage/roms/ports/brotato}/where ${P} ${L}.txt ${L}.where &
c0=0; t0=0; i0=0; m0=0
while [ -d /proc/${P} ]; do
  read -r _ u n s id io irq sirq st _ < /proc/stat; T=$((u+n+s+id+io+irq+sirq+st)); I=$((id+io))
  S=($(sed 's/.*) //' /proc/${P}/stat 2>/dev/null)); [ ${#S[@]} -gt 15 ] || break; C=$((S[11]+S[12])); M=${S[9]}
  F=$(tail -n 40 ${L}.txt | awk '/^Project FPS/{f=$3} END{print f+0}')
  [ ${t0} -gt 0 ] && echo "$(date +%T) ${F} $(awk '/^MemAvail/{a=$2}/^SwapTotal/{t=$2}/^SwapFree/{f=$2} END{print int(a/1024),int((t-f)/1024)}' /proc/meminfo) $(awk '/^VmRSS/{r=$2}/^VmSwap/{s=$2} END{print int(r/1024),int(s/1024)}' /proc/${P}/status) $(( (C-c0)*400/(T-t0) )) $(( 100-100*(I-i0)/(T-t0) )) $((M-m0)) $(($(cat /sys/class/thermal/thermal_zone0/temp)/1000)) $(($(cat /sys/devices/system/cpu/cpufreq/policy0/scaling_cur_freq)/1000)) $(awk '/^shmem /{print int($2/1048576)}' /sys/fs/cgroup/system.slice/brotato.service/memory.stat)" >> ${L}.csv
  c0=${C}; t0=${T}; i0=${I}; m0=${M}; sleep 1
done
dmesg | grep -iE "Out of memory|oom-kill|Reset reason|Page fault" | tail -5 >> ${L}.csv
