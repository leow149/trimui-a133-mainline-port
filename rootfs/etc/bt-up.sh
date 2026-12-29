#!/bin/sh
# Start Bluetooth: the kernel driver (btxradio) loads the XR829 firmware from
# /lib/firmware/xr829, bluetoothd (apk: dbus bluez) then powers hci0 itself.
(
	modprobe btxradio || exit 1
	[ -x /usr/lib/bluetooth/bluetoothd ] || exit 0
	mkdir -p /run/dbus
	dbus-uuidgen --ensure
	# /run is on the persistent rootfs here, so clear a stale pid file and
	# socket from the previous boot or dbus-daemon refuses to start.
	pidof dbus-daemon >/dev/null || {
		rm -f /run/dbus/dbus.pid /run/dbus/system_bus_socket
		dbus-daemon --system
	}
	pidof bluetoothd >/dev/null || /usr/lib/bluetooth/bluetoothd
) >/dev/null 2>&1 </dev/null &
