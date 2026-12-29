#!/bin/bash
# mk.sh: build the working tree's driver for the no-op GPU on the buildbox and fetch it
B=root@192.168.1.118; R=/mnt/ext1/rocknix; cd /home/user/claude/rocknix_a133_port/mesa-26.3
git diff --name-only fdf425f6 | rsync -a --files-from=- . $B:$R/mesa-263/
timeout 100 ssh $B "R=$R; chown -R 1000:1000 \$R/mesa-263/src/imagination; docker run --rm --name mesa-shim --memory=8g --user 1000:1000 -v \$R:\$R -w \$R -e HOME=\$R ghcr.io/rocknix/rocknix-build:latest bash \$R/shim.sh 2>&1 | grep -E ' error|error:|FAILED' | head -20"
rsync -a $B:$R/shim-263/src/imagination/vulkan/libvulkan_powervr_mesa.so /tmp/claude-1000/s/145545032164/scratchpad/gpu/lib/
