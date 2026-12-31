# Why the GPU was slower than on stock (2026-11-08)

Status: four driver-side causes found and fixed in Mesa, `patches/mesa/0008-pvr-pco-Fix-fragment-throughput-HSR-null-descriptors-CWE.patch`.
Not installed as the default driver yet (side by side, see "Deployment"). Stock baseline still
not measured (needs a stock boot; benchmark binaries are ready).

## Results (old driver -> 0008)

| Workload | old | 0008 |
|---|---|---|
| vkmark 2025.01 headless 1280x720, score | 207 | 267 |
| vkmark `desktop` scene | 81 fps | 216 fps |
| vkmark `texture` scene | 239 fps | 373 fps |
| RetroArch mGBA under rotated cage, Vulkan video driver | 29 fps | 58.5 fps |
| same, glcore (OpenGL via Zink) | 29 fps | 56.5 fps |
| cage composite, GPU time per frame (idle client) | 18.7 ms | 7.3 ms |
| cage fragment shaders, instruction groups | 62 / 83 | 28 / 19 |
| full-screen 720x1280 pass: flat | 4.6 ms | 2.0 ms |
| textured | 9.0 ms | 2.4 ms |
| background + blended textured | 14.6 ms | 6.0 ms |
| 8 overlapping opaque flat draws | 31.1 ms | 2.3 ms |

The panel refreshes at 59.4 Hz, so RetroArch under cage is now at (Vulkan) or near (glcore) full rate.
The RetroArch numbers are from `ra_fps.sh` (whole session incl. warm-up). A 3 s GPU trace in steady state
shows 175 frames per 178 vblanks.

Correctness: `vktest` and `vkmulti` identical ("all frames correct"); RetroArch screenshots (grim) in
Vulkan and glcore mode show the correct picture; no GPU faults in dmesg; vkmark ran clean.
Not done: CTS, other apps (PPSSPP, moonlight, vkcube visual), a real null-descriptor test.

## The four causes

1. **No hidden surface removal for any app shader.** PCO injected a sample-mask check (`discard_if`)
   into every non-internal fragment shader, and `pco_nir_pfo` always emitted ISP feedback
   (`discard_cond = is_helper_invocation`) -> every draw PUNCH_THROUGH. With
   `early_fragment_tests` it instead guarded the stores by reading back the tile buffer -> TRANSLUCENT.
   Either way no HSR, plus extra instructions. Fix: leave the check out when the multisample state is
   static, 1 sample, mask bit 0 set, no A2C, no sample shading; emit feedback only if the shader can
   demote/terminate. Same for alpha-to-one emulation when statically off. (Zink is covered: pvr lacks
   EDS3 PolygonMode/DepthClampEnable, so Zink bakes the multisample state.)
2. **Null-descriptor branches around every texture sample and UBO load.** Zink requires
   `nullDescriptor`; with it enabled PCO wrapped each access in `if (!is_null)` (test of 4 shared regs
   + if/else). Cost: cage composite 15.6 -> 10.8 ms by itself. Fix: null UBOs point at the
   zero page (16 KiB = maxUniformBufferRange) with size 0, null combined image samplers at a 1x1 zero
   texture with clamp-to-edge; no check for those loads/samples. Queries, fetches, shadow compares,
   SSBOs, storage/separate images keep it (for combined image samplers it tests a marker in sampler
   meta, `PCO_SAMPLER_META_NULL_IMAGE`, ex-RSVD0).
3. **VK_EXT_color_write_enable emulated in the shader.** Zink uses it (dynamic state), so every Zink
   fragment shader read back the tile buffer and selected per channel -> TRANSLUCENT, no HSR. Cost:
   15.6 -> 11.0 ms. Fix: extension no longer exposed (Zink works without it, uses it only for all-on/off).
4. **Zero padding of every sample instruction's data vector.** `smp` data is a vec16 padded with undef
   -> 12-14 zero moves per sample, per pixel. `pco_shrink_vecs` skipped vecs with multi-channel
   sources (the iterated UV); it now drops whole trailing sources. Textured pass 5.8 -> 2.4 ms.

