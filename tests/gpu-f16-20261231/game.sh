#!/bin/bash
# game.sh GAME: rounding old/new with the same driver, two runs each, alternating
cd /home/user/claude/trimui_a133_mainline_port/tools/perfkit; H=root@169.254.170.2
for r in 1 2; do for m in old new; do e=X=1; [ $m = old ] && e=PCO_NO_RNE=1
PERFKIT_HOST=$H timeout 300 ./perfkit run -l rne-$m-$r -n 1 -s 60 -g performance -p "mount --bind /tmp/f16/rne.so /usr/lib/libvulkan_powervr_mesa.so; export MESA_SHADER_CACHE_DISABLE=true $e" $1 2>&1 | grep fps | cut -c1-140 | sed "s/^/$m $r: /"; done; done
ssh $H 'echo essway $(systemctl is-active essway) resets $(dmesg | grep -ciE "reset reason|lockup")'
