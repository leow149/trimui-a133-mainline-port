#!/bin/bash
# build.sh OUT.so: build rocknix_a133_port/mesa-cur (Vulkan driver only) on the running buildbox
cd /home/user/claude/rocknix_a133_port/mesa-cur; B=root@192.168.1.118; timeout 60 rsync -rlc --exclude .git ./src ./include $B:/mnt/ext1/rocknix/mesa-263/
ssh $B 'R=/mnt/ext1/rocknix; chown -R 1000:1000 $R/mesa-263; rm -f $R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so; timeout 110 docker run --init --rm --name mesa-dev --memory=10g --user 1000:1000 -v $R:$R -w $R -e HOME=$R ghcr.io/rocknix/rocknix-build:latest $R/mesa-263-cfg/build.sh 2>&1 | grep -E " error|error:|FAILED|libvulkan" | head -12'
rsync -a $B:/mnt/ext1/rocknix/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so "$1"
