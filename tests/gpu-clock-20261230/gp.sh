# gp.sh MHZ UV SECS [hold]: one point. Voltage up before the clock, clock down before the voltage; back to 696 MHz, 0.9 V.
P=/sys/module/gvtest/parameters; export PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 EGL_PLATFORM=surfaceless
f=$1; v=$2; o=$(cat $P/uv); fo=$(cat $P/hz); n=$(dmesg | wc -l)
[ $v -gt $o ] && echo $v > $P/uv; echo ${f}000000 > $P/hz || { echo "clock busy"; exit 3; }; [ $v -lt $o ] && echo $v > $P/uv
sleep 0.2; a=$(cat $P/hz); b=$(cat $P/uv); [ $a = ${f}000000 ] && [ $b = $v ] || { echo "not set: $a $b"; r=3; }
C=/sys/bus/platform/devices/1800000.gpu/power/control; [ -z "$r" ] && { echo on > $C; timeout -s KILL $(($3 + 15)) /tmp/gpuload $3 /tmp/ref.bin $4 > /tmp/out 2>&1; r=$?; sleep 0.3; echo auto > $C; sleep 0.1; }
T=$(cat /sys/class/thermal/thermal_zone1/temp)
[ 900000 -gt $(cat $P/uv) ] && echo 900000 > $P/uv; sleep 0.2; echo 696000000 > $P/hz; [ 900000 -lt $(cat $P/uv) ] && echo 900000 > $P/uv
k=$(dmesg | tail -n +$((n + 1)) | grep -c "Reset reason"); [ $k -gt 0 ] && [ $r = 0 ] && r=4
echo "$f MHz $v uV rc $r ${T%???} C resets $k | $(grep -vE 'WARN|MESA' /tmp/out | tail -4 | tr '\n' ' ')"; exit $r
