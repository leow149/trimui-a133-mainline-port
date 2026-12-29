# SPDX-License-Identifier: GPL-2.0-or-later
"""Turns the raw files of one run into numbers. Only needs the Python standard library."""
import array, json, math, os, statistics as st, sys


def frames(path, m0, m1, target):
    """target: pictures per second the game should show. A gap longer than an even spread needs is a stutter."""
    v = [list(map(int, l.split())) for l in open(path)]
    v = [r for r in v if m0 <= r[1] / 1e6 <= m1]
    if len(v) < 100: return {"error": "no display data"}
    T = (v[-1][1] - v[0][1]) / 1e6 / (v[-1][0] - v[0][0]); hz = 1 / T
    new = [(b[0], b[1] / 1e6) for a, b in zip(v, v[1:]) if b[2:] != a[2:]]
    if len(new) < 10: return {"error": "the picture did not change", "hz": hz}
    goal = min(target, hz); nominal = math.ceil(hz / goal - 0.05)
    gap = [(b[0] - a[0], a[1], b[1]) for a, b in zip(new, new[1:])]
    # the time before the first and after the last new picture also counts
    gap += [(round((new[0][1] - m0) / T), m0, new[0][1]), (round((m1 - new[-1][1]) / T), new[-1][1], m1)]
    n = [g[0] for g in gap if g[0] > 0]; worst = sorted(n)[-max(1, len(n) // 100):]; bad = [g for g in gap if g[0] > nominal]
    mins = (m1 - m0) / 60
    return dict(hz=round(hz, 2), fps=round(len(new) / (m1 - m0), 2), speed=round(100 * len(new) / (m1 - m0) / goal, 1),
                low1=round(hz / st.mean(worst), 1), stutters_min=round(len(bad) / mins, 1),
                hitches_min=round(sum(g[0] * T > 0.05 for g in bad) / mins, 1), freezes=sum(g[0] * T > 0.2 for g in bad),
                longest_ms=round(max(n) * T * 1000), even_gap=nominal, missed_vblanks=(v[-1][0] - v[0][0]) - (len(v) - 1),
                gaps={str(k): n.count(k) for k in sorted(set(n))}, events=[[round(g[1], 3), round(g[0] * T * 1000)] for g in bad if g[0] * T > 0.05][:200])


def audio(path):
    """Dropouts: the signal jumps to exact zero and back. Quiet passages fade, they do not count."""
    a = array.array("h"); a.frombytes(open(path, "rb").read()[:os.path.getsize(path) // 4 * 4]); L = a[::2]; R = a[1::2]; N = len(L)
    if not N: return {"error": "nothing recorded"}
    drops = []; i = 0; loud = sum(1 for k in range(0, N, 480) if max(L[k:k + 480]) > 50) / (N / 480)
    b = L.tobytes(); z = bytes(96)                      # 1 ms of silence
    while True:
        j = b.find(z, i * 2)
        if j < 0: break
        s = (j + 1) // 2; e = s
        while e < N and not L[e] and not R[e]: e += 1
        if e - s >= 40:
            while s > 0 and not L[s - 1] and not R[s - 1]: s -= 1
            before = max((abs(x) for x in L[max(0, s - 24):s]), default=0); after = max((abs(x) for x in L[e:e + 24]), default=0)
            if before > 200 and after > 200 and e < N and s > 0: drops.append([round(s / 48000, 3), round((e - s) / 48, 1)])
        i = max(e, s + 48)
    return dict(secs=round(N / 48000, 1), sound_pct=round(100 * loud), dropouts=len(drops), dropouts_min=round(len(drops) / (N / 48000 / 60), 1),
                longest_ms=max((d[1] for d in drops), default=0), events=drops[:200])


def system(r):
    c0, c1 = r["counters"]; t = r["m1"] - r["m0"]; s = r["samples"]; d = lambda k: c1[k] - c0[k]
    busy = [round(100 * (1 - (c1[k][1] - c0[k][1]) / max(1, c1[k][0] - c0[k][0]))) for k in sorted(c0) if k.startswith("cpu")]
    f = {k: c1["freq"][k] - c0["freq"].get(k, 0) for k in c1["freq"]}; n = sum(f.values()) or 1
    top = {k: max(x["temps"][k] for x in s) for k in s[0]["temps"]}
    return dict(cpu_busy=busy, game_cpu_pct=round(100 * r["game_cpu_s"] / t), avg_mhz=round(sum(int(k) * v for k, v in f.items()) / n / 1000),
                mhz_share={str(int(k) // 1000): round(100 * v / n) for k, v in f.items() if v / n >= 0.005}, freq_changes_s=round(d("freq_changes") / t, 1),
                i2c_irq_s=round(d("i2c_irq") / t), ctxt_s=round(d("ctxt") / t), max_temp=top, throttled=any(x["max_khz"] < int(r["env"]["max_khz"]) for x in s),
                min_avail_mb=min(x["avail_kb"] for x in s) // 1024, major_faults=d("pgmajfault"),
                wait_pct={k: round(d("psi_" + k) / 1e4 / t, 1) for k in ("cpu", "memory", "io")})


def run(d):
    r = json.load(open(d + "/raw.json")); o = dict(name=r["job"]["name"], label=r["job"].get("label", ""), error=r["error"], env=r["env"], kernel_errors=r["dmesg"])
    if not r["error"]:
        o.update(frames=frames(d + "/vb.txt", r["m0"], r["m1"], r["job"]["fps"]), audio=audio(d + "/audio.raw"), system=system(r))
        o["audio"]["server_errors"] = r["audio_errors"]; o["env"]["governor"] = r["governor"]; o["marks"] = r["marks"]
    json.dump(o, open(d + "/result.json", "w"), indent=1); return o


if __name__ == "__main__":
    print(json.dumps(run(sys.argv[1]), indent=1))
