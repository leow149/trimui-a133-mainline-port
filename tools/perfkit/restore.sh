#!/bin/bash
# restore.sh MUTED GOVERNOR: back to normal after a run, also when it was killed
. /etc/profile >/dev/null 2>&1
export XDG_RUNTIME_DIR=/var/run/0-runtime-dir
pkill -x vbmon; pkill -x parecord
[ "$1" = yes ] || pactl set-sink-mute @DEFAULT_SINK@ 0
[ -n "$2" ] && echo "$2" > /sys/devices/system/cpu/cpufreq/policy0/scaling_governor
systemctl start essway