Ruled out / noted on the way: register dumps stock vs mainline (only clock-gating auto vs on and
per-render ISP state differ); GPU clock is 696 MHz; render-target layout (linear vs optimal) irrelevant.
Experiment: hiding `nullDescriptor` entirely -> Zink refuses to start ("Zink requires the nullDescriptor
feature").

## Still open

- Per-pixel UBO loads: wlroots' `alpha` uniform is fetched with `ld` per pixel (4 groups + wait).
  The vendor driver preloads constants into shared registers per draw (PDS). Not fixed.
- Stock comparison: `tools/gpu/stock_build/vkpass` and `vkpass2` (vendor Vulkan on stock, glibc <= 2.17
  symbols). Run after a stock boot via `adb push` (`adb exec-out` doesn't work).

## Deployment / tools

- Build tree: bodenserver `/mnt/ext1/trimui_build/mesa`, persistent container `trimui-mesa`
  (alpine:edge): `docker exec trimui-mesa sh /work/build_mesa.sh`.
- On the device side by side: `/tmp/edge/root/pvr_new.so` via `VK_ICD_FILENAMES=/root/new_icd.json`
  (inside the edge chroot). Installed driver unchanged (md5 d5f96049...). Older test builds
  `pvr_hsr.so`/`pvr_nc.so`/`pvr_nd.so`/`pvr_exp.so` + json can be deleted.
- `tools/gpu/vkpass2.c` (+ `const.frag`, `const_ef.frag`, `flat_ef.frag`): vkpass with depth attachment
  (`depth= dcmp= dwrite=`) and `shader=const|const_ef|flat_ef`.
- Device scripts: `/root/cage_trace.sh <tag> <client>` (cage + 3 s GPU trace, parse with
  `tools/gpu/pvr_job_durations.py`), `/root/ra_fps_null.sh` / `ra_fps_gl.sh` (RetroArch fps, no audio,
  Vulkan / glcore), `/root/shot.sh <name> <video_driver>` (grim screenshot; grim installed in the chroot),
  `/root/vkm.sh` (vkmark).
- Shader dumps: `PCO_DEBUG_PRINT=fs,stats`.

## 2026-12-27: compiler changes (Mesa branch `gpu-perf`)

1. Unroll loops up to 64 iterations; keep up to 8 shared constants in registers.
2. Two independent F32 operations (FADD/FMUL/FMAD/MBYP) in one instruction group (phases 0 and 1).
3. Pack straight to, and unpack straight from, the output registers.

`glcmp`, ms per frame at 720x1280:

| test | before | after | stock |
|---|---|---|---|
| clear + flat | 2.7 | 2.4 | 1.8 |
| textured | 4.6 | 4.5 | 2.7 |
| 2 layers, blended | 10.7 | 8.4 | 2.7 |
| 8 layers, blended | 38.7 | 30.1 | 4.6 |
| heavy shader | 208 | 32.2 | 21.5 |
| 60000 triangles | 6.9 | 6.7 | 5.5 |

glmark2 off-screen 720x1280, FPS before -> after: texture 235 -> 237, phong 100 -> 112, bump 137 -> 165, effect2d 32 -> 32,
blur 20 -> 21, shadow 68 -> 77, jellyfish 40 -> 50, refract 13 -> 13 (one run of 3 s each).

`glcrc`: 50 shaders, pictures byte-identical to the driver without the changes. Leaving out the fence after DITR (three groups
fewer) changes neither pictures nor times. A blended layer costs about 0.17 ms per ALU group. Next: F16SOP on U8 colours; its
encoding is unknown, `glbin` collects compiler output for our own shaders on the stock system.

## 2026-12-27: Mesa changes (branch `gpu-perf`, not installed yet)

Cause of the slow texturing: Zink enables `VK_EXT_image_2d_view_of_3d`. PCO checked the
`image2DViewOf3D` feature where it needed `sampler2DViewOf3D`, so every 2D texture sample was
compiled as a 3D sample with a per-pixel LOD, which runs at a quarter of the rate. A blended,
textured full-screen layer went from 3.4 ms to about 0.35 ms (stock: about 0.32 ms).

Other changes, all in the PCO compiler:

- Blending and packing of U8888 and 565 outputs with F16SOP (four components per instruction).
- Iterating and sampling in one instruction (ITRSMP).
- Uniforms read directly from shared registers. Source slots 1 and 4 can't address them.
- `min`/`max`: one instruction for the NaN check, none if an operand is known to be a number.
- `discard`: no coverage read with a single sample, comparison straight into the predicate.

Results at 720x1280, GPU at 696 MHz:

| | Installed driver | New driver | Stock |
|---|---|---|---|
| 128 small shaders, sum | 863-864 ms | 356-371 ms | 303 ms |
| Median against stock | 2.6x | 1.09-1.17x | 1x |
| Shaders with `discard` | 5.0-8.3 ms | 2.6-3.3 ms | 2.3-2.4 ms |

glmark2 off-screen, best of three alternating runs: 1.57x on average over 8 scenes (texture 1.19x,
phong 1.20x, bump 1.47x, 3x3 blur kernel 3.27x, desktop blur 1.62x, desktop shadow 1.74x,
jellyfish 1.88x, refract 1.00x). There are no glmark2 numbers from the stock system.

Correctness against the installed driver: 822 blend combinations, 160 pictures (at most 2 of 255
levels apart), 648 min/max cases with NaN and infinity, and 60 colour/depth pictures with discard on
small triangles (identical).

Measuring: the menu keeps drawing and takes a varying share of the GPU, the same driver gave between
47 and 167 fps in glmark2's texture scene. Always alternate the drivers and compare the best runs.

Still open: 10-15% on small shaders. Stock needs nearly the same time for every shader that
only uses uniforms, which suggests that it evaluates them once per draw. Blend modes that multiply the
source with a destination factor need 1.7x stock's time. Not re-measured since: vertex-heavy scenes,
glReadPixels (35 ms against 10.7 ms).

## Crash in PPSSPP and what it was (27 December 2026)

The new driver crashed now and then in Need for Speed, in `pco_ra` on one of
PPSSPP's compile threads. The trigger was one shader pair the game only uses in
some races: it discards fragments and computes its own depth *after* the
colour. `lower_isp_fb()` placed the ISP feedback before the first colour store
and so read the depth before it was computed. Release builds don't validate,
so the register allocator then used a value without a definition. The placement
comes from upstream Mesa 26.3; the feedback now goes at the end of the shader.

Found on the way:

- Hoisted UBO loads kept their offset in dwords, but `nir_opt_shrink_vectors()`
  adds bytes when it drops leading components: a shader using only the last
  components of a `vec4` uniform read the wrong constant. Offsets are bytes now.
- `preproc_vecs()` (upstream) freed a vec that later recorded uses still
  pointed to. No known shader reaches it; the uses are moved now.

How to test the compiler without the handheld, `tools/gpu/driver-tests/`:

- `genfuzz.py N SEED` writes PPSSPP-like shader pairs, `fz.sh DIR FROM TO
  THREADS` compiles them on the simulator driver: `lib` (validator and asserts),
  `asanlib` (AddressSanitizer), `tsanlib` (ThreadSanitizer). Check the `DRIVER`
  line it prints: an early version silently loaded the wrong driver.
- Real shaders: run the game with `MESA_SPIRV_DUMP_PATH=<dir>` and
  `MESA_SHADER_CACHE_DISABLE=true`, then `pairs.py` and `DIR=<pairs> fz.sh`.
  This found the crash at once, 6000 generated pipelines did not.

## Work per draw, triangle edges, and a GPU hang (27 December 2026)

Two losses showed up in firmware traces of Mario Kart 64's slow scene (one 320x240 job took 27 ms):

- 25-45% of the calculations in GLideN64's fragment shaders only depend on uniforms and were
  repeated for every pixel. `nir_opt_preamble` now moves them into a small program that runs before
  the draw and leaves its results in shared registers (`PCO_DEBUG=no_preamble` turns it off).
  Full-screen rectangle: 4.33 -> 3.20 ms.
- Pixel and triangle merging was switched off. Pixels along the edge between two triangles were
  shaded twice; the background is made of strips two pixels high, so that was a third of the work.
  Merging is on now, except for draws whose shader looks at neighbouring pixels (automatic mip level,
  dFdx), alpha test, own depth, multisampling, lines and points.

Mario Kart 64: the scene from second 18 to 36 went from 39 to 50 fps, the whole run from 48.9 to 50.0.

Bugs found on the way:

- Upstream: `calc_align_padding()` could make an instruction group longer than its length field
  allows. It now pads an earlier group.
- Ours, never installed: shaders that use the driver's built-in library lost their preamble
  (`nir_remove_non_entrypoints()`), and the GPU then ran the whole pixel program in its place. Need for
  Speed hung at the start of a race, always in the first frame that used such a shader. An assert in
  `pco_encode_ir()` catches it on the simulator now. Mario Kart's shaders did not trigger it, PPSSPP's did:
  always run both sets of recorded shaders.
- Ours, never installed: the merging flag was only updated on a pipeline change, not when depth or
  stencil state changed.

Three of the 100 `gluni` pictures differ from the old driver. `gluulp` shows why: the old driver
flips the same pixels when a uniform changes by the smallest possible step (`fract()` near a whole number).

What limits the games now: Need for Speed's race keeps the GPU 50-60% busy, New Super Mario Bros. 33%.
Processor time in the race: PSP emulation about 40%, kwin about 17%, the Vulkan driver's thread about 12%.
kwin has to rotate and draw every PPSSPP and DraStic frame again (3 ms of GPU time each);
RetroArch rotates its own picture and avoids that.

Tools: `fwcap.sh` + `fwan.py` (who uses the GPU, per job), `fps.py` (frames per second over time; the
average hides slow scenes), `abr.sh` (a game per driver, counts GPU resets), `profg.sh` (CPU profile),
`gdbg.sh` (a game under gdb).

## Shader cache (27 December 2026)

The driver ignored `VkPipelineCache` and Mesa's disk cache, so every pipeline was compiled again at each start.
Super Mario 64 needs 25 pipelines, 2.3 s of CPU time in total. The driver now stores the finished machine code of a
graphics pipeline with its `pco_data`.

- The key covers the SPIR-V, the shader data after the state is applied, the render targets, the subpass and the
  pipeline layout. Names in the SPIR-V are left out: Zink emits other names once its own cache is filled.
- Transform feedback, statistics capture and `PCO_DEBUG` bypass the cache.
- Check: a debug build compiled again on every hit and compared the result byte by byte, no difference in the
  simulator (recorded game shaders and generated ones) or on the device. Damaged cache files are compiled again.

| From the second start on | Before | With all of the changes |
|---|---|---|
| Mario Kart 64, average | 47.5 fps | 50.5 fps |
| Mario Kart 64, slowest 1 % | 17 fps | 29 fps |
| Mario Kart 64, longest pause | 186-203 ms | 34-51 ms |
| Super Mario 64, slowest 1 % | 21-22 fps | 29-30 fps |
| Super Mario 64, longest pause | 203 ms | 34-51 ms |

The first start of a game after a driver update still stutters, Zink's cache is empty then as well (pauses above 1 s).

## Frame rotation (28 December 2026)

The panel is portrait and the display engine can't rotate, so KWin copied every landscape frame rotated with the GPU
(about 3 ms GPU and 35 % of a CPU core). RetroArch already rotates itself (`DEVICE_APP_ROTATION` in runemu.sh, output set to
unrotated during the game). Now PPSSPP and DraStic do too, with the output left rotated:

- PPSSPP pre-rotates when the Vulkan surface reports a transform. Mesa reports it when `MESA_VK_WSI_WL_OUTPUT_TRANSFORM` is set.
- DraStic draws through SDL2's renderer. SDL2's GLES2 renderer swaps the axes of viewport, projection, clip rectangle and
  read-back when `SDL_RENDER_WAYLAND_ROTATION` is set. The filters in libdrastouch follow it.
- runemu.sh sets both from the rotation of the output. The two count the other way round: 360 - angle from `output_list`.

KWin then shows the buffers directly. That alone was *slower* (nfs 54 -> 43 fps, nsmb 57 -> 52): both programs still delivered
60 frames/s, but with "newest frame only" two frames finished within a refresh cost one, and without the compositing step that
happens far more often. Frames have to be queued:

- PPSSPP: low latency display off (FIFO).
- SDL2: fifo-v1 with two frames, never waiting without vsync (a frame is skipped when the queue is full).
- EGL: 5 buffers instead of 4. With 4 the queue held all of them, DraStic waited and the sound had 90 dropouts per run.

| 40-50 s, perfkit | before | after |
|---|---|---|
| nfs (PSP) | 53-55 fps, 1 % low 19-22, 237-349 stutters/min, 74-75 C | 59.2 fps, 1 % low 57-59, 0-1.5 stutters/min, 70 C |
| nsmb (DS) | 56-57 fps, 1 % low 29-30, 124-174 stutters/min, 75-76 C | 59.2 fps, 1 % low 57, 1.2 stutters/min, 69-70 C |

The display runs at 59.4 Hz. A queued frame is shown up to two refreshes later than before. Not covered: the main menu (KWin still
rotates it).

Which program's buffer is on screen: `tools/gpu/who.sh` (AR24 = composited, XR24 = the program's own). Frame timing:
`WAYLAND_DEBUG=client` + `tools/gpu/wl.py`.

## Compared with Turnip and ACO: what the shaders were missing (28 December 2026)

Turnip (Adreno) and RADV/ACO as models. Taken over or checked:

| technique | here |
|---|---|
| Turnip: constants and per-draw values computed once, in a preamble | constants of float/compare instructions now go into the preamble's registers, most used first; also yes/no values |
| ACO: look further ahead for a second instruction | pairing window 32, more instructions may be passed, halves may swap, instructions under the same condition pair |
| ACO: selects without a copy | `bcsel` with a per-draw condition in one group (`bcsel.s0`) |
| both: short forms for common sequences | trunc 4 -> 2 groups, roundEven shorter, first array layer needs no address calculation |
| Turnip: compressed render targets (UBWC) | not possible, the GE8300 has no such hardware |

Shared registers above 255 need an extra group per access. The preamble is therefore placed before the hoisted uniform ranges.

This GPU's adder truncates, it doesn't round. `a + 2^23 - 2^23` gives floor, not round. roundEven uses `e = 2 floor(a/2 + 1/4)`,
`e + (a - e > 1/2)`, which is exact because of the truncation (checked with 10 million values).
Faster since the image of 31 Dec 2026: conversion to S32 with rounding to nearest and back (one test shader 149 -> 57 ms, Rogue Squadron +5 %), see `tests/gpu-f16-20261231/`.

A pass must treat the condition of an `if` as a use (back-propagation didn't; it only shows once yes/no values are stored).

| code size, instruction groups | before | after |
|---|---|---|
| 1078 recorded PPSSPP shaders | 21744 | 15466 (-29 %) |
| Majora's Mask, typical shader | 766 | 498 (-35 %) |
| Majora's Mask, two textures | 994 | 674 (-32 %) |

GPU time of the big render jobs in Majora's Mask at the same moments: 17.6 -> 13.6 ms and 24.6 -> 19 ms (measured before the last
step, 726 -> 674). Correctness: 716 test pictures compared with the installed driver; the only real difference is trunc(-0.5),
which is now -0 as it should be. Test programs: `driver-tests/glops.c` (targeted), glcrc, gluni, gldisc, glmerge, gldpre.

Same scene, warm shader cache, installed driver against the new one (two runs each): Rogue Squadron 33.0 / 33.0 -> 37.3 / 36.7 fps.

## N64: waiting for the GPU once per frame (28 December 2026)

Conker ran at 40 fps with the GPU only 40 % busy. Neither the CPU clock (`performance`: +1 fps) nor the uncached mapping of the
pixel buffer (the emulator copies row by row already) was the reason. `mupen64plus-EnableCopyAuxToRDRAM = "True"`, set by ROCKNIX
for every device, makes GLideN64 copy each auxiliary picture (shadows and similar) back at the end of a frame with `glFinish`.
The emulator's own default is "False", and its per-game table (GLideN64.custom.ini) turns it on for the games that need it (Pokemon Snap,
Jet Force Gemini, Dinosaur Planet, some Mario Party versions). The A133 default is now "False".
Paper Mario's intro isn't in that table and may show small glitches.

