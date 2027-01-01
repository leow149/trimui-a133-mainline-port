# egl.sh ROTATION (auto: angle from the display, or 0/90/180/270) CMD...: run CMD on the screen with the test files, OpenGL on its normal route
. /etc/profile >/dev/null 2>&1; export XDG_RUNTIME_DIR=/var/run/0-runtime-dir WAYLAND_DISPLAY=wayland-1 DBUS_SESSION_BUS_ADDRESS=unix:path=/var/run/0-runtime-dir/bus HOME=/storage SDL_AUDIODRIVER=dummy
r=$1; shift; [ "$r" = auto ] || export MESA_EGL_WL_STORE_ROTATION=$r; export PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
exec unshare -m sh -c 'sh /tmp/rot/bind.sh; exec "$@"' x "$@"
