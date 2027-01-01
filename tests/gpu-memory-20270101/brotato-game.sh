#!/bin/bash
# Started by Brotato.sh as its own service. Uses its own graphics driver (driver/) and records the run in log/.
. /etc/profile
D=/storage/roms/ports/brotato
cd ${D}; mkdir -p conf log /tmp/frt37
mountpoint -q /tmp/frt37 || mount -t squashfs -o loop,ro ${D}/frt_3.7.squashfs /tmp/frt37
export XDG_CONFIG_HOME=${D}/conf XDG_DATA_HOME=${D}/conf FRT_NO_EXIT_SHORTCUTS=FRT_NO_EXIT_SHORTCUTS
export SDL_GAMECONTROLLERCONFIG_FILE=/storage/.config/SDL-GameControllerDB/gamecontrollerdb.txt
L=${D}/log/$(date +%m%d-%H%M%S)
gptokeyb frt_3.7 -c ${D}/brotato.gptk >/dev/null 2>&1 &
GP=$!
(
  export VK_DRIVER_FILES=${D}/driver/icd.json VK_ICD_FILENAMES=${D}/driver/icd.json PVR_HIC=1 PVR_NPOT_LINEAR=1
  LD_LIBRARY_PATH=${D}/plain LD_PRELOAD=${D}/hacksdl.aarch64.so HACKSDL_DEVICE_DISABLE_0=2 exec stdbuf -oL ${D}/plain/frt_3.7 ${BROTATO_OPTS} --print-fps --main-pack ${D}/brotato.pck >${L}.txt 2>&1
) &
G=$!
${D}/record.sh ${L} &
wait ${G}
echo "exit $?" >>${L}.txt
kill ${GP}
sleep 1; umount /tmp/frt37
