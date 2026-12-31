#!/bin/bash
# game3.sh GAME: same driver, rounding only / rearranged / rearranged + F16SOP, two runs each, alternating
cd /home/user/claude/trimui_a133_mainline_port/tools/perfkit; H=root@169.254.170.2; scp -q ../../tests/gpu-f16-20261231/f16c.so $H:/tmp/f16/
for r in 1 2; do for m in rne none new; do case $m in rne) e=X=1;; none) e=PCO_F16=none;; new) e=PCO_F16=1;; esac
PERFKIT_HOST=$H timeout 300 ./perfkit run -l f16-$m-$r -n 1 -s 60 -g performance -p "mount --bind /tmp/f16/f16c.so /usr/lib/libvulkan_powervr_mesa.so; export MESA_SHADER_CACHE_DISABLE=true $e" $1 2>&1 | grep fps | cut -c1-140 | sed "s/^/$m $r: /"; done; done
ssh $H 'echo essway $(systemctl is-active essway) resets $(dmesg | grep -ciE "reset reason|lockup")'
