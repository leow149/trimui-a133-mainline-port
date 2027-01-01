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
