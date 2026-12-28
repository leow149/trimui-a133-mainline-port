# padstep.sh COUNT: restart the left pad driver COUNT times; stop at the first irregularity; every step is on the card before the next one
N=$1; L=/storage/padstep.log
pgrep -l "retroarch|PPSSPP|drastic|mpv" && { echo game running; exit 1; }
D=/sys/bus/serial/drivers/trimui-smartpro-pad; r() { busybox devmem 0x05001$1 32; }
regs() { echo "IER $(r 004) LCR $(r 00c) HALT $(r 0a4) DLL $(r 0b0) DLH $(r 0b4)"; }
good="IER 0x00000005 LCR 0x00000013 HALT 0x00000002 DLL 0x0000004E DLH 0x00000000"
irq() { awk '/ttyS3/{print $2}' /proc/interrupts; }
fin() { [ -e $D/serial1-0 ] || echo serial1-0 > $D/bind; systemctl start input essway; }
trap fin EXIT; trap 'exit 1' HUP TERM INT
echo "=== $N $(date +%T) start: $(regs)" | tee -a $L; sync $L
systemctl stop essway input; n0=$(dmesg | wc -l); ok=0
for i in $(seq $N); do
 echo "$i unbind" >> $L; sync $L; echo serial1-0 > $D/unbind; sleep 0.0$((i % 7 + 1))
 echo "$i bind" >> $L; sync $L; echo serial1-0 > $D/bind; a=$(irq); sleep 0.25; b=$(irq); v=$(regs); d=$((b-a))
 echo "$i $v irqs $d" >> $L; sync $L
 if [ "$v" = "$good" ] && [ $d -ge 5 ] && [ $d -le 60 ]; then ok=$((ok+1)); else echo "STOP at $i: $v irqs $d"; break; fi
done
echo "good $ok of $N"; dmesg | tail -n +$((n0+1)) | grep -v "input: TrimUI" | tail -5
