# verify.sh KHZ SECS VSTART: raise the voltage step by step until a long run passes
v=$3; while [ $v -le 1250000 ]; do sh run.sh $1 $2 $v $v > v.tmp 2>&1; cat v.tmp; grep -q 'RESULT ok' v.tmp && { echo "PASS $1 $v $(grep -o 'threads.*' v.tmp)"; break; }; v=$((v+12500)); done
