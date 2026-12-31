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
