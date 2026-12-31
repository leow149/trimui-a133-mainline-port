# pics.sh OUT "ENV" SO TEST...: on ROCKNIX, in its own mount namespace; SO "-" is the installed driver
d=$1; e=$2; so=$3; shift 3; cd /tmp/f16; mkdir -p $d; [ $so = - ] || mount --bind /tmp/f16/$so /usr/lib/libvulkan_powervr_mesa.so
export EGL_PLATFORM=surfaceless PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 MESA_SHADER_CACHE_DISABLE=true $e
for t in $@; do case $t in rnd|min) timeout 60 ./many $d/$t $t/*.frag 2>&1 | grep -v 'WARN\|warning' | sort | uniq -c | head -5;; *) timeout 50 bin/$t $d/$t 2>&1 | head -c 200000 > $d/$t.txt; echo "$t exit $(grep -c Unsupported $d/$t.txt)";; esac; done
