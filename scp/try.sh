#!/bin/sh
# try.sh "MODE HOLD WAKE" SECS SSH: one run with the console log. Leaves the result in /tmp/c on the device.
D=$(cd "$(dirname "$0")" && pwd); L=${LOG:-/tmp/scp-uart.log}
tar cf - -C "$D/stage2" run2 | $3 'mkdir -p /tmp/c; tar xf - -C /tmp/c; sync'
timeout $(($2+5)) python3 "$D/uartlog.py" "$2" "$L" & sleep 1
$3 "cd /tmp/c; nohup sh -c 'sleep 1; ./run2 $1 > r.txt 2>&1' >/dev/null 2>&1 &"; wait
grep -aE "^S(0000|dead|bad|d[12]ff|5[abc]00|60|7[01d][02][01])" "$L" | cut -c1-30
for i in 1 2 3 4; do timeout 7 $3 'uptime; grep -E "mode|rror" /tmp/c/r.txt' && break; sleep 3; done
