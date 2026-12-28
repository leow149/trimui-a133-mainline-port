# e2e.sh LABEL GAME DELAY [FILTER]: start as in the new image
cd $(dirname $0); F="${4:-}"
P='mount --bind /tmp/drv/egl5.so /usr/lib/libEGL_mesa.so.0.0.0; mount --bind /tmp/drv/rot.so /usr/lib/libvulkan_powervr_mesa.so; mount --bind /tmp/drv/libSDL2-2.0.so.0 $(readlink -f /usr/lib/libSDL2-2.0.so.0); mount --bind /tmp/drv/libdrastouch.so /usr/lib/libdrastouch.so; mount --bind /tmp/drv/new_runemu.sh /usr/bin/runemu.sh; mount --bind /tmp/drv/new_ppsspp.sh /usr/bin/start_ppsspp.sh; '
[ -n "$F" ] && P="$P sed 's/^export DSHOOK_SHADER=.*/export DSHOOK_SHADER=$F/' /usr/bin/start_drastic.sh > /tmp/drv/sd.sh; chmod +x /tmp/drv/sd.sh; mount --bind /tmp/drv/sd.sh /usr/bin/start_drastic.sh; "
[ "$BASE" = 1 ] && P="sed 's/^export DSHOOK_SHADER=.*/export DSHOOK_SHADER=$F/' /usr/bin/start_drastic.sh > /tmp/drv/sd.sh; chmod +x /tmp/drv/sd.sh; mount --bind /tmp/drv/sd.sh /usr/bin/start_drastic.sh"
./rot.sh "$1" "$2" "$3" "$P"
