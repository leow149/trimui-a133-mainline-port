#!/bin/bash
# build.sh OUT.so: clean driver tree on the running buildbox + prototype.diff + allocation counters, build, restore the tree
set -e; cd "$(dirname "$0")"; B=root@192.168.1.118; R=/mnt/ext1/rocknix; D=$R/mesa-263/src/imagination/vulkan
ssh $B "mkdir -p /root/gm; cp -p $D/pvr_image.c $D/pvr_physical_device.c $D/pvr_device.c $D/pvr_bo.c /root/gm/; ! grep -l PVR_NPOT $D/pvr_image.c"; scp -q prototype.diff patch-log.py $B:/root/gm/
ssh $B "cd $D; patch -s pvr_image.c < <(sed -n '/pi.orig.c/,/ppd.orig.c/p' /root/gm/prototype.diff | sed '\$d'); patch -s pvr_physical_device.c < <(sed -n '/ppd.orig.c/,\$p' /root/gm/prototype.diff); python3 /root/gm/patch-log.py $R/mesa-263 && rm -f $R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so; chown 1000:1000 *.c
timeout 110 docker run --init --rm --name mesa-dev --memory=10g --user 1000:1000 -v $R:$R -w $R -e HOME=$R ghcr.io/rocknix/rocknix-build:latest $R/mesa-263-cfg/build.sh 2>&1 | grep -E 'error:|FAILED' | cut -c1-200; rm -f *.orig *.rej; for f in pvr_image pvr_physical_device pvr_device pvr_bo; do cp /root/gm/\$f.c .; done; chown 1000:1000 *.c; grep -lE 'PVR_NPOT|PVR_HEAP_MB|memlog' *.c; ls $R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so"
rsync -a $B:$R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so "$1"; strings "$1" | grep -cE 'PVR_NPOT_LINEAR|PVR_MEM_LOG|PVR_HEAP_MB'
