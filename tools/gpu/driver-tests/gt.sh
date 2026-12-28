#!/bin/bash
# gt.sh LABEL DRIVER.so GAME FIRST LAST: GPU time of the slowest job type with a driver (installed: DRIVER "-"), firmware traces every 3 s
cd $(dirname $0); l=$1 d=$2 g=$3 a=$4 b=$5; P=(); if [ "$d" != - ]; then scp -q $d rocknix:/tmp/drv/gt.so; P=(-p "mount --bind /tmp/drv/gt.so /usr/lib/libvulkan_powervr_mesa.so"); fi
./fwcap.sh gt$l$g $a $b 3 $g "${P[@]}" | tail -1
python3 - fw/gt$l$g <<'P'
import sys,glob,re,os,statistics as st; sys.argv=[sys.argv[0],sys.argv[1]]
import fwan
r=[]
for f in sorted((x for x in glob.glob(sys.argv[1]+'/*.*') if re.match(r'[\d.]+$',os.path.basename(x))),key=lambda x:float(os.path.basename(x).split('.')[0])):
    J,_,_=fwan.parse(f); v=[(j[2]-j[1])*fwan.U for j in J if j[0]=='3D' and (j[2]-j[1])*fwan.U>4]
    if v: r.append('%s:%.1f'%(os.path.basename(f).split('.')[0],st.median(v)))
print('median ms of big jobs per trace:',' '.join(r))
P
