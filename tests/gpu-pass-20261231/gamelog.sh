# gamelog.sh GAME: runs a game with perfkit and takes 12 short firmware logs (main group only) while it plays
H=root@169.254.170.2; export PERFKIT_HOST=$H; g=$1; mkdir -p log
timeout 420 ../../tools/perfkit/perfkit run -l fwlog -n 1 -g schedutil $g > log/$g.run 2>&1 & pk=$!
sleep 75; for i in $(seq 12); do timeout 20 ssh $H 'D=/sys/kernel/debug/dri/1800000.gpu/pvr_fw; echo 0x2 > $D/trace_mask; sleep .5; cat $D/trace_0; echo 0 > $D/trace_mask' > log/$g.$i.txt || echo "snapshot $i failed"; sleep 5; done; wait $pk; grep ' fps ' log/$g.run | cut -c1-100
