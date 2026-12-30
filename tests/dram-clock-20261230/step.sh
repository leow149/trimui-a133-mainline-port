#!/bin/bash
# step.sh MHZ: write the bootloader for MHZ, restart, check the DRAM clock, measure
set -u; cd "$(dirname "$0")"; c=$1; bash ds.sh "bash /home/user/dram/setboot.sh /home/user/dram/uboot-$c.bin" | tee /dev/stderr | grep -q "written and verified" || exit 1
bash ds.sh 'systemctl stop greetd; pkill -9 -x gvfsd-fuse; pkill -9 -x conky; true' >/dev/null 2>&1
b=$(bash ds.sh 'cat /proc/sys/kernel/random/boot_id'); bash ds.sh 'sync; systemctl reboot' >/dev/null 2>&1; (timeout 75 python3 uart.py uart-$c.log 70 >/dev/null 2>&1 &); sleep 15
for i in $(seq 32); do n=$(timeout 5 bash ds.sh 'cat /proc/sys/kernel/random/boot_id' 2>/dev/null); [ -n "$n" ] && [ "$n" != "$b" ] && break; n=; sleep 2; done; [ -n "$n" ] || { echo "NOT BACK after the restart"; exit 2; }
bash ds.sh 'echo "PLL_DDR $(cat /sys/kernel/debug/clk/pll-ddr0/clk_rate) $(grep MemTotal /proc/meminfo)"'
