# run.sh: on the handheld, about 40 s
exec 2>&1; G=/sys/devices/system/cpu/cpufreq/policy0/scaling_governor; g=$(cat $G); systemctl stop essway; echo performance > $G; sleep 2
S="/usr/lib/libgallium-26.3.3.so /usr/bin/retroarch /usr/lib/libavcodec.so /usr/lib/libQt6Gui.so.6"; F=; for f in $S; do [ -s $f ] && F="$F $f"; done; echo files$F; uname -v
for r in 1 2; do echo squashfs; /tmp/refault 4 1 $F; /tmp/refault 4 4 $F; done
P=/storage/roms/ports/brotato/plain; echo ext4; /tmp/refault 4 1 $P/libgallium-26.3.3.so; /tmp/refault 4 4 $P/libgallium-26.3.3.so $P/frt_3.7
echo "read all at once (ms)"; for r in 1 2; do echo 3 > /proc/sys/vm/drop_caches; a=$(date +%s%N); cat $F > /dev/null; b=$(date +%s%N); echo $(((b-a)/1000000)); done
echo $g > $G; systemctl start essway; grep -E "MemFree|Slab" /proc/meminfo
