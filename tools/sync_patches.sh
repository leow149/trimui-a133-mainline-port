#!/bin/bash
# sync_patches.sh [--check]: export the patch series from the source trees, the only place where they are edited,
# to patches/ here and to the ROCKNIX fork. --check only reports differences (exit status 1).
# Trees and fork: LINUX, UBOOT, TFA, MESA, FORK (defaults below); a missing fork is skipped.
set -euo pipefail
TOP=$(cd "$(dirname "$0")/.." && pwd)
LINUX=${LINUX:-$TOP/linux-r4}; UBOOT=${UBOOT:-$TOP/u-boot}; TFA=${TFA:-$TOP/arm-trusted-firmware}
MESA=${MESA:-$TOP/../rocknix_a133_port/mesa-r4}; FORK=${FORK:-$TOP/../rocknix_a133_port/distribution}
CHECK=0; [ "${1:-}" = --check ] && CHECK=1
RX=$FORK/projects/ROCKNIX
# name | tree | base (see README.md) | directory in the fork
SERIES="linux|$LINUX|v7.3.4|$RX/devices/A133/patches/linux
u-boot|$UBOOT|6073c36b2c8d39afe3ecc789b281667a3ddebc70|$RX/devices/A133/packages/u-boot/patches
tf-a|$TFA|6a164dd|$RX/packages/tools/atf/patches/A133
mesa|$MESA|01bab9302a6bf0a082c7ba8c49d74427cf10b0cf|$RX/packages/graphics/mesa/patches/A133"
TMP=$(mktemp -d); trap 'rm -rf "$TMP"' EXIT; bad=0

sync() { # name, target directory
  local f n=0
  for f in "$TMP/$1"/*.patch; do cmp -s "$f" "$2/${f##*/}" || n=$((n+1)); done
  # 09xx patches belong to ROCKNIX only
  for f in "$2"/0[0-8]*.patch; do [ -e "$f" ] && [ ! -e "$TMP/$1/${f##*/}" ] && n=$((n+1)); done
  if [ $n = 0 ]; then echo "$1: up to date in $2"; return; fi
  if [ $CHECK = 1 ]; then echo "$1: $n patches differ in $2"; bad=1; return; fi
  rm -f "$2"/0[0-8]*.patch; cp "$TMP/$1"/*.patch "$2/"; echo "$1: $(ls "$TMP/$1" | wc -l) patches written to $2"
}

while IFS='|' read -r name tree base fork; do
  [ -z "$(git -C "$tree" status --porcelain -uno)" ] || { echo "$tree has uncommitted changes" >&2; exit 2; }
  git -C "$tree" format-patch -q -N --zero-commit --no-signature --abbrev=12 -o "$TMP/$name" "$base..HEAD"
  sync "$name" "$TOP/patches/$name"
  if [ -d "$fork" ]; then sync "$name" "$fork"; fi
done <<< "$SERIES"

# single files: here | in the fork (this repository is the master)
while IFS='|' read -r a b; do
  [ -d "$RX" ] || break
  if cmp -s "$TOP/$a" "$RX/$b"; then echo "$a: up to date"
  elif [ $CHECK = 1 ]; then echo "$a differs"; bad=1
  else cp "$TOP/$a" "$RX/$b"; echo "$a: copied"; fi
done <<< "tools/bt/xr829_bt_up.c|devices/A133/packages/xr829-bt/sources/xr829_bt_up.c
tools/wifi/patch-xr829-mfp-ba.py|devices/A133/packages/a133-firmware/sources/patch-xr829-mfp-ba.py
tools/wifi/patch-xr829-mfp-ba.S|devices/A133/packages/a133-firmware/sources/patch-xr829-mfp-ba.S"
exit $bad
