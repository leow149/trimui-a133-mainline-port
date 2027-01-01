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
