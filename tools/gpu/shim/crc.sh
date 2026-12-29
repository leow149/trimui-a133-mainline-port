cd /tmp/g; pid=$(pidof emulationstation | cut -d' ' -f1); tr '\0' '\n' < /proc/$pid/environ | grep -E '^(MESA|GALLIUM|PVR|LIBGL|VK_|ZINK|XDG_RUNTIME|EGL|__GLX)' > env.txt; cat env.txt | grep -v XDG
set -a; . ./env.txt; set +a; export EGL_PLATFORM=surfaceless MESA_SHADER_CACHE_DISABLE=true
J=$(ls /usr/share/vulkan/icd.d/*powervr* | head -1); sed 's#"library_path": *"[^"]*"#"library_path": "/tmp/g/dev.so"#' $J > dev.json; cat dev.json | grep library
r() { n=$1; shift; env "$@" timeout 50 ./glcrc $n.bin > $n.txt 2>&1; echo "$n rc $? $(head -1 $n.txt)"; }
r old A=1; r nopair VK_ICD_FILENAMES=/tmp/g/dev.json VK_DRIVER_FILES=/tmp/g/dev.json PCO_DEBUG=no_pairs; r new VK_ICD_FILENAMES=/tmp/g/dev.json VK_DRIVER_FILES=/tmp/g/dev.json
paste2() { awk 'FNR==1{f++} /^ *[0-9]+ [0-9a-f]+ /{h[f,$1]=$2;t[f,$1]=$3;if($1>m)m=$1;e[f,$1]=$6} END{for(k=0;k<=m;k++)printf "%2d %s %s %s  %6s %6s %6s %s\n",k,h[1,k],((h[2,k] "")==(h[1,k] "")?"same":"DIFF"),((h[3,k] "")==(h[1,k] "")?"same":"DIFF"),t[1,k],t[2,k],t[3,k],e[3,k]}' old.txt nopair.txt new.txt; }
paste2; cmp old.bin nopair.bin && cmp old.bin new.bin && echo pictures identical; dmesg | grep -iE 'powervr|pvr' | tail -4
