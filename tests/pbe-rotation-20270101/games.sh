#!/bin/bash
# three ways of turning, in changing order; stops at the first error
cd /home/user/claude/trimui_a133_mainline_port/tools/perfkit; export PERFKIT_HOST=root@169.254.170.2
OFF="sed -i 's/^DEVICE_APP_ROTATION=.*/DEVICE_APP_ROTATION=\"false\"/' /storage/.config/profile.d/001-device_config; export DEVICE_APP_ROTATION=false; "
DRV="sh /tmp/rot/bind.sh; "
run() { case $1 in app) P="true; ";; kwin) P="$OFF";; driver) P="$OFF$DRV";; drvfifo) P="$OFF$DRV mount --bind /tmp/rot/sdlfifo.so /usr/lib/libSDL2-2.0.so.0.3200.10; ";; appnew) P="$DRV export MESA_EGL_WL_STORE_ROTATION=0 MESA_VK_WSI_WL_STORE_ROTATION=0; ";; drvll) P="$OFF$DRV sed -i 's/^LowLatencyPresent =.*/LowLatencyPresent = False/' /storage/.config/ppsspp/PSP/SYSTEM/ppsspp.ini; ";; esac
 o=$(timeout 240 ./perfkit run -l rot-$1 -n 1 -s ${S:-30} -g schedutil -p "$P" $G 2>&1); r=$?; echo "$1: $(echo "$o" | grep fps | tail -1 | cut -c1-210)"; [ $r = 0 ] && echo "$o" | grep -q " fps" || { echo "STOP rc=$r"; echo "$o" | tail -5; }; }
G=$1; shift; for v in "$@"; do run $v; done; echo finished
