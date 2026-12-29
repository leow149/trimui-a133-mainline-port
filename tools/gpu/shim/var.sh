# all 50 pictures against the installed driver, then times, for each variant
cd /tmp/g; set -a; . ./env.txt; set +a; export EGL_PLATFORM=surfaceless MESA_SHADER_CACHE_DISABLE=true
N="VK_ICD_FILENAMES=/tmp/g/dev.json VK_DRIVER_FILES=/tmp/g/dev.json"
[ -s ref.bin ] || timeout 50 ./glcrc ref.bin > ref.txt 2>&1
for v in ${*:-no_pixout_prop none no_ditr_fence}; do env $N PCO_DEBUG=$v timeout 40 ./glcrc v.bin > v.txt 2>&1; r=$?; cmp ref.bin v.bin >/dev/null 2>&1 && c=IDENTICAL || c="DIFFERENT $(cmp ref.bin v.bin 2>&1 | head -1)"; echo "== $v rc $r pictures $c size $(stat -c %s v.bin)"
env $N PCO_DEBUG=$v timeout 14 ./glcmp 2>&1 | grep ms; done; dmesg | grep -iE 'powervr|pvr' | tail -3
