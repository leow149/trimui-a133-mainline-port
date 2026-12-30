# mb.sh MHZ...: GPU and CPU memory rates at each MBUS clock, everything else fixed (GPU 696 MHz 0.90 V, CPU 1.8 GHz, DRAM 792 MHz)
export PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 EGL_PLATFORM=surfaceless; G=/sys/devices/system/cpu/cpufreq/policy0/scaling_governor; M=/sys/module/gvtest/parameters/mbus; echo performance > $G
for f in "$@"; do sync; echo $f > $M; [ $(cat $M) = ${f}000000 ] || { echo "mbus not set"; break; }; n=$(dmesg | wc -l); /tmp/glbench > /tmp/b 2>&1; /tmp/membw >> /tmp/b; /tmp/glpass 2>/dev/null | awk '/^2048x2048/{printf "%-22s %9.2f MB/s     (tile write)\n", "gpu picture write", 2048*2048*4/$(NF-3)/1000}' >> /tmp/b
timeout 20 /tmp/gpuload 3 /tmp/ref.bin 2>&1 | grep -vE 'WARN|MESA' | cut -c1-60 | sed 's/^/# load: /' > /tmp/c
echo "## $f MHz temp $(cat /sys/class/thermal/thermal_zone1/temp) new kernel messages $(($(dmesg | wc -l) - n))"; grep '/s' /tmp/b; done; echo 528 > $M; echo schedutil > $G; cat /tmp/c
