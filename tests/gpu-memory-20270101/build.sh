#!/bin/bash
# build.sh OUT.so: driver from this tree on the running buildbox; the box's own source directory is put back afterwards
set -e; cd "$(dirname "$0")"; B=root@192.168.1.118; R=/mnt/ext1/rocknix; D=$R/mesa-263/src/imagination
ssh $B "test ! -e $D/vulkan.clean && mv $D/vulkan $D/vulkan.clean"; rsync -rlc vulkan $B:$D/
ssh $B "chown -R 1000:1000 $D/vulkan; rm -f $R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so
timeout 115 docker run --init --rm --name mesa-dev --memory=10g --user 1000:1000 -v $R:$R -w $R -e HOME=$R ghcr.io/rocknix/rocknix-build:latest $R/mesa-263-cfg/build.sh 2>&1 | grep -E 'error:|warning: unused|FAILED|undefined|ERROR' | cut -c1-220 | head -20; rm -rf $D/vulkan; mv $D/vulkan.clean $D/vulkan; ls $R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so"
rsync -a $B:$R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so "$1"; echo built $(strings "$1" | grep -cxE 'PVR_HIC|PVR_NPOT_LINEAR|PVR_MEM_LOG')
