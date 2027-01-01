# swappy.sh "VALUES" MB: on the handheld; fresh Brotato start for every swappiness value, then MB of memory taken away at once
D=/storage/roms/ports/brotato; uname -v; cat /proc/sys/vm/swappiness
for s in $1; do
  echo $s > /proc/sys/vm/swappiness; rm -f $D/log/*.csv $D/log/*.txt
  BROTATO_MAX=90 BROTATO_OPTS="--audio-driver Dummy" bash /storage/roms/ports/Brotato.sh; sleep 44
  /storage/gputest/press $(ls $D/log/*.txt) 25 $2 | tail -1 | sed "s/^/swappiness $s: /"
  awk '/^SwapTotal|^SwapFree/{print $2/1024}' /proc/meminfo | xargs echo "   swap total, free MB:"
  systemctl stop brotato; sleep 6
done
echo 1 > /proc/sys/vm/swappiness
