# blocks.sh "IMAGES" MB: on the handheld; Brotato with /usr from the given system images (own mount namespace of its service), boost 0
D=/storage/roms/ports/brotato; G=/storage/gputest; old=$(cat /proc/sys/vm/watermark_boost_factor); echo 0 > /proc/sys/vm/watermark_boost_factor; uname -v
for s in $1; do
  m=/tmp/img-$(basename $s); mkdir -p $m; mountpoint -q $m || mount -t squashfs -o loop,ro $s $m
  sed "s#systemd-run #systemd-run -p BindReadOnlyPaths=$m/usr:/usr #" /storage/roms/ports/Brotato.sh > /tmp/b.sh
  cat /proc/sys/vm/min_free_kbytes > /tmp/mfk; cat /tmp/mfk > /proc/sys/vm/min_free_kbytes; echo 1 > /proc/sys/vm/compact_memory
  rm -f $D/log/*.csv $D/log/*.txt; f0=$(awk '/^workingset_refault_file/{print $2}' /proc/vmstat)
  BROTATO_MAX=90 BROTATO_OPTS="--audio-driver Dummy" bash /tmp/b.sh; sleep 42
  p=$(pidof frt_3.7); d=$(awk '/libgallium/{print $4; exit}' /proc/$p/maps)
  echo "$(basename $s) dev $d: $($G/press $(ls $D/log/*.txt) 22 $2 | tail -1) | code refaults $(($(awk '/^workingset_refault_file/{print $2}' /proc/vmstat)-f0)) boost $(awk '/boost/{if($2>m)m=$2} END{print m+0}' /proc/zoneinfo)"
  systemctl stop brotato; sleep 5
done
echo $old > /proc/sys/vm/watermark_boost_factor; echo FINISHED