| installed driver, 40 s | True | False |
|---|---|---|
| Banjo-Tooie | 27.2 fps, 668 stutters/min | 40.0 fps, 88 |
| Conker | 39.7 fps, 250 | 43.9 fps, 33 |
| Rogue Squadron | 32.4 fps | 32.9 fps |
| F-Zero X | 50.1 fps | 49.9 fps |

Reading from GPU memory is slow because all of it is mapped uncached (one memory type, `map_wc` in the kernel): 320x240 pixels
take 13-17 ms one by one, 2.6 ms with memcpy, 0.4 ms from normal memory (`driver-tests/glread.c`). Turnip offers a cached memory type for this.

### Cached graphics memory

Kernel: `DRM_PVR_BO_CPU_CACHED` (driver version 1.1). Vulkan driver: a second memory type, `HOST_CACHED` but not
`HOST_COHERENT`, with cache maintenance in vkFlush/InvalidateMappedMemoryRanges; not offered on older kernels or 32-bit.
Zink uses it for staging buffers, except persistent or coherent ones. Zink's ranges and invalidation for non-coherent
memory had to be fixed for that.

| 320x240 RGBA (`glread.c`) | before | cached |
|---|---|---|
| memcpy from a mapped pixel buffer | 2.4 ms | 0.15 ms |
| pixel loop | 12.7 ms | 0.5 ms |
| glReadPixels to normal memory | 4.6 ms | 2.4 ms |
| memcpy from a persistently mapped buffer | 2.4 ms | 2.5 ms |

