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

Rogue Squadron, perfkit, 60 s, governor performance, shader cache off, two runs each (`game.sh`, `game3.sh`):

| | fps |
|---|---|
| old rounding | 39.9 39.9 |
| new rounding | 42.0 42.0, second series 41.9 41.9 |
| + rearranged | 42.8 42.8 |
| + F16SOP | 43.9 44.1 |

No GPU resets. NOT checked yet: pictures with PCO_F16 (values outside 0..1, negative values), other games.
