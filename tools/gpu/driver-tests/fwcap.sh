#!/bin/bash
# fwcap.sh NAME FIRST LAST STEP GAME [perfkit args]: firmware traces of 0.4 s every STEP s while perfkit runs GAME, seconds counted from the emulator's start
N=$1; A=$2; B=$3; S=$4; g=$5; shift 5; O=$(cd $(dirname $0); pwd)/fw/$N; mkdir -p $O; rm -f $O/*
cd /home/user/claude/rocknix_a133_port/port-update/tools/perfkit
timeout 280 ./perfkit run -l fw$N -s 15 "$@" $g > $O/run.log 2>&1 & W=$!
ssh rocknix "for i in \$(seq 200); do p=\$(pidof ppsspp retroarch drastic) && break; sleep 0.3; done; T=/sys/kernel/debug/dri/1800000.gpu/pvr_fw; mkdir -p /tmp/fw; rm -f /tmp/fw/*; sleep $A; t=$A; while [ \$t -le $B ]; do u=\$(cut -d' ' -f1 /proc/uptime); echo 0x2 > \$T/trace_mask; sleep 0.4; cat \$T/trace_0 > /tmp/fw/\$t.\$u; echo 0 > \$T/trace_mask; sleep $S; t=\$((t+$S)); done; for x in \$(pidof ppsspp retroarch drastic kwin_wayland); do echo \$x \$(cat /proc/\$x/comm); done > /tmp/fw/pids; tar cf - -C /tmp/fw ." | tar xf - -C $O
[ -n "$NOWAIT" ] || wait $W; ls $O | wc -l; tail -1 $O/run.log | cut -c1-120
