# mp.sh SO: picture tests with SO, highp originals and mediump variants, against the installed driver (pic/old)
T="mp-glcrc mp-glops mp-gluni mp-gldisc mp-glmerge mp-gldpre mp-glnan"; O="glcrc glops gluni gldisc glmerge gldpre glnan"; cd "$(dirname "$0")"
[ -s pic/old/mp-glops ] || bash step.sh old "" - $O $T
for m in "neu X=1 $O" "mp0 PCO_F16=none $T" "mp1 PCO_F16=1 $O $T"; do set -- "$1" $m; bash step.sh $2 $3 $1 ${@:4} | grep -v 'exit 0'; done
for p in "old neu" "old mp0" "mp0 mp1" "old mp1"; do set -- $p; echo "== $p"; python3 pcmp.py pic/$1 pic/$2 2>&1 | cut -c1-240; done
