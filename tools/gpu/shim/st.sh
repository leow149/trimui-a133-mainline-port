#!/bin/bash
# st.sh: instruction groups (repeats counted) of the test shaders
cd $(dirname $0); c() { sed -n '/shader ir after passes/,$p' $2 | awk -v n="$1" '/^ *[0-9]+: \{|^ *[0-9]+: if|^ *[0-9]+: \(/{g++; if (match($0,/repeat [0-9]+/)) {split(substr($0,RSTART,RLENGTH),a," "); t+=a[2]} else t++} /mbyp ft0, s0; w0/{m++} END{printf "%-8s groups %d, with repeats %d, plain copies %d\n",n,g,t,m}'; }
./run.sh fs reps=1 src=linear > o.txt; ./run.sh fs reps=1 src=linear blend=1 > b.txt; BIN=./vkheavy ./run.sh fs reps=1 src=none > h.txt; c opaque o.txt; c blended b.txt; c heavy h.txt
