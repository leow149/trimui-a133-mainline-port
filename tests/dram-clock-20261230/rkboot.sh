# rkboot.sh FILE: on ROCKNIX, writes a bootloader to the card it runs from (8 KiB), after a backup, and reads it back
f=$1; p=$(awk '$2 == "/storage" {print $1}' /proc/mounts); d=${p%p2}
case $p in /dev/mmcblk[0-9]p2) ;; *) echo "odd device $p"; exit 1;; esac
[ "$(cat /sys/block/${d#/dev/}/device/type)" = SD ] && [ ! -e ${d}boot0 ] || { echo "$d is not the SD card"; exit 1; }
[ "$(dd if=$f bs=1 skip=4 count=8 2>/dev/null)" = eGON.BT0 ] && [ "$(dd if=$d bs=1 skip=8196 count=8 2>/dev/null)" = eGON.BT0 ] || { echo "no bootloader in the file or on the card"; exit 1; }
n=$(stat -c %s $f); [ $n -le 1040384 ] || { echo "too big"; exit 1; }
[ -e /storage/bootloader.before ] || { dd if=$d of=/storage/bootloader.before bs=8k skip=1 count=127 2>/dev/null; sync; }
dd if=$f of=$d bs=8k seek=1 conv=notrunc,fsync 2>/dev/null; echo 3 > /proc/sys/vm/drop_caches
[ "$(dd if=$d bs=8k skip=1 count=127 2>/dev/null | head -c $n | sha256sum)" = "$(sha256sum < $f)" ] && echo "written and verified on $d"
