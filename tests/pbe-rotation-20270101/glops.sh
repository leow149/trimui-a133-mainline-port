# glops.sh: glops at every angle, in a window and fullscreen, with and without transparency; lists every line that differs from the unturned run
cd /tmp/rot; systemctl stop essway; sleep 1
for a in 8 0; do for s in "607 333" "0 0"; do n=${s%% *}.$a; for r in 0 90 180 270; do timeout 20 sh egl.sh $r ./glops $s 0 $a > o.$n.$r 2> e.$n.$r; echo "alpha $a size $s angle $r: exit $? lines $(wc -l < o.$n.$r) sampled $(grep -ac sampled e.$n.$r)"; python3 -c "
import sys; a,b=[open(f).read().split('\n') for f in sys.argv[1:]]
for x,y in zip(a,b):
  if x!=y: print('   DIFFERENT',y)
if len(a)!=len(b): print('   DIFFERENT number of lines')" o.$n.0 o.$n.$r; done; done; done
systemctl start essway; dmesg | grep -iE "powervr|1800000" | grep -iE "fault|lost|hang|timed" | tail -3
