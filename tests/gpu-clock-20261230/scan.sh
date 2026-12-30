# scan.sh SECS MHZ VSTART VMIN STEP: lowers the voltage until the first error, prints the last good and the first bad one
f=$2; v=$3; good=none; while [ $v -ge $4 ]; do sync; sh /tmp/gp.sh $f $v $1 > /tmp/p; r=$?; cat /tmp/p; [ $r = 0 ] || break; good=$v; v=$((v - $5)); done
echo "== $f MHz good $good, first bad $([ $r = 0 ] && echo none || echo $v) (rc $r)"
