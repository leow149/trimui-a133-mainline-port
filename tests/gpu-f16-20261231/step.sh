# step.sh OUT "ENV" SO TEST...: one run on the handheld and fetch
H=root@169.254.170.2; cd "$(dirname "$0")"; rsync -q pics.sh $3 $H:/tmp/f16/ 2>/dev/null || scp -q pics.sh $([ $3 = - ] || echo $3) $H:/tmp/f16/
o=$1; e=$2; so=$3; shift 3; timeout 200 ssh $H "cd /tmp/f16; unshare -m bash pics.sh $o '$e' $so $*; dmesg | grep -ciE 'reset reason|lockup'" | head -30; bash get.sh $o
