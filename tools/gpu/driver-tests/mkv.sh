#!/bin/bash
# mkv.sh: simulator build of the self-checking cache driver (mesa-verify) into libv/
B=root@192.168.1.118; R=/mnt/ext1/rocknix; cd /home/user/claude/rocknix_a133_port/mesa-verify
find . -type f | xargs touch; rsync -a ./ $B:$R/mesa-263/
timeout 100 ssh $B "R=$R; chown -R 1000:1000 \$R/mesa-263/src/imagination; docker run --rm --name mesa-shim --memory=8g --user 1000:1000 -v \$R:\$R -w \$R -e HOME=\$R ghcr.io/rocknix/rocknix-build:latest bash \$R/shim.sh 2>&1 | grep -E ' error|error:|FAILED|warning: .*pvr_arch' | head -20"
G=/tmp/claude-1000/s/145545032164/scratchpad/gpu; mkdir -p $G/libv; cp -a $G/lib/. $G/libv/; rsync -a $B:$R/shim-263/src/imagination/vulkan/libvulkan_powervr_mesa.so $G/libv/; ls -la --time-style=+%T $G/libv/libvulkan_powervr_mesa.so
