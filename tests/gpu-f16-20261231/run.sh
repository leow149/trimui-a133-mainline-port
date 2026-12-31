# run.sh MODE...: on ROCKNIX, soptest with the test driver, twice each
export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 MESA_SHADER_CACHE_DISABLE=true PCO_COLOR=off; g=/sys/devices/system/cpu/cpufreq/policy0/scaling_governor; o=$(cat $g); systemctl stop essway; sleep 1; echo performance > $g
cat > /tmp/f16/in.sh <<'X'
mount --bind /tmp/f16/f16.so /usr/lib/libvulkan_powervr_mesa.so
for p in 1 2; do for m in "$@"; do PCO_SOP_TEST=$m timeout 20 /tmp/f16/soptest /tmp/f16/$m.raw 2>/dev/null; done; done
for m in "$@"; do PCO_DEBUG_PRINT=fs PCO_SOP_TEST=$m timeout 20 /tmp/f16/soptest /tmp/f16/x.raw 2>/dev/null > /tmp/f16/$m.txt; done
X
unshare -m bash /tmp/f16/in.sh "$@"; echo $o > $g; systemctl start essway; dmesg | grep -ciE 'reset reason|lockup'
