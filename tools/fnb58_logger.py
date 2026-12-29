#!/usr/bin/env python3
"""Continuous FNIRSI FNB-58 logger: open the meter ONCE and keep streaming.

Usage: fnb58_logger.py LOGFILE [/dev/hidrawN]
Appends one CSV line per second: unix_time,volts,milliamps,milliwatts,samples
Read it with tail/awk instead of re-opening the meter: repeatedly opening,
re-initialising and closing the meter (tools/fnb58_read.py in a loop) made its
OUT endpoint time out, after which usbhid reset it and it stayed dead until
replugged (2026-11-08, twice).

The time-out isn't understood: on 2026-12-27 it also hit a second start 20
minutes after the first logger had been stopped, and a first start about 12 s
after plugging in (a first start after about 19 s had worked). Since then the logger waits
until the meter has been connected for 20 s and sends the start commands one
at a time; the first try with that worked, which doesn't prove the cause.
To be careful,
leave the logger running for the whole session; a marker file refuses a second
start until the meter has been replugged (its USB device number changes then).

Protocol as in tools/fnb58_read.py. On a write error the logger logs it and
exits instead of retrying, so it never hammers a wedged meter.
"""
import glob, os, select, sys, time

def find_dev():
    for h in sorted(glob.glob("/sys/class/hidraw/hidraw*")):
        try:
            if "00002E3C:00005558" in open(h + "/device/uevent").read():
                return "/dev/" + os.path.basename(h)
        except OSError:
            pass
    sys.exit("FNB-58 not found")

def pkt(cmd, crc):
    return b"\x00" + bytes([0xAA, cmd]) + b"\x00" * 61 + bytes([crc])

def usb_dir(dev):
    d = os.path.realpath("/sys/class/hidraw/%s/device" % os.path.basename(dev))
    while d != "/" and not os.path.exists(d + "/devnum"):
        d = os.path.dirname(d)
    return d

def settle(dev, secs=20):
    """Wait until the meter has been connected for a while (its storage is probed first)."""
    f = usb_dir(dev) + "/power/connected_duration"
    while os.path.exists(f) and int(open(f).read()) < secs * 1000:
        time.sleep(0.5)

def once_per_plug(dev):
    d = usb_dir(dev)
    if d == "/":
        return
    boot = open("/proc/sys/kernel/random/boot_id").read().strip()
    key = "%s %s %s" % (boot, os.path.basename(d), open(d + "/devnum").read().strip())
    mark = os.path.expanduser("~/.cache/fnb58_logger.last")
    if os.path.exists(mark) and open(mark).read() == key:
        sys.exit("meter was already opened since it was plugged in: replug it first")
    os.makedirs(os.path.dirname(mark), exist_ok=True)
    with open(mark, "w") as f:
        f.write(key)

def main():
    logpath = sys.argv[1]
    dev = sys.argv[2] if len(sys.argv) > 2 else find_dev()
    once_per_plug(dev)
    log = open(logpath, "a", buffering=1)
    settle(dev)
    step = "open"
    fd = os.open(dev, os.O_RDWR)
    try:
        # one command at a time: read what the meter sends before the next one
        for c, k in ((0x81, 0x8E), (0x82, 0x96), (0x82, 0x96)):
            step = "init 0x%02x" % c
            os.write(fd, pkt(c, k))
            t, n = time.time(), 0
            while time.time() - t < 0.3:
                if select.select([fd], [], [], 0.05)[0]:
                    os.read(fd, 64)
                    n += 1
            log.write(f"# {time.time():.1f} {step} ok, {n} packets\n")
        step = "keepalive"
        next_keep = time.time()
        bucket_v, bucket_i = [], []
        bstart = time.time()
        while True:
            now = time.time()
            if now >= next_keep:
                os.write(fd, pkt(0x83, 0x9E))
                next_keep = now + 1
            r, _, _ = select.select([fd], [], [], 0.2)
            if r:
                d = os.read(fd, 64)
                if len(d) >= 62 and d[1] == 0x04:
                    for s in range(4):
                        o = 2 + 15 * s
                        bucket_v.append(int.from_bytes(d[o:o + 4], "little") / 1e5)
                        bucket_i.append(int.from_bytes(d[o + 4:o + 8], "little") / 1e5)
            if time.time() - bstart >= 1:
                if bucket_v:
                    v = sum(bucket_v) / len(bucket_v)
                    i = sum(bucket_i) / len(bucket_i) * 1000
                    log.write(f"{time.time():.1f},{v:.3f},{i:.1f},{v * i:.1f},{len(bucket_v)}\n")
                bucket_v, bucket_i = [], []
                bstart = time.time()
    except OSError as e:
        log.write(f"# {time.time():.1f} stopped at {step}: {e}\n")
        sys.exit(1)

if __name__ == "__main__":
    main()
