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

## Where Display.update spends its time

With ordinary terrain replay on llvmpipe, most of Display.update's elapsed
time comes from queued rendering. Six alternating triplets ran the same
854×480 Tiny scene with frame timing alone, internal stage clocks, and the
same stage clocks with a diagnostic `glFinish` immediately before the swap.
Five triplets supplied 180 frames per process with no Chunk loads or
generation. The sixth included one new load and stays in the results. All
runs passed save and reload readback. The stage clocks read elapsed and
client-thread CPU time. Rows inside Display.update overlap their parents.

| Median of per-run frame medians | Elapsed | Client-thread CPU | Elapsed with diagnostic finish |
| --- | ---: | ---: | ---: |
| Display.update | 5.866 ms | 0.135 ms | 5.884 ms |
| SDL_GL_SwapWindow | 5.730 ms | 0.083 ms | 0.331 ms |
| glFinish | — | — | 5.435 ms |
| Event pump including retention | 0.009 ms | 0.010 ms | 0.009 ms |
| Mouse, Keyboard and Controller polls | 0.132 ms | 0.039 ms | 0.133 ms |
| Client render body | 3.423 ms | 3.332 ms | 3.540 ms |

Explicitly finishing the draw queue moved about 5.4 ms of waiting out of
swap. Median settled rates were 90.41 FPS with frame timing alone, 90.00
with stage clocks, and 89.72 with the diagnostic finish. Only the observer
called `glFinish`. These results locate the wait in this software-rendered
scene. The physical-GPU path was outside the capture.
[Per-process stage measurements](../../tests/benchmarks/display_update_wsl.json)

## SDL retention with unread events

A retained record can reach a native window listener only if it is a window
event or a global Quit. The transport skips the dispatch scan when the
queue contains only records that have already completed dispatch or cannot
reach a listener. A partial transfer or listener failure leaves dispatch
pending. The next successful transfer completes the retained work even if
SDL supplied no new events.

Six alternating GCC Release pairs used SDL's dummy video backend with a
single allowed CPU. Each process timed nine samples of 2,500 retention
calls and verified the original queued order and eventual release. The
motion cases include pushing and consuming one motion record per iteration
behind the same retained queue. Values are medians of the per-process
median client-thread CPU time per call.

| Unread records | SDL arrivals per call | Before | After |
| --- | --- | ---: | ---: |
| 0 | None | 31.0 ns | 30.6 ns |
| 0 | One motion | 118 ns | 118 ns |
| 128 | None | 204 ns | 30 ns |
| 128 | One motion | 412 ns | 237 ns |
| 2,048 | None | 7.88 µs | 0.029 µs |
| 2,048 | One motion | 18.60 µs | 9.91 µs |

Motion consumption still visits earlier records to preserve the first
matching occurrence. This change removes the extra dispatch pass. The
Frame/Canvas test checks listener failure, port replacement, and retry
after an unsupported SDL head interrupted a transfer. The profiling
scene above spent about 0.9 µs per frame retaining events, before this
optimization.
[Per-process event timings](../../tests/benchmarks/display_update_wsl.json)

## Fragment shader trial

The trial used front tint for unlit or one-sided materials and skipped
the secondary-color input when it was unused. Sixty-two successful native
raster cases matched byte for byte. Both binaries reached the same
array-normal assertion, which still expected the older Mesa profile.
The test now checks retained direct normals on the recognized Mesa 26.2.4
device.

Four of six timed triplets had no new Chunk loads in any variant. Both
builds included the event transport change. The shader trial ran at
89.04 FPS with a 13.98 ms frame-interval p99. The baseline measured
90.62 FPS and 13.33 ms, and its unchanged repeat measured 89.56 FPS and
13.40 ms. The trial was reverted.
[Shader timing rows and native comparison counts](../../tests/benchmarks/display_update_wsl.json)

## HUD rectangle preparation and vignette timing

