# pbe.sh ARGS...: run pbe with the test driver in a private mount namespace, menu closed meanwhile
. /etc/profile >/dev/null 2>&1; cd /tmp/rot; export PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1
unshare -m sh -c 'mount --bind /tmp/rot/rot.so /usr/lib/libvulkan_powervr_mesa.so; while read -r a; do echo "# $a"; timeout 40 ./pbe $a 2>&1 | grep -v "WARN\|MESA\|not a conformant"; done' 
dmesg | grep -iE "powervr|gpu" | grep -iE "fault|lost|reset|hang|timeout" | tail -5 | cut -c1-160
