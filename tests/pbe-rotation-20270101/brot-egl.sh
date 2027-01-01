# [X=VAR=value] brot.sh ROTATION SECONDS: Brotato's title screen with the test driver, no sound, same memory limit as the menu entry
r=$1; D=/storage/roms/ports/brotato; mkdir -p /tmp/rot; : > /tmp/rot/b.$r; systemctl stop essway
systemd-run -q --collect --unit=brot-test -p MemoryMax=680M -p MemorySwapMax=300M -p RuntimeMaxSec=$2 -p TimeoutStopSec=5 -p StandardOutput=file:/tmp/rot/b.$r -p StandardError=file:/tmp/rot/b.$r \
 ${X:+-E $X} -E HOME=/storage -E XDG_CONFIG_HOME=$D/conf -E XDG_DATA_HOME=$D/conf -E LD_LIBRARY_PATH=$D/plain -p WorkingDirectory=$D /bin/sh /tmp/rot/egl.sh $r stdbuf -oL $D/plain/frt_3.7 --print-fps --audio-driver Dummy --main-pack $D/brotato.pck
