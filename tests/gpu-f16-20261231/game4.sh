#!/bin/bash
# game4.sh SO GAME [RUNS] [SECS]: old rounding / new rounding / rearranged / F16SOP, same driver file, alternating; stops at the first run without a result
cd /home/user/claude/trimui_a133_mainline_port/tools/perfkit; H=root@169.254.170.2; so=$1; g=$2; X=../../tests/gpu-f16-20261231
[ "$(md5sum < $X/$so)" = "$(ssh $H "md5sum < /tmp/f16/$so")" ] || scp -q $X/$so $H:/tmp/f16/
for r in $(seq ${3:-2}); do for m in old rne none f16; do case $m in old) e=PCO_NO_RNE=1;; rne) e=X=1;; none) e=PCO_F16=none;; f16) e=PCO_F16=1;; esac
o=$(PERFKIT_HOST=$H timeout 300 ./perfkit run -l $g-$m-$r -n 1 -s ${4:-60} -g performance -p "mount --bind /tmp/f16/$so /usr/lib/libvulkan_powervr_mesa.so; export MESA_SHADER_CACHE_DISABLE=true $e" $g 2>&1 | grep fps | cut -c1-140)
echo "$(date +%T) $g $m $r: $o"; [ -n "$o" ] || { echo "no result, stopping"; exit 1; }; done; done
ssh $H 'echo resets $(dmesg | grep -ciE "reset reason|lockup")'
