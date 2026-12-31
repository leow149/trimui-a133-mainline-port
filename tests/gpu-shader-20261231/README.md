# Rogue Squadron's big render pass (31 December 2026)

Installed driver, GPU 696 MHz. The part of the intro that perfkit measures: a mostly 2D picture, not a flight.
`PCO_DEBUG_PRINT=fs` (output lands in ROCKNIX's /var/log/exec.log), `MESA_SPIRV_DUMP_PATH`, and a build that logs passes and draws (branch `a133-cur` in
rocknix_a133_port/mesa-cur = 26.3.3 + all 51 patches, plus the uncommitted log code). `count.py`, `save.py`, `weigh.py`.

- The pass: 512x580, 161 draws, only 2 fragment shaders: 112 quads that overwrite (blend 1/0) and 49 blended ones. 18 shaders of the game have 308-776 groups.
- It isn't waiting: `glbench` "pixel shader float" has 265 groups and takes 47.4 cycles per pixel, 5.6 groups per cycle. The pass takes
  24.4 ms at the median (10.9-24.6), 74 cycles per pixel if every pixel is drawn once, so about 410 of the roughly 550 groups.
- Refuted: blend 1/0 is already an opaque object (`replace` in pco_nir_pvfio.c). Almost no floats left to pair. Only 4 NaN checks per shader.
- Left in F32 code: plain copies about 9 %, selects and tests about 20 %.
- pvr has no `shaderFloat16`, so everything is calculated in F32 and mediump/lowp is lost.
