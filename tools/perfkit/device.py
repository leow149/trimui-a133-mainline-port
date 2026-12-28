#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""device.py JOB.json: runs one scenario on the handheld, called by perfkit through a systemd unit.
The game runs in its own mount namespace: writes to /storage/roms and /storage/.config go to RAM and are
dropped afterwards, so saves and settings stay as they are. The speaker is muted, the sound is recorded."""
import fcntl, glob, json, os, re, signal, struct, subprocess, sys, threading, time

W = "/tmp/perfkit"
CF = "/sys/devices/system/cpu/cpufreq/policy0/"
GAMES = "retroarch retroarch32 drastic PPSSPPSDL ppsspp duckstation-sa duckstation-qt mupen64plus dsperate melonDS".split()
KEYS = dict(south=304, east=305, north=307, west=308, l1=310, r1=311, select=314, start=315, mode=316,
            up=544, down=545, left=546, right=547)
STICK = dict(lx=0, ly=1, rx=3, ry=4)


def rd(p, d=""):
    try:
        with open(p) as f:
            return f.read()
    except OSError:
        return d


def sh(c, **k):
    return subprocess.run(["bash", "-c", c], capture_output=True, text=True, **k).stdout


def now():
    return time.clock_gettime(time.CLOCK_MONOTONIC)


def pids(names):
    r = []
    for p in glob.glob("/proc/[0-9]*/comm"):
        if rd(p).strip() in [n[:15] for n in names]:
            r.append(int(p.split("/")[2]))
    return r


class Pad:
    """A virtual copy of the gamepad. The game's namespace gets it in place of the real one: the driver of the real
    one polls the buttons and would release a simulated press after a few ms. It also keeps real presses out."""

    def __init__(self):
        self.real = next(d for d in glob.glob("/sys/class/input/event*") if "Gamepad" in rd(d + "/device/name"))
        src = os.open("/dev/input/" + os.path.basename(self.real), os.O_RDONLY); ident = bytearray(8); fcntl.ioctl(src, 0x80084502, ident)
        bits = lambda k: [n for w, x in enumerate(reversed(rd(self.real + "/device/capabilities/" + k).split())) for n in range(w * 64, w * 64 + 64) if int(x, 16) >> (n % 64) & 1]
        self.abs = {}; self.fd = u = os.open("/dev/uinput", os.O_RDWR)
        fcntl.ioctl(u, 0x40045564, 1); fcntl.ioctl(u, 0x40045564, 3)
        for k in bits("key"): fcntl.ioctl(u, 0x40045565, k)
        for a in bits("abs"):
            b = bytearray(24); fcntl.ioctl(src, 0x80184540 + a, b); v = list(struct.unpack("6i", b)); v[0] = (v[1] + v[2] + 1) // 2; self.abs[a] = v
            fcntl.ioctl(u, 0x40045567, a); fcntl.ioctl(u, 0x401C5504, struct.pack("HH6i", a, 0, *v))
        fcntl.ioctl(u, 0x405C5503, bytes(ident) + rd(self.real + "/device/name").strip().encode().ljust(80, b"\0") + bytes(4))
        fcntl.ioctl(u, 0x5501); n = bytearray(32); fcntl.ioctl(u, 0x8020552C, n); time.sleep(2)
        self.nodes = [os.path.basename(p) for p in glob.glob("/sys/class/input/%s/*" % n.split(b"\0")[0].decode()) if re.match(r"(event|js)\d", os.path.basename(p))]

    def hide(self):
        """Shell code for the namespace: a /dev/input where the copy has the place of the real gamepad"""
        real = {re.sub(r"\d", "", n): n for n in [os.path.basename(self.real)] + [os.path.basename(p) for p in glob.glob(self.real + "/device/js*")]}
        copy = {re.sub(r"\d", "", n): n for n in self.nodes}; c = "mount -t tmpfs none /dev/input || exit 96; "
        for p in glob.glob("/dev/input/event*") + glob.glob("/dev/input/js*"):
            n = os.path.basename(p); k = re.sub(r"\d", "", n)
            if n in self.nodes: continue
            st = os.stat("/dev/input/" + (copy[k] if real.get(k) == n and k in copy else n)).st_rdev
            c += "mknod -m 660 /dev/input/%s c %d %d; " % (n, os.major(st), os.minor(st))
        return c

    def ev(self, t, c, v):
        os.write(self.fd, struct.pack("qqHHi", 0, 0, t, c, v) + struct.pack("qqHHi", 0, 0, 0, 0, 0))

    def press(self, what, dur):
        """what: button, direction or stick such as "ly-" / "lx+"; several with "&" """
        up = []
        for w in what.split("&"):
            if w in KEYS:
                self.ev(1, KEYS[w], 1); up.append((1, KEYS[w], 0))
            else:
                c = STICK[w[:2]]; v = self.abs[c]
                self.ev(3, c, v[2] if w[2] == "+" else v[1]); up.append((3, c, v[0]))
        time.sleep(dur)
        for u in up:
            self.ev(*u)


def counters():
    """Counters whose difference over the measurement is of interest"""
    c = {}
    for l in rd("/proc/stat").split("\n"):
        f = l.split()
        if f and re.match(r"cpu\d", f[0]):
            v = list(map(int, f[1:9])); c[f[0]] = [sum(v), v[3] + v[4]]
        elif f and f[0] == "ctxt":
            c["ctxt"] = int(f[1])
    c["freq"] = {a: int(b) for a, b in (l.split() for l in rd(CF + "stats/time_in_state").splitlines())}
    c["freq_changes"] = int(rd(CF + "stats/total_trans", "0"))
    for l in rd("/proc/interrupts").splitlines():
        if "i2c" in l:
            c["i2c_irq"] = c.get("i2c_irq", 0) + sum(int(x) for x in l.split()[1:5])
    for k in "cpu", "memory", "io":
        m = re.search(r"some.*total=(\d+)", rd("/proc/pressure/" + k)); c["psi_" + k] = int(m[1]) if m else 0
    for k in "pgmajfault", "pswpin":
        m = re.search(r"^%s (\d+)" % k, rd("/proc/vmstat"), re.M); c[k] = int(m[1]) if m else 0
    return c


def temps():
    return {rd(z + "/type").strip(): int(rd(z + "/temp", "0")) / 1000 for z in glob.glob("/sys/class/thermal/thermal_zone*")}


def audio_errors():
    e = {}
    for l in sh("timeout 6 pw-top -b -n 2").splitlines():
        f = l.split()
        if len(f) > 9 and f[0] == "R" and f[8].isdigit():
            e[f[-1]] = int(f[8])
    return e


def shot(name):
    subprocess.run(["timeout", "15", "kwin-screenshot", "%s/out/%s.png" % (W, name)], capture_output=True)


def main():
    job = json.load(open(sys.argv[1])); out = W + "/out"; res = {"job": job, "samples": [], "marks": []}
    if pids(GAMES):
        sys.exit("a game is running")
    limit = time.time() + job.get("cool_secs", 60)
    subprocess.run(["systemctl", "stop", "essway"])
    subprocess.run(["pactl", "set-sink-mute", "@DEFAULT_SINK@", "1"])
    while max(temps().values()) > job.get("cool_to", 55) and time.time() < limit:
        time.sleep(1)
    rom = sorted(glob.glob(job["rom"]))
    if not rom:
        sys.exit("no such game: " + job["rom"])
    res["env"] = dict(kernel=rd("/proc/version").strip(), governor=rd(CF + "scaling_governor").strip(), max_khz=rd(CF + "scaling_max_freq").strip(),
                      usb=[rd(p).strip() for p in glob.glob("/sys/class/power_supply/*/online")],
                      battery=[rd(p).strip() for p in glob.glob("/sys/class/power_supply/*/capacity")], start_temps=temps(),
                      os=sh(". /etc/os-release; echo $OS_VERSION").strip(), rom=os.path.basename(rom[0]))
    pad = Pad(); dm0 = len(sh("dmesg").splitlines())
    ovl = "".join("mkdir -p {w}/ov/{n}/u {w}/ov/{n}/w; mount -t overlay ov -o lowerdir={d},upperdir={w}/ov/{n}/u,workdir={w}/ov/{n}/w {d} || exit 97; ".format(w=W, n=n, d=d)
                  for n, d in (("roms", "/storage/roms"), ("config", "/storage/.config")))
    # the size limit keeps a runaway game from filling the memory
    ovl = "mkdir -p {w}/ov; mount -t tmpfs -o size=200M ovt {w}/ov || exit 97; ".format(w=W) + ovl
    # Start every run without saves. Only if both layers are really there, the files below are the user's!
    ovl = pad.hide() + ovl + """for d in /storage/roms /storage/.config; do awk -v d=$d '$2==d{t=$3}END{exit t!="overlay"}' /proc/self/mounts || exit 98; done
