#!/bin/bash
# all.sh SO: picture tests, then the games; the games only start if the usual tests are identical
cd "$(dirname "$0")"; bash mp.sh $1 > mp.out 2>&1; sed -n '/== old neu/,/== old mp0/p' mp.out | cut -c1-90
[ $(sed -n '/== old neu/,/== old mp0/p' mp.out | awk '/pictures/&&$2==$5+0{n++} END{print n+0}') = 6 ] || { echo "pictures differ, no games"; exit 1; }
ssh root@169.254.170.2 'cd /tmp/f16; rm -rf neu mp0 mp1 rnd min f16[a-j]*.so f16p.so *.gz'
for g in rogue pdark conker; do bash game4.sh $1 $g 2 60 || exit 1; done
