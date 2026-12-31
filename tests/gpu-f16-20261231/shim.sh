#!/bin/bash
# shim.sh DIR: build rocknix_a133_port/mesa-cur for the simulation (driver-tests/fz.sh) and put it in DIR/lib
cd /home/user/claude/rocknix_a133_port/mesa-cur; B=root@192.168.1.118; timeout 60 rsync -rlc --exclude .git ./src ./include $B:/mnt/ext1/rocknix/mesa-263/
ssh $B 'rm -f /mnt/ext1/rocknix/shim-263/src/imagination/vulkan/libvulkan_powervr_mesa.so; R=/mnt/ext1/rocknix; chown -R 1000:1000 $R/mesa-263 $R/shim-263; timeout 600 docker run --init --rm --name mesa-shim --memory=10g --user 1000:1000 -v $R:$R -w $R -e HOME=$R ghcr.io/rocknix/rocknix-build:latest bash $R/shim.sh' | cut -c1-200
rsync -a $B:/mnt/ext1/rocknix/shim-263/src/imagination/{vulkan/libvulkan_powervr_mesa.so,drm-shim/libpowervr_noop_drm_shim.so} $1/lib/
