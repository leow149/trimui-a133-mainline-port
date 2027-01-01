#!/bin/bash
# separates: KWin file (orig/patched) and Brotato having run before in the same KWin session
J=/home/user/.claude/jobs/12ddf943/tmp; H=root@169.254.170.2; export S=20
kw() { ssh $H "printf '[Service]\nBindReadOnlyPaths=/tmp/rot/$1:/usr/lib/libkwin.so.6.8.3\n' > /run/systemd/system/kwin.service.d/test.conf; systemctl daemon-reload; systemctl restart kwin; sleep 12; sha256sum /proc/\$(pgrep -o -x kwin_wayland)/root/usr/lib/libkwin.so.6.8.3 | cut -c1-8"; }
mn() { if [ "$1" = 1 ]; then ssh $H "printf '[Service]\nBindReadOnlyPaths=/tmp/rot/rot.so:/usr/lib/libvulkan_powervr_mesa.so\nEnvironment=MESA_LOADER_DRIVER_OVERRIDE=zink\n' > /run/systemd/system/essway.service.d/test.conf"; else ssh $H 'rm -f /run/systemd/system/essway.service.d/test.conf; systemctl unset-environment MESA_LOADER_DRIVER_OVERRIDE'; fi; }
br() { ssh $H 'cd /tmp/rot; bash brot.sh auto 52; sleep 46; grep -o "Project FPS: [0-9]*" b.auto | tail -1; systemctl stop brot-test 2>/dev/null; systemctl start essway; sleep 6'; }
for c in "$@"; do f=${c%%+*}; echo "== $c"; case $c in *+m*) mn 1;; *) mn 0;; esac; kw $f; case $c in *+b*) br;; esac; $J/ra.sh rogue app | head -1 | cut -c1-115; done; mn 0; echo done
