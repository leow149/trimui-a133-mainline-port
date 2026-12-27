#!/bin/bash
# fz.sh LIBDIR FROM TO [THREADS]: compile the generated shaders with the simulator driver in LIBDIR
# (asanlib: AddressSanitizer, tsanlib: ThreadSanitizer); fails if that driver isn't the one loaded
cd $(dirname $0); L=$1; P=$PWD/$L/libpowervr_noop_drm_shim.so
case $L in asanlib) P="/usr/lib/libasan.so.8 $P";; tsanlib) P="/usr/lib/libtsan.so.2 $P";; esac
echo "{\"file_format_version\":\"1.0.0\",\"ICD\":{\"library_path\":\"$PWD/$L/libvulkan_powervr_mesa.so\",\"api_version\":\"1.2.0\"}}" > icd-$L.json
export TSAN_OPTIONS="halt_on_error=0 history_size=4 symbolize=0" ASAN_OPTIONS=detect_leaks=0:abort_on_error=0 LD_LIBRARY_PATH=lib PVR_SHIM_DEVICE_BVNC=22.102.54.38 PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 PVR_VERIFY=1 MESA_SHADER_CACHE_DIR=${CD:-$PWD/vcache} VK_ICD_FILENAMES=$PWD/icd-$L.json VK_DRIVER_FILES=$PWD/icd-$L.json
LD_PRELOAD="$P" timeout ${TMO:-100} ./vkfuzz $2 $3 $4
