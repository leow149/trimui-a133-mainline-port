# Graphics memory: textures take more than twice their size (2027-01-01)

Found with Brotato (Godot 3.7, 1261 textures, 292 MB as RGBA8), which runs out of memory while loading.

- **Power-of-two padding:** optimal tiling uses the twiddled layout, `pvr_image_plane_init_physical_extent()` rounds both
  sides up to a power of two. 2070x1080 takes 32 MB instead of 8.5 MB. All textures of the game: 670 MB calculated.
  Prototype: linear layout for 2D colour images with one mip level, layer and sample if the padding wastes more than
  25 % (`PVR_NPOT_LINEAR`): 276 MB for the 1189 images created (259 MB exact). Checks below; storage images NOT checked.
- **Heap size:** `pvr_compute_heap_size()` reports at least 1 GiB, the device has 974 MB. Zink frees upload copies early
  only above 80 % of that, which is never reached. `PVR_HEAP_MB` overrides it for tests; 250 and 150 were not enough.
- **Upload copies:** counted with `PVR_MEM_LOG` (patch-log.py): 550 MB requested by Zink + 34 MB inside the driver, the
  pictures are 276 MB of that, the program about 110 MB. Nearly every large picture is allocated twice, the second
  time as upload buffer. Why the copies stay is not known: a 150 MB heap with `GALLIUM_THREAD=0` didn't help.
  pvr has no VK_EXT_host_image_copy; with it Zink writes pictures without a copy.

## Checks of the linear layout (`PVR_NPOT_LINEAR`), test driver only

- `npot pic`: 165 lines of checksums (15 sizes, 5 formats, 3 wrap modes, nearest/linear, render chains): all identical.
- `npot speed`: large pictures drawn straight up to 21 % slower (1920x1080 on 1024x512: 5.02 -> 6.10 ms), 1280x720 tiled on
  1280x720 20 % slower, strongly shrunk up to 6x faster (87.8 -> 14.1 ms), rest equal.
- Games, 60 s, alternating, pad / npot: Rogue Squadron 42.3, 42.3 / 42.2, 42.2 fps; Perfect Dark 43.9, 43.7 / 44.1, 42.7 fps
  (stutters per minute 46, 51 / 31, 77: too much spread). No GPU resets. Perfect Dark had 33 linear of 968 logged images; not
  checked for Rogue Squadron. End pictures look clean but show different moments.

Brotato on the Steam file: the file has the feature tag "steam", so the game calls Steam functions that the FRT
engine doesn't have and crashes. `override.cfg` next to the pck selects the game's own "local" platform
(`platform_local.gd`). Loading then works until the memory runs out; the menu was never reached.

## Direct picture upload, VK_EXT_host_image_copy (`PVR_HIC=1`, test driver only)

`hic.diff` is against the clean image driver, `test-driver.diff` also has the linear layout and the counters; the sources are in
`rocknix_a133_port/mesa-hic` (`build.sh OUT.so`, buildbox running). Not for 3D, multisampled, depth/stencil and planar images.

- **Brotato:** reaches the menu at 29 fps with `PVR_HIC=1 PVR_NPOT_LINEAR=1` (466 MB requested by Zink + 35 MB driver, about 200 MB swapped).
  With `PVR_HIC=1` alone it fills up as before (586 MB). Gameplay not tested.
- **Pictures:** `npot pic` (165) and `npot more` (546: mip levels, updates between draws, recycled textures, cube maps,
  generated mip levels, ETC2) equal to the normal upload. The 26 ETC2 lines prove nothing, see below. **Wrong, see "Clean driver": 257x129 with mip levels differed.**
- **Upload, MB/s, steady clock, normal -> HIC + linear:** 96x96 115 -> 420, 250x250 436 -> 612, 1024x1024 501 -> 324, 1920x1080
  160 -> 683 (HIC alone 287). 64x64 blocks didn't help 1024x1024; page faults on the new image memory are a guess.
- **Games, 60 s, normal / both:** Rogue Squadron 42.2, 42.3 / 42.2, 42.2 fps; Perfect Dark 44.4, 43.8 / 43.7, 44.1 fps. No GPU resets.

## Found on the way

- **ETC2 faults, installed driver too:** every draw that samples an ETC2 texture (RGB8, RGBA8) ends in a page fault and "Guilty
  lockup" of the fragment job (`who.py stock X=2`: 25 in 26 draws). Cause open.
- **Linear layout and storage images:** pco_nir_tex.c writes RGBA8 and 32-bit storage images itself and expects the twiddled layout
  (`usclib_tex_state_is_twiddled_2d`), the TPU path drops writes on GE8300. Has to be solved before the linear layout can be used.

## Brotato from the menu
Started next to the menu without a memory limit it froze the system by swapping (about 40 MB available after 30 s, restart needed).
`Brotato.sh` now runs `brotato-game.sh` as its own service (680 MB + 300 MB swap at most) and closes the menu meanwhile: title
screen at 28-29 fps, about 100 MB available, peak 641 MB. `brotato-record.sh` writes one line per second. Gameplay not tested.

Runs by hand (1280x720, 2d stretch, artwork made for 1920x1080). 680 MB limit, 17 min: below 5 fps in 32 % of the samples, 45 fps or
more in 4 %, over 1000 major faults/s in 59 %. 750 MB limit: stopped drawing when the run started, CPU up to 87 %, 90 C, killed after
about 85 s. Graphics memory 494-521 MB, can't be swapped. The fps column keeps its last value while the game stands still.

