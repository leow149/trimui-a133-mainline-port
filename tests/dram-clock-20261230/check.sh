#!/bin/bash
# check.sh MHZ SECS (as root): is the clock right, long memory check without the desktop, GPU picture check, kernel errors
p=$(cat /sys/kernel/debug/clk/pll-ddr0/clk_rate); [ "$p" = $(($1 * 2000000)) ] || { echo "PLL_DDR is $p"; exit 1; }
systemctl stop greetd; sleep 2; echo performance > /sys/devices/system/cpu/cpufreq/policy0/scaling_governor; cd "$(dirname "$0")"
set -a; . /etc/environment; . /usr/lib/environment.d/50-a133.conf; set +a; export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
timeout $(($2 + 30)) ./memchk 550 $2; r=$?; ./gpuload 12 ref.bin 2>&1 | grep -vE 'WARN|MESA' | cut -c1-110; g=${PIPESTATUS[0]}
echo "$1 MHz: memchk rc $r, gpu rc $g, ddr $(cat /sys/class/thermal/thermal_zone2/temp) C/1000, kernel errors $(journalctl -k -b --no-pager | grep -ciE 'lockup|Oops|BUG:|rcu: INFO|ext4.*error|Bad page')"; [ $r = 0 ] && [ $g = 0 ]
