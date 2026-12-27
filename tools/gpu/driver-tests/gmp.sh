# gmp.sh SCENE...: each scene alternating between installed and new driver, three times; prints all results
cd /tmp/g; while IFS= read -r -d "" l; do export "$l"; done < /proc/$(pidof emulationstation)/environ; export MESA_SHADER_CACHE_DISABLE=true
N="VK_ICD_FILENAMES=/tmp/g/dev.json VK_DRIVER_FILES=/tmp/g/dev.json"
for b in "$@"; do o=; n=; for i in 1 2 3; do for d in A=1 "$N"; do
f=$(env $d timeout 12 glmark2-es2-wayland --off-screen -s 720x1280 -b $b:duration=1.5 2>&1 | grep -oE "FPS: [0-9]+" | head -1 | cut -c6-)
[ "$d" = A=1 ] && o="$o $f" || n="$n $f"; done; done; echo "$b | $o | $n"; done
