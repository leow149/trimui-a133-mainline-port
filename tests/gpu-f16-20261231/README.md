# Proof: 16-bit colour maths on the GE8300 (31 December 2026)

`proof.diff` (on rocknix_a133_port/mesa-cur, not for use) appends n steps of `c = c * x + x`, four channels, to a shader's output, as F32
(two groups per step, already paired) or as F16SOP (one group). `soptest.c`, 1024x1024, GPU 696 MHz, `run.sh`, two runs each.

| | time | without the rest of the shader (2.19 ms) | cycles per group and pixel |
|---|---|---|---|
| F32, 64 steps | 32.15-32.21 ms | 29.99 ms | 0.156 |
| F16, 64 steps | 14.44-14.54 ms | 12.30 ms | 0.128 |
| F16, 128 steps | 26.66-26.67 ms | 24.48 ms | 0.127 |

2.4 times as fast. The pictures differ by 1 of 255 at most (64 steps; mean 0.045). No GPU errors.
F16SOP: a, b and c can each be read from F16 pairs in s1-s4 (s3/s4 work for b, too; c needs PCO_SOP_X).
Open: the driver always sets the four saturate bits (`sat0`-`sat3` in pco_map.py), so results are limited to 0..1. General maths needs them off,
which isn't tested. Conversions F32 -> F16 (one group for four values) and back cost extra. How much of a real shader can use it: not known.

`probe.sh`, `probe.txt`: which source each F16SOP selector reads. Result: a, b and c are alike and reach everything. F16 half: 0/1 = s0, 10/11 = s1,
3/4 = s2, 5/6 = s3, 12/13 = s4, 0Y/1Y = s5 (plus 1 = second half). F32: 2Y = s0, 2 = s1, 3Y = s2, 4Y = s3, 7 = s4, 8 = s5. X changes nothing here.
With `shaderFloat16` Zink passes mediump/lowp on: 40-45 % of the scalar operations in Rogue Squadron's big shaders are 16-bit (`rogue/`, not committed).

## Stage 1: compiler (`stage1.diff`, on mesa-cur, prototype behind environment variables)

- Exact rounding (`PCO_NO_RNE=1` = old): roundEven through the conversion to S32 with rounding to nearest. Bit-identical in r1/r2.frag (2 million values,
  halves included, checked without the later guard for values >= 2^23); rt.frag 148.8 -> 57.1 ms. Rogue's big shaders have 9-17 % fewer groups.
- `PCO_F16=none`: Zink sees shaderFloat16, the pass only rearranges, everything in F32. 4 % fewer groups than with the new rounding alone.
- `PCO_F16=1`: groups up to four 16-bit operations in one F16SOP where a simple cost estimate says so. 8 % MORE groups than the new rounding alone, but faster.
  So the number of groups is not a measure of time here. Why isn't examined yet.

### Pictures (F16SOP was wrong at first; speeds measured before this are not valid)

Errors found and fixed:

1. **Instruction fetch.** A group that starts at byte 6 of an 8-byte word and is 28 bytes long is executed wrongly. The same shader is right or wrong
   depending on its position in memory only (`PCO_PADTEST`, steps of 2 bytes: period 8 bytes). Assumed rule: offset % 8 + length <= 32, i.e. a group
   may touch four 8-byte words. Only 28 bytes at offset 6 is proven. The previous group is padded, which always fits. Ordinary groups of Rogue Squadron's shaders never break the rule.
2. A second F16SOP result that nobody reads got the register of the first (`pco_ra.c`).
3. **Lost assignment, not caused by 16 bit** (`pco_opt.c`, back propagation): `comp %x, %vec, 1` + `mov sh45, %x` became `comp sh45, %vec, 1`. `comp` generates no
   instruction, so the shared register was never written and the main part read leftovers: 12 of 100 pictures of `mp-gluni` differed from run to run.
   The code is in the installed driver, too. Five simple shaders with unpackHalf2x16 of a uniform (`half/`) didn't trigger it there.
4. `nir_lower_flrp` runs only once per shader; the early call must lower 32 bit, too, else the compiler repeats an error forever.
5. The order of instructions depended on memory addresses (hash table), so the generated code could differ between runs.

The preamble (once per draw) stays F32: nothing to gain there. A rule that keeps the result away from the register of source s5 was tried and removed: pictures are
bit-identical without it.

Checked: new rounding, 716 pictures of the usual tests, bit-identical to the installed driver. `rnd/` (120 random mediump shaders, values within +-8): no
picture wrong; at most 1.3 % of the pixels off, at thresholds (roundEven, comparisons). `mp-*` (usual tests turned into mediump): large differences,
because those shaders repeat fract(x*3). `soft.py` calculates 150 of them on the computer: in F32 equal to the chip in all, in true F16 as far
from F32 as the chip is; the chip is clearly worse in none.

### Speed with right pictures (`games.txt`, `game4.sh`; 60 s, governor performance, shader cache off, two runs each)

| fps | old rounding | new rounding | + rearranged | + F16SOP |
|---|---|---|---|---|
| Rogue Squadron | 39.8 39.9 | 41.9 42.0 | 42.6 42.9 | 43.9 44.0 |
| Perfect Dark | 43.3 42.1 | 43.5 44.1 | 42.9 43.1 | 44.0 44.0 |
| Conker | 45.2 43.8 | 45.3 43.9 | 45.0 44.9 | 44.9 44.9 |

Rogue Squadron: clear, +10 % in total, half of it from the rounding. Perfect Dark: at most +2-4 %, about the size of the spread. Conker: no difference.
No GPU resets. With the cache off, the longest pause in Conker grows from about 1.25 to 1.4 s with the 16-bit passes (compile time is a likely reason, not examined).
