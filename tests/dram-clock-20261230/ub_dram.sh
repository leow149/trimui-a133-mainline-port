# ub_dram.sh: U-Boot with two DRAM clocks, in copies outside the ROCKNIX build tree, with the ROCKNIX toolchain
set -e; D=/mnt/ext1/rocknix/distribution; B=$D/build.ROCKNIX-A133.aarch64; O=$D/.ubtest; TC=$B/toolchain
cd $O; for c in 792 696; do ( cd $c; export PATH=$TC/bin:$PATH ARCH=arm CROSS_COMPILE=$TC/bin/aarch64-rocknix-linux-gnu- LDFLAGS= _python_sysroot=$TC _python_prefix=/ _python_exec_prefix=/
H="HOSTCC=$TC/bin/host-gcc HOSTSTRIP=true CONFIG_MKIMAGE_DTC_PATH=scripts/dtc/dtc"; HL="-Wl,-rpath,$TC/lib -L$TC/lib"
make mrproper; make $H HOSTCFLAGS="-I$TC/include" HOSTLDFLAGS="$HL" trimui-smartpro_defconfig; scripts/config --file .config --disable TOOLS_MKEFICAPSULE --set-val DRAM_CLK $c; make $H HOSTCFLAGS="-I$TC/include" HOSTLDFLAGS="$HL" olddefconfig
SOURCE_DATE_EPOCH=1798600000 make -j6 $H HOSTCFLAGS="-I$TC/include" HOSTLDFLAGS="$HL" BL31=$TC/aarch64-rocknix-linux-gnu/sysroot/usr/share/atf/bl31.bin ) > $c.log 2>&1 & done; wait
