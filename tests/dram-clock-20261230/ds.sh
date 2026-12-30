# ds.sh CMD: as root on the Debian card (sudo, or the serial console's root shell)
exec "$(dirname "$0")/../../../a133-debian/scripts/dssh" "sudo -n bash -c $(printf %q "$1")"
