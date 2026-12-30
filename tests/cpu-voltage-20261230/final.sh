st(){ while read -r l; do echo "$(date +%s.%N | cut -c1-14) $l"; done; }
S="scp -q -o HostKeyAlias=169.254.170.2"; H=root@192.168.1.185
timeout 200 sh hh.sh 'sh /tmp/pow.sh load4 120 1800000:1187500; echo 1920000 > /sys/class/power_supply/axp20x-battery/constant_charge_current_max; cat /sys/class/power_supply/axp20x-battery/constant_charge_current_max' | st > final_a.log
sh hh.sh 'mount -o remount,rw /flash && cat > /flash/test.dtb && sync && mount -o remount,ro /flash; sha256sum /flash/test.dtb' < curve50.dtb | tee -a final_a.log; sha256sum curve50.dtb >> final_a.log
timeout 10 sh hh.sh 'systemctl reboot'; sleep 50
for i in $(seq 30); do timeout 8 sh hh.sh true 2>/dev/null && break; sleep 2; done; sleep 8; $S bt sw.sh $H:/tmp/
timeout 900 sh hh.sh 'sh /tmp/sw.sh 240' 2>&1 | st > final_b.log
