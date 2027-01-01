#!/bin/bash
# tl.sh KWINFILE:ROUTE...  records the Wayland messages of one N64 run per case
J=/home/user/.claude/jobs/12ddf943/tmp; export PERFKIT_HOST=root@169.254.170.2; H=$PERFKIT_HOST; cd /home/user/claude/trimui_a133_mainline_port/tools/perfkit; last=
for c in "$@"; do f=${c%%:*}; r=${c##*:}
 if [ "$f" != "$last" ]; then ssh $H "mkdir -p /run/systemd/system/kwin.service.d; printf '[Service]\nBindReadOnlyPaths=/tmp/rot/$f:/usr/lib/libkwin.so.6.8.3\n' > /run/systemd/system/kwin.service.d/test.conf; systemctl daemon-reload; systemctl restart kwin; sleep 12; sha256sum /proc/\$(pgrep -o -x kwin_wayland)/root/usr/lib/libkwin.so.6.8.3 | cut -c1-8; systemctl show-environment | grep -c MESA_LOADER"; last=$f; fi
 v=; [ $r = new ] && v="export MESA_LOADER_DRIVER_OVERRIDE=zink; "
 D="export MESA_LOADER_DRIVER_OVERRIDE=zink; mount --bind /tmp/rot/rot.so /usr/lib/libvulkan_powervr_mesa.so; "
 K="export MESA_LOADER_DRIVER_OVERRIDE=zink; mount --bind /tmp/rot/libgallium-26.3.3.so /usr/lib/libgallium-26.3.3.so; mount --bind /tmp/rot/libEGL_mesa.so.0.0.0 /usr/lib/libEGL_mesa.so.0.0.0; "
 case $r in ord0) v=$K;; ord1) v="$K export KOPPER_TEST_FLUSH_FIRST=true; ";; drv) v=$D;; more) v="$D export WSI_TEST_MORE_IMAGES=${MORE:-2}; ";; impl) v="$D export WSI_TEST_IMPLICIT=1; ";; esac
 o=$(timeout 200 ./perfkit run -l tl-$f-$r -n 1 -s 20 -g schedutil -p "export WAYLAND_DEBUG=1; $v" ${G:-rogue} 2>&1) || { echo "STOP $c"; echo "$o" | tail -4; exit 1; }
 echo "$c $(echo "$o" | tail -1 | cut -c1-112)"; ssh $H 'sed -E "s/\x1b\[[0-9;]*m//g" /var/log/exec.log | grep -aE "ROTT|trace|surface#|callback#|feedback#|syncobj_surface|release" | gzip' > $J/tl-$f-$r.gz
done; ls -la $J/tl-*.gz | awk '{print $5,$9}'; echo finished
