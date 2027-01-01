#!/bin/bash
# Test start script, no PortMaster needed
. /etc/profile
D=/storage/roms/ports/brotato
cd ${D}; mkdir -p conf /tmp/frt37
mountpoint -q /tmp/frt37 || mount -t squashfs -o loop,ro ${D}/frt_3.7.squashfs /tmp/frt37
export XDG_CONFIG_HOME=${D}/conf XDG_DATA_HOME=${D}/conf FRT_NO_EXIT_SHORTCUTS=FRT_NO_EXIT_SHORTCUTS
export SDL_GAMECONTROLLERCONFIG_FILE=/storage/.config/SDL-GameControllerDB/gamecontrollerdb.txt
gptokeyb frt_3.7 -c ${D}/brotato.gptk &
GP=$!
LD_PRELOAD=${D}/hacksdl.aarch64.so HACKSDL_DEVICE_DISABLE_0=2 /tmp/frt37/frt_3.7 ${BROTATO_OPTS} --main-pack ${D}/brotato.pck >${D}/log.txt 2>&1
echo "exit $?" >>${D}/log.txt
kill ${GP}
umount /tmp/frt37
