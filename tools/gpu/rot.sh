#!/bin/bash
# rot.sh LABEL GAME DELAY [PRE]: start a game at once (no cool-down), DELAY s after the emulator is up run probe.sh, sample who
# owns the displayed buffers for 6 s and take a picture, then stop the game
cd $(dirname $0); l=$1 g=$2 d=$3; shift 3
python3 - "$l" "$g" "$*" > rot.$l.txt 2>&1 <<'P' &
import sys,json,importlib.machinery,importlib.util
D='/home/user/claude/rocknix_a133_port/port-update/tools/perfkit/'; sys.path.insert(0,D); sys.dont_write_bytecode=True
l=importlib.machinery.SourceFileLoader('pk',D+'perfkit'); m=importlib.util.module_from_spec(importlib.util.spec_from_loader('pk',l)); l.exec_module(m)
j=dict(json.load(open(D+'scenarios.json'))[sys.argv[2]],name=sys.argv[2],label=sys.argv[1],cool_to=120,secs=5); 
import os
if os.environ.get('INPUTS'): j['inputs']=json.loads(os.environ['INPUTS']); j['repeat']=[]
if sys.argv[3]: j['pre']=sys.argv[3]
m.one(j)
P
c=$!; for i in $(seq 30); do ssh rocknix 'pgrep -x "ppsspp|drastic|retroarch"' >/dev/null && break; sleep 1; done
sleep $d; ssh rocknix 'sh /tmp/drv/probe.sh; /tmp/drv/who.sh 6; export XDG_RUNTIME_DIR=/var/run/0-runtime-dir WAYLAND_DISPLAY=wayland-1 DBUS_SESSION_BUS_ADDRESS=unix:path=/var/run/0-runtime-dir/bus; timeout 15 kwin-screenshot /tmp/drv/shot.png >/dev/null 2>&1; echo "resets $(dmesg | grep -c "context reset")"; systemctl stop perfkit; for p in $(pgrep -x "ppsspp|drastic|retroarch"); do kill $p; done; sleep 2; pgrep -lx "ppsspp|drastic|retroarch"'
scp -q rocknix:/tmp/drv/shot.png shots/$l.png; kill $c 2>/dev/null; wait $c 2>/dev/null; tail -1 rot.$l.txt | cut -c1-200
