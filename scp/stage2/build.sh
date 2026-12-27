#!/bin/sh
# U-Boot tree with the A133 DRAM driver
set -e; U=${UBOOT:-/home/user/claude/trimui_a133_mainline_port/u-boot-2026.10}
or1k-elf-gcc -Os -std=gnu11 -ffreestanding -nostdlib -msoft-mul -msoft-div -ffunction-sections -Wl,--gc-sections -Wno-unused-function -Wall \
  -Iinc -I$U/arch/arm/include/asm/arch-sunxi -I$U/arch/arm/mach-sunxi crt0.S main.c $U/arch/arm/mach-sunxi/dram_timings/a133_lpddr4.c -T link.ld -o fw.elf -lgcc
or1k-elf-objcopy -O binary fw.elf fw.bin; or1k-elf-size fw.elf
python3 -c "import struct;d=open('fw.bin','rb').read();d+=bytes(-len(d)%4);open('fw.h','w').write('static const unsigned int prog[]={'+','.join('0x%08x'%x for x in struct.unpack('>%dI'%(len(d)//4),d))+'};\n')"
bad=$(or1k-elf-objdump -d fw.elf | grep -oE '\bl\.[a-z]+' | sort -u | grep -vxFf ../insns.txt || true)
[ -z "$bad" ] || { echo "instructions not known to work on the AR100: $bad"; rm -f fw.h; exit 1; }
