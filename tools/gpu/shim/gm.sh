cd /tmp/g; while IFS= read -r -d "" l; do export "$l"; done < /proc/$(pidof emulationstation)/environ; export MESA_SHADER_CACHE_DISABLE=true
B="-b texture:duration=3 -b shading:shading=phong:duration=3 -b bump:bump-render=normals:duration=3 -b effect2d:kernel=1,1,1;1,1,1;1,1,1:duration=3 -b desktop:effect=blur:duration=3 -b desktop:effect=shadow:windows=4:duration=3 -b jellyfish:duration=3 -b refract:duration=3"
g() { timeout 48 glmark2-es2-wayland --off-screen -s 720x1280 $B 2>&1 | grep -E 'FPS|Unsupp|rror' | sed -E 's/^\[([a-z0-9]+)\] ([^ ]*).*FPS: ([0-9]+).*/\1 \2 \3/'; }
g > gm.$1.txt
