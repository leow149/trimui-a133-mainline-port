#!/bin/sh
# who.sh SECS: pixel format of the displayed buffer (AR24: composited by kwin, XR24: the program's own buffer), 5x per second; kwin CPU share
k=$(pidof kwin_wayland | cut -d" " -f1); a=$(awk '{print $14+$15}' /proc/$k/stat); n=$(($1*5)); i=0
while [ $i -lt $n ]; do grep -m1 "format=" /sys/kernel/debug/dri/1/state | sed 's/.*format=//'; sleep 0.2; i=$((i+1)); done | sort | uniq -c
b=$(awk '{print $14+$15}' /proc/$k/stat); echo "kwin CPU $(( (b-a)/$1 )) %"
