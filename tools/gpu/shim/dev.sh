#!/bin/bash
# dev.sh [start|get]: build the working tree's Vulkan driver for the handheld on the buildbox
B=root@192.168.1.118; R=/mnt/ext1/rocknix; S=/tmp/claude-1000/s/145545032164/scratchpad/gpu
case ${1:-start} in
start) cd /home/user/claude/rocknix_a133_port/mesa-26.3; git diff --name-only fdf425f6 | rsync -a --files-from=- . $B:$R/mesa-263/
ssh $B "R=$R; mkdir -p \$R/mesa-263-cfg; cp \$R/mesa-r4-cfg/meson*.conf \$R/mesa-263-cfg/; sed 's/mesa-r4/mesa-263/g; s/-j8/-j16/' \$R/mesa-r4-cfg/build.sh > \$R/mesa-263-cfg/build.sh; chmod +x \$R/mesa-263-cfg/build.sh; chown -R 1000:1000 \$R/mesa-263 \$R/mesa-263-cfg; systemctl reset-failed mesa-dev 2>/dev/null; systemd-run -q --collect --unit=mesa-dev /bin/sh -c 'docker run --rm --name mesa-dev --memory=10g --user 1000:1000 -v '\$R':'\$R' -w '\$R' -e HOME='\$R' ghcr.io/rocknix/rocknix-build:latest '\$R'/mesa-263-cfg/build.sh > '\$R'/logs/mesa263dev.log 2>&1; echo done >> '\$R'/logs/mesa263dev.log'";;
get) for i in $(seq 20); do ssh $B "tail -1 $R/logs/mesa263dev.log" | grep -q '^done' && break; sleep 5; done; ssh $B "grep -E 'error|FAILED|ls:' $R/logs/mesa263dev.log | head; tail -3 $R/logs/mesa263dev.log | cut -c1-200"; rsync -a $B:$R/mesa-263-build/src/imagination/vulkan/libvulkan_powervr_mesa.so $S/dev.so && ls -l $S/dev.so;;
esac
