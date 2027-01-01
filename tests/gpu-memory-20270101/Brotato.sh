#!/bin/bash
# Test entry: runs the game as its own service with a memory limit, the menu is closed meanwhile.
D=/storage/roms/ports/brotato
exec systemd-run -q --collect --unit=brotato -p MemoryMax=680M -p MemorySwapMax=300M -p OOMPolicy=kill -p TimeoutStopSec=8 \
  ${BROTATO_MAX:+-p RuntimeMaxSec=${BROTATO_MAX}} -p "ExecStopPost=-/usr/bin/umount -l /tmp/frt37" -p "ExecStopPost=/usr/bin/systemctl start --no-block essway" \
  -E HOME=/storage -E XDG_RUNTIME_DIR=/var/run/0-runtime-dir -E WAYLAND_DISPLAY=wayland-1 \
  -E DBUS_SESSION_BUS_ADDRESS=unix:path=/var/run/0-runtime-dir/bus -E "BROTATO_OPTS=${BROTATO_OPTS}" \
  /bin/bash -c "sleep 2; systemctl stop essway; exec ${D}/game.sh"
