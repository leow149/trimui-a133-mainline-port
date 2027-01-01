# knob.sh FILE "VALUES" MB: on the handheld; fresh Brotato start for every value of the setting FILE, then MB of memory taken away at once
D=/storage/roms/ports/brotato; old=$(cat $1); uname -v; echo "$1 was $old, swappiness $(cat /proc/sys/vm/swappiness)"
for s in $2; do
  echo $s > $1; cat /proc/sys/vm/min_free_kbytes > /tmp/mfk; cat /tmp/mfk > /proc/sys/vm/min_free_kbytes  # takes the boost back
  echo 1 > /proc/sys/vm/compact_memory; b0=$(awk '/boost/{if($2>m)m=$2} END{print m+0}' /proc/zoneinfo); rm -f $D/log/*.csv $D/log/*.txt; n=$(dmesg | grep -c "allocation stall"); a=$(awk '/^allocstall_normal/{print $2}' /proc/vmstat)
  BROTATO_MAX=90 BROTATO_OPTS="--audio-driver Dummy" bash /storage/roms/ports/Brotato.sh; sleep 42
  echo "$s: $(/storage/gputest/press $(ls $D/log/*.txt) 22 $3 | tail -1) | boost pages $b0 -> $(awk '/boost/{if($2>m)m=$2} END{print m+0}' /proc/zoneinfo) direct reclaim $(($(awk '/^allocstall_normal/{print $2}' /proc/vmstat)-a)) stalls logged $(($(dmesg | grep -c "allocation stall")-n))"
  systemctl stop brotato; sleep 5
done
echo $old > $1
