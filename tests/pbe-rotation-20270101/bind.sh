mount --bind /tmp/rot/rot.so /usr/lib/libvulkan_powervr_mesa.so
for d in /usr/lib /storage/roms/ports/brotato/plain; do for f in libgallium-26.3.3.so libEGL_mesa.so.0.0.0; do [ -e $d/$f ] && mount --bind /tmp/rot/$f $d/$f; done; done; true
