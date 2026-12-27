#!/bin/bash
# run.sh PRINT ARGS...: vkpass on the no-op GPU
cd $(dirname $0); p=$1; shift; LD_LIBRARY_PATH=lib LD_PRELOAD=$PWD/lib/libpowervr_noop_drm_shim.so PVR_SHIM_DEVICE_BVNC=22.102.54.38 PVR_I_WANT_A_BROKEN_VULKAN_DRIVER=1 MESA_SHADER_CACHE_DISABLE=true VK_ICD_FILENAMES=$PWD/icd.json PCO_DEBUG_PRINT=$p timeout 30 ${BIN:-./vkpass} "$@" 2>&1
