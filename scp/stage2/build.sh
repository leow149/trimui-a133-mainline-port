#!/bin/sh
# U-Boot tree with the A133 DRAM driver
set -e; U=${UBOOT:-/home/user/claude/trimui_a133_mainline_port/u-boot-2026.10}
or1k-elf-gcc -Os -std=gnu11 -ffreestanding -nostdlib -msoft-mul -msoft-div -ffunction-sections -Wl,--gc-sections -Wno-unused-function -Wall \
  -Iinc -I$U/arch/arm/include/asm/arch-sunxi -I$U/arch/arm/mach-sunxi crt0.S main.c $U/arch/arm/mach-sunxi/dram_timings/a133_lpddr4.c -T link.ld -o fw.elf -lgcc
or1k-elf-objcopy -O binary fw.elf fw.bin; or1k-elf-size fw.elf
python3 -c "import struct;d=open('fw.bin','rb').read();d+=bytes(-len(d)%4);open('fw.h','w').write('static const unsigned int prog[]={'+','.join('0x%08x'%x for x in struct.unpack('>%dI'%(len(d)//4),d))+'};\n')"
bad=$(or1k-elf-objdump -d fw.elf | grep -oE '\bl\.[a-z]+' | sort -u | grep -vxFf ../insns.txt || true)
[ -z "$bad" ] || { echo "instructions not known to work on the AR100: $bad"; rm -f fw.h; exit 1; }

# the version for TF-A
or1k-elf-gcc -DPRODUCTION -Os -std=gnu11 -ffreestanding -nostdlib -msoft-mul -msoft-div -ffunction-sections -Wl,--gc-sections -Wno-unused-function -Wno-unused-variable -Wall \
  -Iinc -I$U/arch/arm/include/asm/arch-sunxi -I$U/arch/arm/mach-sunxi crt0.S main.c $U/arch/arm/mach-sunxi/dram_timings/a133_lpddr4.c -T link.ld -o prod.elf -lgcc
or1k-elf-objcopy -O binary prod.elf prod.bin; or1k-elf-size prod.elf
bad=$(or1k-elf-objdump -d prod.elf | grep -oE '\bl\.[a-z]+' | sort -u | grep -vxFf ../insns.txt || true)
[ -z "$bad" ] || { echo "instructions not known to work on the AR100: $bad"; rm -f prod.bin; exit 1; }
python3 - <<'X'
import struct
d=open('prod.bin','rb').read(); d+=bytes(-len(d)%4); w=struct.unpack('>%dI'%(len(d)//4),d)
o='/* Generated from the AR100 firmware (scp/stage2) by its build.sh */\n\nstatic const uint32_t ar100_fw[] = {\n'
o+=''.join('\t'+' '.join('0x%08x,'%x for x in w[i:i+6])+'\n' for i in range(0,len(w),6))+'};\n'
open('sunxi_ar100_fw.h','w').write(o)
X
