#!/bin/bash
# dv.sh PCO_DEBUG CMD...: run a test in /tmp/g with the new driver ("old" as first argument: the installed one)
D="$X VK_ICD_FILENAMES=/tmp/g/dev.json VK_DRIVER_FILES=/tmp/g/dev.json PCO_DEBUG=$1"; [ "$1" = old ] && D="VK_ICD_FILENAMES=/tmp/g/old.json VK_DRIVER_FILES=/tmp/g/old.json"; shift
ssh rocknix "cd /tmp/g; set -a; . ./env.txt; set +a; export EGL_PLATFORM=surfaceless MESA_SHADER_CACHE_DISABLE=true $D; timeout 55 $* 2>${ERR:-/dev/null}"
