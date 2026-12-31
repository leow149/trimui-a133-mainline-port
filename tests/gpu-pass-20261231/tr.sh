# tr.sh W H N ROW MASK: on ROCKNIX, runs passn, with the firmware log on if MASK is set; log to /tmp/fw.txt
export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1; D=/sys/kernel/debug/dri/1800000.gpu/pvr_fw; G=/sys/devices/system/cpu/cpufreq/policy0/scaling_governor; o=$(cat $G); echo performance > $G
[ -n "$5" ] && echo $5 > $D/trace_mask; /tmp/passn $1 $2 $3 $4 2>&1 | grep -v -iE 'warn|mesa'; [ -n "$5" ] && { cat $D/trace_0 > /tmp/fw.txt; echo 0 > $D/trace_mask; }; echo $o > $G
