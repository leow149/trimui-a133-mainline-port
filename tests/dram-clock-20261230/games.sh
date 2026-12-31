# games.sh DRAM_MHZ GAME...: each game at GPU 696 and 792 MHz, twice, alternating; stops at the first problem
set -u; m=$1; shift; H=root@169.254.170.2; export PERFKIT_HOST=$H; P=/sys/module/gvtest/parameters
[ "$(ssh $H cat /sys/kernel/debug/clk/pll-ddr0/clk_rate)" = $((m * 2000000)) ] || { echo "wrong DRAM clock"; exit 1; }
for x in "696 900000" "792 1000000" "792 1000000" "696 900000"; do set -- "$@"; f=${x% *}; v=${x#* }
  ssh $H "systemctl stop essway; sleep 1; sh /tmp/setclk.sh $f $v; r=\$?; systemctl start essway; exit \$r" || { echo "GPU clock not set"; exit 1; }
  for g in "$@"; do L=m${m}g$f; o=run_${g}_${L}_$(date +%H%M%S).txt; r0=$(ssh $H 'dmesg | grep -c "Reset reason"')
    timeout 420 ../../tools/perfkit/perfkit run -l $L -n 1 -g schedutil $g > $o 2>&1 & pk=$!; miss=0; hot=0
    while kill -0 $pk 2>/dev/null; do r=$(timeout 8 ssh -o ConnectTimeout=5 $H "cat $P/hz $P/uv /sys/class/thermal/thermal_zone0/temp; dmesg | grep -cE 'rcu: INFO|Oops|BUG:|EXT4-fs error|Bad page'" 2>/dev/null | tr '\n' ' ')
      if [ -z "$r" ]; then miss=$((miss + 1)); [ $miss -ge 4 ] && { echo "NOT RESPONDING since $(date +%T)"; kill $pk; exit 1; }; else miss=0; set -- $r "$@"; [ "$1 $2 $4" = "${f}000000 $v 0" ] || { echo "PROBLEM: $r"; kill $pk; exit 1; }; [ $3 -gt $hot ] && hot=$3; shift 4; fi; sleep 6; done
    grep -q ' fps ' $o || { echo "no result for $g"; tail -3 $o; exit 1; }; r1=$(ssh $H 'dmesg | grep -c "Reset reason"'); echo "$(date +%T) mem $m gpu $f $(grep ' fps ' $o | cut -c1-92) | hot $((hot / 1000)) C hangs $((r1 - r0))"
  done; done; echo "all done for $m MHz"
