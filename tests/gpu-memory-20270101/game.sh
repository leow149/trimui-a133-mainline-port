#!/bin/bash
# game.sh GAME [RUNS] [SECS]: normal / without padding, same driver file, alternating; stops at the first run without a result
cd /home/user/claude/trimui_a133_mainline_port/tools/perfkit; H=root@169.254.170.2; g=$1
for r in $(seq ${2:-2}); do for m in pad npot; do [ $m = npot ] && e="PVR_HIC=1 PVR_NPOT_LINEAR=1" || e=X=1
o=$(PERFKIT_HOST=$H timeout 300 ./perfkit run -l hic-$g-$m-$r -n 1 -s ${3:-60} -g performance -p "mount --bind /tmp/gm/mem.so /usr/lib/libvulkan_powervr_mesa.so; export MESA_SHADER_CACHE_DISABLE=true PVR_IMG_LOG=1 PVR_MEM_LOG=1 $e" $g 2>&1 | grep fps | cut -c1-140)
echo "$(date +%T) $g $m $r: $o"; [ -n "$o" ] || { echo "no result, stopping"; exit 1; }; done; done
ssh $H "echo resets \$(dmesg | grep -c \"Reset reason\")"