Two reversed process groups measured one diagnostic finish at different
points in the HUD. Elapsed wait rose from 3.25–3.31 ms after projection to
5.32–5.43 ms after the vignette. It stayed near 5.4 ms through the later
HUD draws. The depth-clear call itself returned in about 2 µs on the
client thread. The finish waits include earlier queued work and change
when llvmpipe submits it, so the values are cumulative.

The HUD now uses the existing bounded Tessellator quad writer when the
current renderer holds a compatible scene. It stages the same four
position and UV records, including the original integer wrapping and
binary32 texture coordinates. The same draw follows each rectangle.
The individual vertex calls remain available when the scene check
fails.

Six alternating triplets prepared 23 rectangles and issued 24 native HUD
draws per frame, including the vignette. All 4,140 rectangles in each
measured candidate run reached the bounded writer. The median of the
per-run rectangle preparation times fell from 6.7 to 3.7 µs per frame.
The unchanged repeat measured 6.6 µs. These timings cover CPU vertex
preparation before the native draw. Native draw counts, loaded World
and save receipts matched. In three triplets all variants completed the
180-frame interval without new Chunk loads. The paired FPS differences
changed sign and overlapped the spread of the repeat runs. Three
triplets acquired one additional Chunk in a variant and remain in the
results.

The dedicated 320×240 HUD fixture produced identical default and sleep
overlay PNGs. Its state rows, packed Tessellator data, and blend
observations also matched across the two builds.

A separate fragment-shader trial took a short branch when lighting and
fog were both disabled. The two settled triplets ran at 85.93 FPS with
the trial, 88.29 FPS with the baseline and 88.33 FPS with the unchanged
repeat. Both settled pairs slowed down. The trial was dropped.
[HUD cutoff and per-process rectangle timings](../../tests/benchmarks/hud_replay_wsl.json)

## Iron Door reload

The [resident Chunk changes](light-callbacks.md#reusing-resident-chunks)
reduced lighting time. The settled scene showed no repeatable FPS or p99
improvement. It tests a stationary player after a save and reload. It says
little about exploration, hardware rendering or sustained play.

Each row reports the median of six fresh processes. The first series
alternated the two builds. The second used all six orders of three runs.
The repeat used a byte-identical copy of the baseline executable.

| Series | Build | FPS | p95 ms | p99 ms | First selection ms | Reselect ms |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Pairs | Before | 86.64 | 13.54 | 14.66 | 674.75 | 329.14 |
| Pairs | After | 86.00 | 13.68 | 15.29 | 659.68 | 335.87 |
| Triplets | Before | 87.72 | 13.30 | 14.34 | 644.20 | 351.87 |
| Triplets | After | 88.02 | 13.16 | 13.79 | 617.07 | 352.08 |
| Triplets | Repeat | 88.43 | 13.21 | 14.22 | 617.03 | 341.88 |

No frame exceeded 50 ms in 5,400 intervals. All runs advanced the simulation
at 20 ticks per second within two ticks and recorded zero Chunk misses in
the timed window. Two baseline runs in the triplets held 362 Chunks. All
others held 361. Restricting the triplets to four sets with identical counts
gives 88.27, 87.66 and 88.45 FPS respectively, with p99 of 14.42, 14.02 and
14.36 ms. The first-selection difference also varied between unchanged runs.

Both Release builds used the same observer on Ubuntu under WSL2 with GCC
15.2, Xvfb and software rendering on a Core i9-10900F. Each run starts with
441 authored Chunks, Tiny view distance, Peaceful difficulty and an 854×480
window. The test times each menu selection separately. After pressing the
Button, waiting for release, saving and reloading, it warms up for 120 frames
and records 180 consecutive World and HUD frames. It saves again and checks
the Player and circuit in both copies.

```sh
LP_NUM_THREADS=2 taskset -c 0-5 python3 -B tests/tools/client/test_iron_door_pulse.py \
  --executable build/mc_test_client_iron_door_pulse --assets "$ASSETS" \
  --work-dir "$PRIVATE_DIR" --measure-frames
```

[Process results and executable hashes](../../tests/benchmarks/resident_light_frames.json)
