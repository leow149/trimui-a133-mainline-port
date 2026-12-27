#!/bin/bash
# profg.sh DRIVER DELAY GAME...: CPU profile of games
cd $(dirname $0); d=$1; t=$2; shift 2; scp -q prof.sh rocknix:/tmp/drv/
for g in "$@"; do ssh rocknix "nohup sh /tmp/drv/prof.sh /tmp/drv/prof.$g $t >/dev/null 2>&1 </dev/null &"
(cd /home/user/claude/rocknix_a133_port/port-update/tools/perfkit; timeout 280 ./perfkit run -l prof$d -s ${SEC:-20} -p "mount --bind /tmp/drv/$d.so /usr/lib/libvulkan_powervr_mesa.so" $g | cut -c1-150); for i in $(seq 20); do ssh rocknix "! pidof -x prof.sh >/dev/null" && break; sleep 3; done; scp -q rocknix:/tmp/drv/prof.$g prof-$g.txt; done
