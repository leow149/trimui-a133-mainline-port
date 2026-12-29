#!/bin/bash
# restore.sh MUTED GOVERNOR: back to normal after a run, also when it was killed
. /etc/profile >/dev/null 2>&1
export XDG_RUNTIME_DIR=/var/run/0-runtime-dir
pkill -x vbmon; pkill -x parecord
# the sound server may miss the first try, and a muted state would be stored for the next boot
if [ "$1" != yes ]; then
  for i in 1 2 3 4 5; do pactl set-sink-mute @DEFAULT_SINK@ 0; sleep 1; pactl get-sink-mute @DEFAULT_SINK@ | grep -q no && break; done
fi
[ -n "$2" ] && echo "$2" > /sys/devices/system/cpu/cpufreq/policy0/scaling_governor
systemctl start essway
