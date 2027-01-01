# Graphics memory: textures take more than twice their size (2027-01-01)

Found with Brotato (Godot 3.7, 1261 textures, 292 MB as RGBA8), which runs out of memory while loading.

- **Power-of-two padding:** optimal tiling uses the twiddled layout, `pvr_image_plane_init_physical_extent()` rounds both
  sides up to a power of two. 2070x1080 takes 32 MB instead of 8.5 MB. All textures of the game: 670 MB calculated.
  Prototype: linear layout for 2D colour images with one mip level, layer and sample if the padding wastes more than
  25 % (`PVR_NPOT_LINEAR`): 276 MB for the 1189 images created (259 MB exact). Pictures, speed, storage images and
  linear filtering NOT checked.
- **Heap size:** `pvr_compute_heap_size()` reports at least 1 GiB, the device has 974 MB. Zink frees upload copies early
  only above 80 % of that, which is never reached. `PVR_HEAP_MB` overrides it for tests; 250 and 150 were not enough.
- **Open:** still killed at a limit of 680 MB + 179 MB swap with both changes. About 860 MB in total, textures 276 MB, the rest
  isn't broken down (program, upload copies, buffer caches).

Brotato on the Steam file: the file has the feature tag "steam", so the game calls Steam functions that the FRT
engine doesn't have and crashes. `override.cfg` next to the pck selects the game's own "local" platform
(`platform_local.gd`). Loading then works until the memory runs out; the menu was never reached.
