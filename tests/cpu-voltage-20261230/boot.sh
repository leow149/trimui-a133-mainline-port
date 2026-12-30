# boot.sh: wait for the handheld after a (re)start with the test device tree and prepare it
H=root@169.254.170.2; O="-o ConnectTimeout=2 -o ServerAliveInterval=2 -o ServerAliveCountMax=2"
for i in $(seq 45); do ssh $O $H 'grep -q 712500 /dev/null; [ "$(od -An -tx1 /proc/device-tree/soc/i2c@7081400/regulator@41/regulator-min-microvolt | tr -d " ")" = 000adf34 ]' 2>/dev/null && break; sleep 2; done
sleep 6; scp -q $O bt dev.sh vtest.ko $H:/tmp/ && ssh $O $H 'sh /tmp/dev.sh prep'
