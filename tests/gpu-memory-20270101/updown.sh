# updown.sh [ENV...]...: upload speed per setting, steady clock, on the handheld in /tmp/gm
cd /tmp/gm; systemctl stop essway; G=/sys/devices/system/cpu/cpufreq/policy0/scaling_governor; echo performance > $G
for e in "${@:-X=2}"; do timeout 25 unshare -m bash npot.sh up $e > up; echo "$e: $(sed "s/upload //;s/ MB.s//" up | tr "\n" ";")"; done; echo schedutil > $G; systemctl start essway
