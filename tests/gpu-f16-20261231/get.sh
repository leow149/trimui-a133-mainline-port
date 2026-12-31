# get.sh DIR...: fetch pictures compressed
ssh root@169.254.170.2 "cd /tmp/f16; tar cf - $* | gzip -1; rm -rf $*" | tar xzf - -C "$(dirname "$0")/pic"
