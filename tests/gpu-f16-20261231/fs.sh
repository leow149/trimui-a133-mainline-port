# fs.sh SO "ENV..." FRAG...: on ROCKNIX in /tmp/f16 (own mount namespace)
so=$1; e=$2; shift 2; mount --bind /tmp/f16/$so /usr/lib/libvulkan_powervr_mesa.so; export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 MESA_SHADER_CACHE_DISABLE=true $e
for f in $@; do timeout 20 /tmp/f16/fstest /tmp/f16/$f.$T.raw /tmp/f16/$f.frag 2>&1 | grep -v WARN; done
