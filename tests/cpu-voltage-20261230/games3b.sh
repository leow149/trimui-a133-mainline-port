w(){ for i in $(seq 60); do ssh root@169.254.170.2 'systemctl is-active perfkit' | grep -qx active || break; sleep 5; done; sleep 5; }
w; sed '/^timeout.*-g ondemand/d' games3.sh > g3n.sh; sh g3n.sh nfs; w; sh games3.sh conker; rm g3n.sh; echo GEND
