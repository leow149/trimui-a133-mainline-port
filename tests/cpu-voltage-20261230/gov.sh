# compares top speed and governor with short loads; menu stopped, files in RAM
P=/sys/devices/system/cpu/cpufreq/policy0; systemctl stop essway; sleep 2; U=224138
dd if=/usr/lib/libLLVM.so* of=/tmp/d bs=1M count=6 2>/dev/null || cat /usr/bin/* 2>/dev/null | head -c 6291456 > /tmp/d
app(){ for i in 1 2 3 4 5 6 7; do sleep .5; a=$(cut -d' ' -f1 /proc/uptime); "$@" >/dev/null 2>&1; b=$(cut -d' ' -f1 /proc/uptime); echo "$a $b"; done | awk '{print int(($2-$1)*1000)}' | sort -n | sed -n 4p; }
for g in ondemand schedutil; do for m in 1800000 1992000 2088000; do echo $g > $P/scaling_governor; echo $m > $P/scaling_max_freq; sleep 1
 echo "== $g $m rate $(cat $P/schedutil/rate_limit_us 2>/dev/null)"; /tmp/burst $U; echo "python $(app python3 -c 'import ssl,asyncio,json,http.client,xml.dom.minidom') ms, gzip $(app gzip -c /tmp/d) ms, temp $(cat /sys/class/thermal/thermal_zone0/temp)"; done; done
echo ondemand > $P/scaling_governor; echo 2088000 > $P/scaling_max_freq; rm /tmp/d; systemctl start essway; echo GOVEND
