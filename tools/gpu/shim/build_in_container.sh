set -e
TC=/mnt/ext1/rocknix/distribution/build.ROCKNIX-A133.aarch64/toolchain; export PATH=$TC/bin:$PATH
cd /mnt/ext1/rocknix/mesa-263; B=/mnt/ext1/rocknix/shim-263; cat > /mnt/ext1/rocknix/shim-native.ini <<X
[binaries]
c = 'gcc'
cpp = 'g++'
llvm-config = '$TC/bin/llvm-config'
pkg-config = '$TC/bin/pkg-config'
[built-in options]
c_args = ['-I$TC/include']
cpp_args = ['-I$TC/include']
c_link_args = ['-L$TC/lib', '-Wl,-rpath,$TC/lib']
cpp_link_args = ['-L$TC/lib', '-Wl,-rpath,$TC/lib']
X
export PKG_CONFIG_LIBDIR=$TC/lib/pkgconfig:$TC/share/pkgconfig PKG_CONFIG_SYSROOT_DIR=
[ -f $B/build.ninja ] || meson setup $B --native-file=/mnt/ext1/rocknix/shim-native.ini -Dbuildtype=debugoptimized -Dglvnd=disabled -Dgallium-drivers= -Dplatforms= -Dglx=disabled -Degl=disabled -Dgbm=disabled -Dopengl=false -Dgles1=disabled -Dgles2=disabled -Dvulkan-drivers=imagination -Dshared-llvm=disabled -Dtools=drm-shim -Dvideo-codecs= -Dbuild-tests=false -Dmesa-clc=enabled -Dprecomp-compiler=enabled -Dllvm=enabled 2>&1 | tail -15
ninja -j8 -C $B src/imagination/vulkan/libvulkan_powervr_mesa.so src/imagination/drm-shim/libpowervr_noop_drm_shim.so 2>&1 | grep -E 'error|FAILED|^\[[0-9]+/[0-9]+\] Linking.*powervr' | tail -12
ls -la $B/src/imagination/vulkan/*.so $B/src/imagination/drm-shim/*.so
