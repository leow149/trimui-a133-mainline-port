#!/bin/bash
# hot.sh MHZ SECS (as root): memory check and GPU load at the same time, the hottest case; prints one summary, details in hot.log
cd "$(dirname "$0")"; [ "$(cat /sys/kernel/debug/clk/pll-ddr0/clk_rate)" = $(($1 * 2000000)) ] || { echo "wrong clock"; exit 1; }; systemctl stop greetd; sleep 2
set -a; . /etc/environment; . /usr/lib/environment.d/50-a133.conf; set +a; export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1; echo performance > /sys/devices/system/cpu/cpufreq/policy0/scaling_governor
./gpuload $2 ref.bin > gpu.log 2>&1 & g=$!; ./memchk 450 $2 > hot.log 2>&1 & m=$!; max=0; while kill -0 $m 2>/dev/null; do t=$(cat /sys/class/thermal/thermal_zone2/temp); [ $t -gt $max ] && max=$t; sleep 1; done; wait $m; r=$?; wait $g; q=$?
grep -E 'data line|memchk' hot.log; grep -vE 'WARN|MESA' gpu.log | tail -1 | cut -c1-60; echo "$1 MHz hot: memchk rc $r, gpu rc $q, hottest ddr $((max / 1000)) C, kernel errors $(journalctl -k -b --no-pager | grep -ciE 'lockup|Oops|BUG:|rcu: INFO|ext4.*error|Bad page')"; [ $r = 0 ] && [ $q = 0 ]
