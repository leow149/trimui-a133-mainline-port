#!/bin/bash
# abr.sh GAME DRIVER...: play a game once per driver, report GPU faults and the fps over time
cd $(dirname $0); g=$1; shift
for d in "$@"; do n0=$(ssh rocknix 'dmesg | grep -c "context reset"')
(cd /home/user/claude/rocknix_a133_port/port-update/tools/perfkit; timeout 280 ./perfkit run -l ab$d -s 30 -p "mount --bind /tmp/drv/$d.so /usr/lib/libvulkan_powervr_mesa.so" $g | cut -c1-100)
echo "== $g $d: resets $(($(ssh rocknix 'dmesg | grep -c "context reset"')-n0))"; python3 fps.py ab$d | tail -1 | cut -c1-400; done
