#!/bin/bash
# measure.sh LABEL MHZ (as root on the Debian card): memory rates of GPU and CPU, twice, then a memory check. Stops if the DRAM clock isn't MHZ.
export LC_ALL=C; set -a; . /etc/environment; . /usr/lib/environment.d/50-a133.conf; set +a; export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1; cd "$(dirname "$0")"
p=$(cat /sys/kernel/debug/clk/pll-ddr0/clk_rate); [ "$p" = $(($2 * 2000000)) ] || { echo "PLL_DDR is $p, not $2 MHz x 2"; exit 1; }
C=/sys/devices/system/cpu/cpufreq/policy0; g=$(cat $C/scaling_governor); echo performance > $C/scaling_governor; systemctl stop greetd; sleep 3
for r in 1 2; do echo "## $2 MHz $1 cpu $(cat $C/scaling_cur_freq) gpu $(cat /sys/kernel/debug/clk/gpu/clk_rate) temp $(cat /sys/class/thermal/thermal_zone0/temp)"; ./glbench 2>&1 | grep '/s ' ; ./membw; ./glpass 2>/dev/null | awk '/^2048x2048/{printf "%-22s %9.2f MB/s     (tile write)\n", "gpu picture write", 2048*2048*4/$(NF-3)/1000}'; done
timeout 60 ./memchk 400 30; echo $g > $C/scaling_governor; systemctl start greetd; journalctl -k -b | grep -ciE 'lockup|Oops|BUG:|rcu: INFO'
