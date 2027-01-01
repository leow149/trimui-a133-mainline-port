. /etc/profile >/dev/null 2>&1
export XDG_RUNTIME_DIR=/var/run/0-runtime-dir WAYLAND_DISPLAY=wayland-1 HOME=/storage DBUS_SESSION_BUS_ADDRESS=unix:path=/var/run/0-runtime-dir/bus
D=/storage/roms/ports/brotato; cd $D; mkdir -p conf /tmp/frt37; mountpoint -q /tmp/frt37 || mount -t squashfs -o loop,ro $D/frt_3.7.squashfs /tmp/frt37
export XDG_CONFIG_HOME=$D/conf XDG_DATA_HOME=$D/conf VK_DRIVER_FILES=/tmp/gm/gm.json VK_ICD_FILENAMES=/tmp/gm/gm.json
export GALLIUM_THREAD=0 PVR_NPOT_LINEAR=1 PVR_IMG_LOG=1 PVR_MEM_LOG=1 PVR_HEAP_MB=${1:-1024}
exec stdbuf -oL /tmp/frt37/frt_3.7 --audio-driver Dummy --print-fps --main-pack $D/brotato.pck > /tmp/gm/log5.txt 2>&1
