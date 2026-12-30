# hot.sh MHZ UV SECS: one point with all four CPU cores loaded (hot, more load on the supplies)
i=0; while [ $i -lt 4 ]; do timeout $(($3 + 25)) sh -c 'while :; do :; done' & i=$((i + 1)); done; sleep 12
sh /tmp/gp.sh $1 $2 $3; r=$?; kill $(jobs -p) 2>/dev/null; wait 2>/dev/null; exit $r
