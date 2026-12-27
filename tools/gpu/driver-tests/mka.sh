#!/bin/bash
# mka.sh: like mk.sh (run that first), with AddressSanitizer
ssh root@192.168.1.118 'R=/mnt/ext1/rocknix; timeout 110 docker run --rm --name mesa-asan --memory=10g --user 1000:1000 -v $R:$R -w $R -e HOME=$R ghcr.io/rocknix/rocknix-build:latest bash $R/shim-asan.sh 2>&1 | grep -E "error:|FAILED"'
rsync -a root@192.168.1.118:/mnt/ext1/rocknix/shim-asan/src/imagination/vulkan/libvulkan_powervr_mesa.so $(dirname $0)/asanlib/
