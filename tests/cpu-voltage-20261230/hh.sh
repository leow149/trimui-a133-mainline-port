exec ssh -o HostKeyAlias=169.254.170.2 -o ConnectTimeout=5 -o ServerAliveInterval=3 -o ServerAliveCountMax=3 root@192.168.1.185 "$@"
