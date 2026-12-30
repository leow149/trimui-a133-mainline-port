# boot2.sh DTB: put the device tree on the card as test.dtb and start it (guard.py loads it)
H=root@169.254.170.2; s=$(sha256sum $1.dtb | cut -d' ' -f1)
ssh $H "mount -o remount,rw /flash && cat > /flash/test.dtb && sync && mount -o remount,ro /flash; sha256sum /flash/test.dtb" < $1.dtb | grep -q $s || { echo write failed; exit 1; }
[ -e guard.on ] || { touch guard.on; (setsid nohup python3 guard.py >guard.err 2>&1 &); sleep 1; }
ssh $H 'systemctl reboot'; sleep 45; for i in $(seq 25); do ssh -o ConnectTimeout=2 $H 'grep -q 2088000 /sys/devices/system/cpu/cpufreq/policy0/scaling_available_frequencies' 2>/dev/null && break; sleep 2; done; tail -1 guard.log
