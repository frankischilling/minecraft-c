# Saved-world frame times on Xvfb

The faster zlib decoder shortens the frame that opens a saved World.
The warmed reload frame took 17.8% less time in paired runs, while
the cold first frame took 3.1% less. Settled frame rates stayed within
the spread of the unchanged-repeat runs.

| Frame measurement | Upstream decoder | Bulk copies | Unchanged repeat |
| --- | ---: | ---: | ---: |
| Cold first World frame | 365.45 ms | 353.11 ms | 367.87 ms |
| First World frame after reload | 69.02 ms | 56.33 ms | 67.75 ms |
| Reload frame, client-thread CPU | 48.46 ms | 38.91 ms | 48.14 ms |
| Settled frame rate | 85.83 FPS | 86.66 FPS | 87.14 FPS |
| Settled frame interval, p95 | 13.48 ms | 13.39 ms | 13.49 ms |
| Settled frame interval, p99 | 14.34 ms | 13.85 ms | 14.10 ms |

Load rows are medians across eight alternating triplets of fresh
processes. The repeated run uses the upstream executable again. The
settled rows use seven triplets in which every member completed 180 frames
without new Chunk loads or generation. The eighth triplet supplied
qualifying cold and reload results and remains in the record. Each reported
p95 and p99 is the median of per-process interval percentiles.

The cohort used GCC Release, WSL2 Ubuntu, a Core i9-10900F, and Mesa
llvmpipe with two software rendering threads under Xvfb. The fixture ran
at 854×480, Tiny view distance, Peaceful difficulty, and swap interval
zero. Both binaries included the same Block ID normalization. The
upstream build linked the pinned zlib `inffast.c` object in place of the
bulk-copy object.

## What the observer timed

The observer uses the authored save from the
[Iron Door fixture](../../tests/tools/client/test_iron_door_pulse.py).
It selects the World through the client menu, draws the first terrain
and HUD frame, saves, and reloads through the same menu. The measurement
omits the Button press. It runs 120 warmup frames after reload and takes the
next 180 ordinary frames before the second Save and Quit. The World Timer
and simulation advance normally.

The observer brackets each call to `mc_client_menu_loop_frame` with the
monotonic and thread CPU clocks. The first World frame is the first
returned frame with terrain and World state. Its duration includes the
synchronous preparation and the draw. Steady intervals use consecutive
frame starts, including the gap between calls. Both builds loaded 289 saved
Chunks before each first World frame and generated none. The independent
readback matched the checked circuit, Player data, and both saved snapshots
in each run. World time advances with the measured execution.

Three additional triplets timed sections inside the same frames. During
reload, the 289 Chunk acquisitions took 23.2 ms with bulk copies, down from
31.3 ms with the upstream decoder. During settled play the client spent
about 4.75 ms per frame in the display update, 3.80 ms rendering, and
1.71 ms in the Timer's tick loop. These are wall-clock sections. Display
update includes the SDK and buffer swap.

The software-rendered scene measures visible loading stalls and provides
a settled control. Physical-GPU, Far-view, and moving-player frame
performance remain separate.
[Per-process results](../../tests/benchmarks/saved_world_frames_wsl.json)
