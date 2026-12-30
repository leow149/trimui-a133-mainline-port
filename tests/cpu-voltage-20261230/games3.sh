# games3.sh GAME: ondemand, schedutil and schedutil with the game's cgroup clamped to max
export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; K=../../tools/perfkit/perfkit; g=$1
w="sh /tmp/clampw.sh 45"
timeout 500 $K run -l od -n 1 -g ondemand $g | sed 's/^/ondemand: /'
timeout 500 $K run -l su -n 1 -g schedutil $g | sed 's/^/schedutil: /'
(ssh $H "$w" &); timeout 500 $K run -l uc -n 1 -g schedutil $g | sed 's/^/clamped: /'
