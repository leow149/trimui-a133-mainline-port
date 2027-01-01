# gl.sh ROTATION (dri2: normal route, auto: angle from the display, or degrees) CMD...: run CMD on the screen with the test driver, GL through the Vulkan window code
. /etc/profile >/dev/null 2>&1; export XDG_RUNTIME_DIR=/var/run/0-runtime-dir WAYLAND_DISPLAY=wayland-1 DBUS_SESSION_BUS_ADDRESS=unix:path=/var/run/0-runtime-dir/bus HOME=/storage SDL_AUDIODRIVER=dummy
r=$1; shift; [ "$r" = dri2 ] || export MESA_LOADER_DRIVER_OVERRIDE=zink; case $r in 0|90|180|270) export MESA_VK_WSI_WL_STORE_ROTATION=$r;; esac; export PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
exec unshare -m sh -c 'mount --bind /tmp/rot/rot.so /usr/lib/libvulkan_powervr_mesa.so; exec "$@"' x "$@"