mount -t tmpfs none /storage/roms/savestates || exit 98
find /storage/roms/%s -maxdepth 1 -type f \\( -name '*.srm' -o -name '*.sav' -o -name '*.dsv' -o -name '*.dss' -o -name '*.mcd' -o -name '*.state*' \\) -delete
if [ -d /storage/roms/psp/PSP/SAVEDATA ]; then mount -t tmpfs none /storage/roms/psp/PSP/SAVEDATA || exit 98; fi
""" % job["system"] + job.get("pre", "") + "\n"
    t0 = now()
    game = subprocess.Popen(["unshare", "-m", "bash", "-c", ovl + 'exec /usr/bin/runemu.sh "$@"', "x", rom[0], "-P" + job["system"],
                             "--core=" + job["core"], "--emulator=" + job["emulator"], "--controllers="],
                            stdout=open(out + "/game.log", "w"), stderr=subprocess.STDOUT, start_new_session=True)
    total = job["warmup"] + job["secs"]
    vb = subprocess.Popen([W + "/vbmon", str(total + 30), out + "/vb.txt"])
    res["t0"] = t0; stop = threading.Event()

    def at(t):
        return not stop.wait(max(0, t0 + t - now()))

    def inputs():
        ev = [tuple(e) for e in job.get("inputs", [])]
        for t, what, dur, every in job.get("repeat", []):       # from t on, every N seconds
            while t < total:
                ev.append((t, what, dur)); t += every
        for t, what, dur in sorted(ev):
            if not at(t):
                return
            pad.press(what, dur)

    def faults():
        """Self-test: freeze the emulator on purpose"""
        for t, dur in job.get("faults", []):
            if not at(t):
                return
            p = pids(GAMES); a = now()
            for x in p: os.kill(x, signal.SIGSTOP)
            time.sleep(dur)
            for x in p: os.kill(x, signal.SIGCONT)
            res["marks"].append([a, now()])

    def explore():
        t = job["explore"]
        while at(t):
            shot("x%03d" % t); t += job["explore"]

    if job.get("governor"):     # runemu.sh sets its own at the start
        def gov():
            if at(8):
                with open(CF + "scaling_governor", "w") as f: f.write(job["governor"])
        threading.Thread(target=gov, daemon=True).start()
    th = [threading.Thread(target=f, daemon=True) for f in (inputs, faults) + ((explore,) if job.get("explore") else ())]
    for x in th: x.start()
    err = None
    try:
        while now() < t0 + job["warmup"] - (0 if job.get("explore") else 9):
            time.sleep(0.2)
            if game.poll() is not None: raise RuntimeError("the game ended early, rc %s" % game.returncode)
        if not job.get("explore"): shot("before")
        a0 = audio_errors(); at(job["warmup"])
        sink = sh("pactl get-default-sink").strip()
        rec = subprocess.Popen(["parecord", "--raw", "--format=s16le", "--rate=48000", "--channels=2", "-d", sink + ".monitor", out + "/audio.raw"])
        gp = pids(GAMES); cpu = lambda: sum(sum(map(int, rd("/proc/%d/stat" % p, ") " + "0 " * 20).rsplit(")", 1)[1].split()[11:13])) for p in gp)
        res["m0"] = now(); c0 = counters(); u0 = cpu()
        while now() < res["m0"] + job["secs"]:
            res["samples"].append(dict(t=now() - res["m0"], khz=int(rd(CF + "scaling_cur_freq")), temps=temps(), max_khz=int(rd(CF + "scaling_max_freq")),
                                       avail_kb=int(re.search(r"MemAvailable:\s+(\d+)", rd("/proc/meminfo"))[1])))
            time.sleep(1)
            if game.poll() is not None: raise RuntimeError("the game ended during the measurement, rc %s" % game.returncode)
        c1 = counters(); res["m1"] = now(); res["governor"] = rd(CF + "scaling_governor").strip()
        res["counters"] = [c0, c1]; res["game_cpu_s"] = (cpu() - u0) / os.sysconf("SC_CLK_TCK"); res["emulator"] = [rd("/proc/%d/comm" % p).strip() for p in gp]
        rec.terminate(); rec.wait(5)
        a1 = audio_errors(); res["audio_errors"] = {k: a1[k] - a0[k] for k in a1 if k in a0}
        shot("after")
    except Exception as e:
        err = str(e)
    stop.set(); vb.terminate()
    for sig in signal.SIGTERM, signal.SIGKILL:
        for p in pids(GAMES):
            try: os.kill(p, sig)
            except OSError: pass
        try:
            game.wait(8); break
        except subprocess.TimeoutExpired:
            pass
    vb.wait(5)
    try: os.killpg(game.pid, signal.SIGKILL)
    except OSError: pass
    res["error"] = err
    res["dmesg"] = [l for l in sh("dmesg -r").splitlines()[dm0:] if re.match(r"<[0-3]>", l)][:40]
    json.dump(res, open(out + "/raw.json", "w"))
    if err: sys.exit(err)


main()