`account.py LOG` lists what the memory is used for (test driver, `PVR_MEM_LOG=1`). Title screen: 479 MB requested, 299 MB of it
pictures; about 90 MB were shadow maps, reflections and depth buffers the engine reserves for 3D. Switched off in `override.cfg`:
graphics memory 520 -> 412 MB, game swapped out 190 -> 5 MB, picture unchanged. Padding left: 43 MB (depth, RGBA16F, mipmaps).

Run by hand with the 3D settings off: below 5 fps in 130 of 986 samples, partly caused by ssh connections and a search running on the
handheld during the game. In one freeze (`where.c`, 28 samples) the main thread waited for driver code: 25 in libgallium, 3 in
libGLdispatch, wchan `squashfs_decompress`, more system (331 s) than user time (257 s) in total. The system image uses 1 MiB zstd blocks, the
kernel SQUASHFS_FILE_CACHE and SQUASHFS_DECOMP_SINGLE. Test: uncompressed copies of engine and libraries in `plain/` on ext4.

Same with engine and 43 of 50 libraries uncompressed on ext4 (`plain/`), 25 min, no connection during the game: below 5 fps in 1.2 %
of the samples (13.2 % before), 20 fps or more in 91 % (65 %), fps counter standing still for 10 s or longer 33 s in total (512 s).
The run before had ssh connections and a search in it, so part of the difference comes from those.

## Clean driver without switches (`driver-clean.diff`)

- **Storage images:** images with `VK_IMAGE_USAGE_STORAGE_BIT` stay twiddled. Zink only asks for it once a shader really writes to an image
  and then makes a new image, so ordinary textures keep the linear layout. `store.c` (12 sizes: part written, uploaded again, copied by a
  shader, all written, drawn into, r32f): installed 0 wrong pixels, new 0, without the rule 22 million.
- **Mip levels:** the direct upload twiddled small levels by the padded size; the hardware goes by the level's own size rounded up to a power of
  two. Wrong for non-square textures such as 257x129 or 139x77. `mips.c` (13 sizes, every level compared with the uploaded data): installed 0
  wrong, before the fix half of each affected level, now 0.
- `npot pic` (165) and `npot more` without ETC2 (522 lines): same as the installed driver.
- **Games, 60 s, installed / new, two runs each:** Rogue Squadron 42.1, 42.2 / 42.3, 42.2 fps; Perfect Dark 44.2, 44.4 / 44.2, 44.8 fps. No GPU faults.
- **Brotato, title screen, previous test driver / clean driver:** 28 / 28 fps, 412 / 412 MB graphics memory, same engine messages. The Brotato
  entry on the handheld uses the clean driver now.

## Speed of uploads and large pictures (`speed.c`, `twiddle.c`, CPU at 1.8 GHz)

- **Upload, new RGBA8 texture until drawn, installed / before / now, ms:** 256x256 4.65 / 5.09 / 4.66, 512x512 5.91 / 6.92 / 5.59, 1024x1024
  10.5 / 18.8 / 9.6, 2048x2048 29.3 / 65.9 / 25.0, 1280x720 10.2 / 6.9 / 6.9, 1920x1080 17.2 / 10.5 / 10.6.
  Reading 8 rows at a 4096 or 8192 byte pitch lands in the same few cache sets. The source is now copied in strips of 1 KiB x 8 rows first:
  reading side 340-590 -> 940-1200 MB/s at any pitch.
- **Drawing large pictures, twiddled -> linear:** 1:1 about +0.35 ms per 1280x720 layer (four layers 3.0 -> 4.5 ms), shrunk upright up to 6 times faster
  (1920x1080 on 320x180 26.7 -> 4.3 ms, nearest), turned by 90 degrees and shrunk up to 2.8 times slower. 640x360: no difference.
- **Rule:** linear only if padding at least doubles the picture (was 25 % more). Keeps 394 of 415 MB in Brotato's list.
- `npot pic`, `npot more` without ETC2, `mips`, `store`: all correct with both changes.
- **Games, installed / new:** Need for Speed 59.0 / 59.0, Super Mario World 50.2 / 50.2 fps. Conker, shader cache off: 44.0, 44.4, 44.3 / 42.8, 44.6, 42.8;
  normal settings with a warm cache: 47.4, 46.5, 47.4 / 47.4, 46.4, 46.3 fps (cold: 42.9 / 44.2). Runs fall on two levels about 1 fps apart with
  either driver; a loss of up to 1 % can't be excluded. Free memory in Conker, lowest: 226-235 -> 287-299 MB. No GPU faults in any game.
- **Brotato, title screen:** 28 fps, 427 MB graphics memory (412 MB with the 25 % rule).

## In the image (local build 2027-01-01, distribution 1a86f11cf0)

Patches 0054 (host image copy) and 0055 (linear layout), plus `vm.watermark_boost_factor=0`. Checked on the handheld with the installed driver:
`npot pic` and `npot more` without ETC2 same as the previous image's driver (689 lines), `mips` and `store` 0 wrong pixels, Brotato title screen
28 fps with the system driver, WPA3, one deep sleep.
