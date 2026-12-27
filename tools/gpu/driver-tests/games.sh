#!/bin/bash
# games.sh SECS GAME...: each game with the new, then the old driver; stops at the first crash
cd /home/user/claude/rocknix_a133_port/port-update/tools/perfkit; S=$1; shift
n0=$(ssh rocknix 'dmesg | grep -c "unhandled exc"')
for g in "$@"; do for d in new old; do
P=true; [ $d = old ] && P='mount --bind /tmp/drv/old.so /usr/lib/libvulkan_powervr_mesa.so'
ssh rocknix 'nohup sh /tmp/drv/memw.sh /tmp/drv/mem.g 240 >/dev/null 2>&1 </dev/null &'
echo "$(date +%T) $d $(timeout 280 ./perfkit run -l g$d -s $S -p "$P" $g 2>&1 | grep -E "^$g" | tail -1 | cut -c1-170) | $(ssh rocknix 'sort -n /tmp/drv/mem.g | head -1')"
n=$(ssh rocknix 'dmesg | grep -c "unhandled exc"'); [ "$n" = "$n0" ] || { echo "CRASH: $(ssh rocknix 'dmesg | grep "unhandled exc" | tail -1' | cut -c1-170)"; n0=$n; [ $d = new ] && exit 1; }
done; done; ssh rocknix 'systemctl is-active essway; XDG_RUNTIME_DIR=/var/run/0-runtime-dir timeout 5 pactl get-sink-mute @DEFAULT_SINK@'
