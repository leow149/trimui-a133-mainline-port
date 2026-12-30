# once2.sh IMAGE [DTB]: start a kernel (and device tree) once
set -e; H=root@169.254.170.2; s=$(sha256sum $1 | cut -d' ' -f1); scp -q $1 $H:/storage/K.test
ssh $H "[ \$(sha256sum /storage/K.test | cut -d' ' -f1) = $s ] && mount -o remount,rw /flash && mv /storage/K.test /flash/KERNEL.test && cp /flash/device_trees/sun50i-a133-trimui-smartpro.dtb /flash/test.dtb"
[ -z "$2" ] || ssh $H 'cat > /flash/test.dtb' < $2
ssh $H 'sync; mount -o remount,ro /flash'; touch guard.on; (setsid nohup python3 guard2.py >guard.err 2>&1 &); sleep 1; ssh $H 'systemctl reboot' || true; sleep 38
for i in $(seq 15); do ssh -o ConnectTimeout=2 $H true 2>/dev/null && break; sleep 2; done; rm guard.on; tail -1 guard.log