Games, 40 s, fps: Perfect Dark 41.8 and 39.9 before, 43.1 and 42.0 after; Conker 45.1 before, 46.5 after (one run each).

### Writes to texel buffers

The GE8300 only stores texel (0, 0) with its image write instruction. That was worked around for images, but not for
buffers, so glReadPixels into a pixel buffer returned a single correct pixel if Mesa's fragment shader path was used
(37x23 and smaller failed; 320x240 and larger are fine). The compiler now writes buffers with plain stores, and Zink no
longer reports formatless stores for this driver, because the workaround has to know the format. `glstale.c` checks every
pixel: 0 of 1,275 readbacks wrong, compared with two thirds or more of those through a pixel buffer before.

## GPU hang with changing depth bias values

Perfect Dark's intro hung the GPU about 97 s after its start ("Guilty lockup", data master Fragment; a hitch of 0.1 to
0.3 s, then the game goes on). The driver of 27 December did it too. The firmware log shows the scene's fragment job
standing still with all 64 shader slots empty.

What decides it is the depth bias table. The driver appends an entry whenever the application sets the values; Perfect
Dark alternates between two values, so a job had up to 13 entries.

| Test in the game (saved state just before the spot) | runs with a hang |
| --- | --- |
| unchanged, 2 tiles in flight | nearly all |
| 1 tile in the ISP, all 10 partitions | 0 of 3 |
| depth bias off, everything still drawn | 0 of 3 |
| depth bias on, all values 0 | 3 of 3 |
| 1 or 2 table entries per job | 0 of 25 |
| 3 to 6 entries, used in turn | 6 of 12 |

