#!/bin/bash
# gdbg.sh DRIVER GAME PROC [SECS]: play a game under gdb, print where it crashes
cd $(dirname $0)
ssh rocknix "rm -f /tmp/drv/gdb.txt; nohup sh -c 'for i in \$(seq 900); do P=\$(pidof $3) && break; sleep 0.1; done; exec timeout ${4:-60} gdb -p \$P -batch -nx -ex \"set pagination off\" -ex \"handle SIGPIPE SIGUSR1 SIGUSR2 nostop noprint pass\" -ex c -ex bt -ex \"info registers\" -ex \"x/6i \\\$pc-12\" -ex \"thread apply all bt 6\"' > /tmp/drv/gdb.txt 2>&1 </dev/null &"
(cd /home/user/claude/rocknix_a133_port/port-update/tools/perfkit; timeout 100 ./perfkit run -l gdb$1 -s 5 -p "mount --bind /tmp/drv/$1.so /usr/lib/libvulkan_powervr_mesa.so" $2 | cut -c1-100)
ssh rocknix 'grep -vE "^\[New|^\[Thread|^warning|debuginfo" /tmp/drv/gdb.txt | head -90' | cut -c1-200
