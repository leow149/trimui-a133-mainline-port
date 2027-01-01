# Program code from the compressed system image (2027-01-01)

Under memory pressure the kernel drops code pages and reads them again. The image is squashfs with 1 MiB zstd blocks, so one 4 KiB page
costs a whole block. Brotato stood still for minutes in `squashfs_decompress`, see `../gpu-memory-20270101`.

`run.sh` on the handheld (`refault.c`: random dropped pages of four large files, 1800 MHz, menu stopped), two rounds each:

| | FILE_CACHE + DECOMP_SINGLE | FILE_DIRECT + DECOMP_MULTI_PERCPU |
|---|---|---|
| 1 thread, pages/s | 104, 106 | 213, 213 |
| 1 thread, median / 95 % / max ms | 7.3, 6.9 / 29 / 59 | 1.9, 1.9 / 11 / 20 |
| 4 threads, pages/s | 100, 100 | 278, 278 |
| 4 threads, median / max ms | 37, 40 / 247, 209 | 10, 10 / 82, 46 |
| all four files in one go, ms | 1698, 1719 | 1151, 1166 |

Only the kernel differs, started once. Not separated: which of the two settings brings how much. Block size still 1 MiB.

## The long freezes: watermark boost

`page allocation stall for 10 secs: order:0, GFP_NOIO` in `squashfs_bio_read`: about 95 MB free, but 47 MB of it CMA (not usable here) and the
min watermark raised from 16 to 53 MB by `vm.watermark_boost_factor` (default 15000, avoids fragmentation). `knob.sh`: fresh Brotato start,
155 MB taken away at once, 22 s, boost taken back before every start (writing min_free_kbytes), alternating, `boost_old.txt`:

- 15000: stood still for 15 s or more (helper gives up) in 3 of 5 starts, each with a logged stall
- 0: 0 of 5, longest pause 6.4 s, three starts with 3-6 s
- A first series without the reset can't be used (the boost stays), nor does `vm.swappiness` 100 instead of 1 help (2 of 3 against 1 of 3).
- 128 KiB blocks instead of 1 MiB, normal kernel, `refault`: 464 instead of 109 pages/s, files 7 % larger.
- Kernel with FILE_DIRECT + DECOMP_MULTI_PERCPU, same test (`boost_new.txt`, 7 starts, then the OOM killer ended `press`): boost 0 paused
  1, 12, 3, 15+ s, 15000 paused 7, 15+, 15+ s. No gain under real shortage although single pages come back faster; not recommended so far.
  Brotato reached its own 680 MB limit in three of the boost 0 starts, which adds reclaim of its own.
- Games with enough memory, 60 s, boost 15000 / 0 alternating: Rogue Squadron 42.5, 42.5 / 42.5, 42.5 fps; Perfect Dark 46.0, 45.6 / 46.6,
  46.3 fps, stutters within the usual spread. ROCKNIX already sets 0 for RK3326 and RK3566 (1 GiB); A133 does now too.

## Smaller squashfs blocks: no gain under memory pressure

Whole image (4.5 GB unpacked), zstd 19: 1 MiB 1391 MB, 256 KiB 1450 MB (+4.2 %), 128 KiB 1482 MB (+6.5 %). `blocks.sh`: Brotato with /usr
from either image, boost 0, 125 MB taken away, 5 starts each (`blocks.txt`), longest pause in s: 1 MiB 1, 15+, 3, 1, 9; 128 KiB 15+, 1, 13, 9,
15+. Not used. Parts of the system are in memory twice in this setup, so the values can't be compared with the series above.
Boost 0 doesn't rule out long freezes either when only 20-30 MB are left.
