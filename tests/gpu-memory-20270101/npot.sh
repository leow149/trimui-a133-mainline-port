# npot.sh pic|speed [ENV...]: on the handheld in /tmp/gm, own mount namespace
[ "$STOCK" ] || mount --bind /tmp/gm/mem.so /usr/lib/libvulkan_powervr_mesa.so; m=$1; shift
export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 MESA_SHADER_CACHE_DISABLE=true "$@" X=1
timeout 100 /tmp/gm/npot $m $STEP 2>/tmp/gm/err
