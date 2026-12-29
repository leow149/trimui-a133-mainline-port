#!/bin/bash
# games.sh SECS GAME...: each game with the new, then the old driver; stops at the first crash
cd /home/user/claude/rocknix_a133_port/port-update/tools/perfkit; S=$1; shift
up() { for i in $(seq 30); do ssh -o ConnectTimeout=4 rocknix true 2>/dev/null && return; sleep 4; done; echo 'handheld unreachable for 2 minutes'; exit 2; }
idle() { for i in $(seq 40); do up; ssh rocknix 'systemctl is-active -q perfkit' || return; sleep 5; done; }
up; idle
n0=$(ssh rocknix 'dmesg | grep -c "unhandled exc"')
for g in "$@"; do for d in new old; do
up; idle; sleep 5
P=true; [ $d = old ] && P='mount --bind /tmp/drv/old.so /usr/lib/libvulkan_powervr_mesa.so'
ssh rocknix 'rm -f /tmp/drv/mem.g; pkill -f memw.sh; nohup sh /tmp/drv/memw.sh /tmp/drv/mem.g 240 >/dev/null 2>&1 </dev/null &'
echo "$(date +%T) $d $(timeout 280 ./perfkit run -l g$d -s $S -p "$P" $g 2>&1 | grep -E "^$g" | tail -1 | cut -c1-170) | $(ssh rocknix 'awk "{print \$3}" /tmp/drv/mem.g | sort -n | head -1; grep -c CUTOFF /tmp/drv/mem.g')"
up; n=$(ssh rocknix 'dmesg | grep -c "unhandled exc"'); [ "$n" = "$n0" ] || { echo "CRASH: $(ssh rocknix 'dmesg | grep "unhandled exc" | tail -1' | cut -c1-170)"; n0=$n; [ $d = new ] && exit 1; }
done; done; ssh rocknix 'systemctl is-active essway; XDG_RUNTIME_DIR=/var/run/0-runtime-dir timeout 5 pactl get-sink-mute @DEFAULT_SINK@'
