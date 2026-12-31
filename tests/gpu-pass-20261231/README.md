# Where the time per render pass goes (31 December 2026)

Firmware log (debugfs `pvr_fw/trace_mask`, no test kernel needed), GPU 696 MHz, installed image 20261230. One log tick is 256 GPU cycles, 0.37 us.
`passn.c` (one picture size, one draw per pass), `tr.sh`; `gamelog.sh` takes 12 logs per game, `overlap.py` and `where.py` read them.

- 16x16 pixels: 0.43 ms per pass in a row, with only about 35 us geometry and 35 us pixels; the rest is the firmware working through its commands.
- Geometry of the next pass waits for the pixels of the last one (a fence from the host). Suspect, not tested: the ALL_COMMANDS barrier
  behind Zink's reordered command buffer (`zink_batch.c`, "big sync hammer").
- Each pass has a second pixel job for partial renders, skipped but still handled by the firmware.

In games it's small (share of the time; both = geometry and pixels at once; short gaps = under 0.5 ms):

| | geometry alone | pixels alone | both | short gaps | long gaps |
|---|---|---|---|---|---|
| Rogue Squadron | 3.0 % | 76.4 % | 1.3 % | 3.8 % | 15.5 % |
| Perfect Dark | 3.1 % | 52.1 % | 0.8 % | 3.4 % | 40.7 % |
| Conker | 3.2 % | 34.0 % | 2.0 % | 5.1 % | 55.7 % |

```
rogue 6.0 s logged, 9 cuts, pixel jobs/s 169, pixel time 77.1 % of the time
      0-500   us:  3.5 % of jobs,  0.3 % of pixel time
    500-1000  us: 45.0 % of jobs,  8.5 % of pixel time
   1000-2000  us: 32.4 % of jobs, 10.9 % of pixel time
   2000-4000  us:  1.8 % of jobs,  0.8 % of pixel time
   4000-8000  us:  0.0 % of jobs,  0.0 % of pixel time
   8000-      us: 17.3 % of jobs, 79.6 % of pixel time
  gaps over 0.5 ms: 15/s, 14.7 % of the time, longest 28.1 ms
pdark 6.4 s logged, 14 cuts, pixel jobs/s 165, pixel time 51.3 % of the time
      0-500   us: 16.6 % of jobs,  1.4 % of pixel time
    500-1000  us: 21.1 % of jobs,  5.6 % of pixel time
   1000-2000  us: 43.5 % of jobs, 21.1 % of pixel time
   2000-4000  us:  1.5 % of jobs,  1.0 % of pixel time
   4000-8000  us: 10.1 % of jobs, 22.9 % of pixel time
   8000-      us:  7.1 % of jobs, 47.9 % of pixel time
  gaps over 0.5 ms: 37/s, 40.1 % of the time, longest 60.5 ms
conker 4.7 s logged, 3 cuts, pixel jobs/s 227, pixel time 35.0 % of the time
      0-500   us: 43.6 % of jobs,  6.6 % of pixel time
    500-1000  us: 15.6 % of jobs,  8.6 % of pixel time
   1000-2000  us: 29.3 % of jobs, 29.9 % of pixel time
   2000-4000  us:  3.6 % of jobs,  6.9 % of pixel time
   4000-8000  us:  4.4 % of jobs, 19.4 % of pixel time
   8000-      us:  3.5 % of jobs, 28.6 % of pixel time
  gaps over 0.5 ms: 45/s, 55.7 % of the time, longest 60.9 ms
```

The GPU timer restarts when the GPU is switched off; such places and jumps over 74 ms are cut out of the log ("cuts"), so the idle share is a
lower limit. The firmware log itself adds some time to each pass.
