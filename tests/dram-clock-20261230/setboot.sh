#!/bin/bash
# setboot.sh FILE (as root on the Debian card): writes a bootloader to the card it runs from, after a backup, and reads it back
set -euo pipefail; f=$1; root=$(findmnt -no SOURCE /); d=/dev/$(lsblk -no PKNAME $root); here=$(dirname "$0")
[ "$(blkid -s LABEL -o value $root)" = a133root ] || { echo "not the Debian card"; exit 1; }; case $d in /dev/mmcblk[0-9]) ;; *) echo "odd device $d"; exit 1;; esac
[ ! -e ${d}boot0 ] || { echo "$d is the eMMC"; exit 1; }
[ "$(dd if=$f bs=1 skip=4 count=8 status=none)" = eGON.BT0 ] && [ $(stat -c %s $f) -lt 1040384 ]; [ "$(dd if=$d bs=1 skip=8196 count=8 status=none)" = eGON.BT0 ] || { echo "no bootloader at 8 KiB"; exit 1; }
[ -e $here/before.bin ] || dd if=$d of=$here/before.bin bs=8k skip=1 count=127 status=none; dd if=$f of=$d bs=8k seek=1 conv=notrunc,fsync status=none; echo 3 > /proc/sys/vm/drop_caches
dd if=$d bs=8k skip=1 count=127 status=none | cmp -n $(stat -c %s $f) - $f && echo "written and verified on $d"
