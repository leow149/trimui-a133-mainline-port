export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 MESA_SHADER_CACHE_DISABLE=true; mount --bind /tmp/f16/probe.so /usr/lib/libvulkan_powervr_mesa.so
for t in $@; do echo "$t $(PCO_SOP_TEST=$t timeout 10 /tmp/f16/soptest /tmp/f16/x.raw 2>/dev/null | sed 's/.*pixels \([0-9a-f]*\).*/\1/')"; done
