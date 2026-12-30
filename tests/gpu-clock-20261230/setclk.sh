# setclk.sh MHZ UV: waits until the GPU is off (a too early write cancels its pending suspend), voltage up before the clock, down after it
P=/sys/module/gvtest/parameters; D=/sys/bus/platform/devices/1800000.gpu/power; i=0
sleep 0.2; while [ $(cat $D/runtime_status) != suspended ]; do echo on > $D/control; sleep 0.3; echo auto > $D/control; sleep 0.4; i=$((i + 1)); [ $i -gt 8 ] && { echo "GPU stays on"; exit 1; }; done
[ $2 -gt $(cat $P/uv) ] && echo $2 > $P/uv; echo ${1}000000 > $P/hz && echo $2 > $P/uv; [ "$(cat $P/hz) $(cat $P/uv)" = "${1}000000 $2" ]
