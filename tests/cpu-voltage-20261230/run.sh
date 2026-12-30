# run.sh KHZ SECS VFROM VTO: one descending run from the laptop; after a crash it waits for the watchdog restart
H=root@169.254.170.2; V=""; v=$3; while [ $v -ge $4 ]; do V="$V $v"; v=$((v-12500)); done
echo "## $(date +%T) $1 kHz ${2}s" | tee -a sweep.log
timeout ${TO:-280} ssh -o ConnectTimeout=3 -o ServerAliveInterval=2 -o ServerAliveCountMax=3 $H "COOL=$COOL sh /tmp/dev.sh step $1 $2 $V" 2>&1 | tee -a sweep.log | grep -v ^TRY | cut -c1-150
if ! ssh -o ConnectTimeout=4 $H true 2>/dev/null; then echo "CRASH $(grep ^TRY sweep.log | tail -1)" | tee -a sweep.log; [ -n "$5" ] || { sleep 20; timeout 110 sh boot.sh | tail -1; }; fi