Ruled out: compiler options (all off still hangs), shared registers (at most 292 used), triangle and pixel merging,
ISP_CTL bits 18, 19, 25 and 26, alignment and padding of the table.

Storing each value only once cures Perfect Dark but hangs with three or more values, even with one tile
(`tools/gpu/driver-tests/gldb.c`). It looks as if the ISP can't go back to an earlier entry once more than two are in
use; with several tiles in flight that happens by itself, each tile starts at the first entry. This is a conclusion from
the tests, there is no documentation. So the driver (patch 0042) keeps the entry numbers increasing and renders jobs with
more than two entries with one tile in the ISP.

## Cost of the depth bias hang fix (28 Dec 2026)

Perfect Dark, 60 s warm-up + 40 s measured, warm shader cache, alternating, 3 runs each, N64 CopyAux off:

| driver | fps | mean | GPU resets |
|---|---|---|---|
| image-20261228d (single ISP tile with more than 2 entries) | 40.8 / 40.1 / 40.4 | 40.4 | 0 of 3 |
| same, limit off | 41.1 / 40.8 / 41.2 | 41.0 | 2 of 3 |
| image-20261228b | 36.9 / 38.9 / 38.4 | 38.1 | 0 of 3 |

The limit applies to about 2.3 % of the render jobs and costs about 1.5 %. An earlier figure of 44 fps came from a longer
run over another part of the intro and cannot be compared with these.
