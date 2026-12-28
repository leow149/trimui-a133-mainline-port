R=/mnt/ext1/rocknix; T=$R/distribution/build.ROCKNIX-A133.aarch64/toolchain; export PATH=$R/mesa-263-cfg/bin:$T/bin:$PATH; cd $R/rot
export PKG_CONFIG_PATH= PKG_CONFIG_LIBDIR=$T/aarch64-rocknix-linux-gnu/sysroot/usr/lib/pkgconfig:$T/aarch64-rocknix-linux-gnu/sysroot/usr/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=$T/aarch64-rocknix-linux-gnu/sysroot
export LDFLAGS=-ludev
[ -f sdlb/build.ninja ] || cmake -G Ninja -S sdlsrc -B sdlb -DCMAKE_TOOLCHAIN_FILE=$T/etc/cmake-aarch64-rocknix-linux-gnu.conf -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr -DSDL_OPENGL=OFF -DSDL_OPENGLES=ON -DSDL_KMSDRM=ON -DSDL_VULKAN=ON -DSDL_WAYLAND=ON -DSDL_WAYLAND_SHARED=ON -DSDL_X11=OFF -DSDL_STATIC=OFF -DSDL_TEST=OFF -DSDL_RPATH=OFF -DSDL_CLOCK_GETTIME=OFF -DSDL_PIPEWIRE=ON -DSDL_PULSEAUDIO=ON -DSDL_ALSA=ON > sdlb.log 2>&1 || tail -20 sdlb.log
nice ninja -j16 -C sdlb 2>&1 | grep -E "error|warning: (unused|impl)|FAILED|ninja:" | head -20; ls -la sdlb/libSDL2-2.0.so.0*
aarch64-rocknix-linux-gnu-gcc -O2 -shared -fPIC -o libdrastouch.so libdrastouch.c -ldl 2>&1 | grep -E "error|warning"; ls -la libdrastouch.so
