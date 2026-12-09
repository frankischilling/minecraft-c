# Native frame baseline

The [Windows record](../../tests/benchmarks/client_frame_baseline_windows.json)
contains one fresh native process in the authored Tiny sky-view scene. It uses
the existing [frame observer](../../scripts/benchmarks/client_frames.py), strict
MSVC Release libraries, 854x480, a saved rotation of 180/-30 and ordinary active
simulation. Two seconds of natural warmup precede a 10.0085-second interval.
Physical DISPLAY2 supplies the startup usable-bounds hint; this observer does
not emit a separate post-creation window-geometry receipt.

| Measurement | Observed value |
| --- | ---: |
| Complete frames | 374 |
| Measured FPS | 37.37 |
| Frame p50 | 20.83 ms |
| Frame p95 | 63.34 ms |
| Frame p99 | 134.60 ms |
| Longest frame | 228.71 ms |
| Process CPU time | 10.625 s |

All 374 frames return with retained camera pose, valid foreground and complete
World drawing. The World advances 194 ticks, completing 5,602,720 random block
samples and 194,000 random-display samples. Source and imported assets remain
unchanged during the process. Source saves and normal runtime work remain
enabled; no per-frame screenshots, disk hashing or test assertions run inside
the interval. Reference JVM launches are held while this process runs.

The inclusive tick-batch span averages 8.55 ms per frame, with a 216.23 ms
maximum. The render/update prefix averages 18.16 ms, including 17.66 ms before
the HUD boundary. These host-clock spans include their normal light, Chunk,
render and pacing work. They are not GPU timers or isolated function costs.
No clock overhead is subtracted.

This is a diagnostic baseline, with captured source and library hashes for the
uncommitted runtime. It compares neither implementations nor original-game
frames, and it does not establish an FPS improvement. One process does not
characterize unrestricted play, Far distance, other hardware or frame-time
stability. Earlier rejected frame cohorts retain their own limits in the
[Chunk-rendering record](chunk-rendering.md).

## Complete frames with authored assets

The observer can generate its own textures, fonts and statistics inputs
for the saved World fixture. In an x64 MSVC developer shell with Ninja,
build the SDK target and run one observation on physical DISPLAY2.

```powershell
cmake -S . -B frame-sdk -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DMC_BUILD_CLIENT=ON -DMC_BUILD_CLIENT_AUDIO=ON
cmake --build frame-sdk --target mc_test_workbench_open_shutdown
python scripts/benchmarks/client_frames.py --build frame-sdk --out frame-builds --authored-assets --artifacts frame-runs --rounds 1
```

Use the same observer source and build configuration for both
executables in a comparison.

```powershell
python scripts/benchmarks/client_frames.py --executable before=PATH --executable after=PATH --authored-assets --artifacts frame-runs --rounds 4
```

The report's `frame_interval` measures time from one returned frame to the
next. The first interval starts at the measurement boundary. These intervals
cover the full elapsed time used to compute FPS. Their percentiles and slow
frame counts include delays between callbacks, which `between_frames` reports
separately. `host_frame` measures the time spent inside each frame callback.
Both span host time, including scheduling delays.

Two groups of four alternating Windows Release pairs compared the light
and collision changes. The baseline relinked `queries.c`, `store.c`,
`boxes.c` and `entities.c` from `c34a7c23`. Both builds shared the
observer and the other locally built dependencies. All 16 runs matched
the fingerprints of 28 asset files and 11 save files, the camera pose,
the GPU context and Tiny distance at 854×480.

Every process completed focused, screen-free World frames and advanced
the simulation by 200 or 201 ticks. The measurements follow ordinary
real-time simulation from the same starting scene. The table reports
the medians of each process's frame statistics.

| Windows group | FPS before / after | Frame p95 before / after | Frame p99 before / after |
| --- | ---: | ---: | ---: |
| First four pairs | 108.7 / 123.0 | 17.37 / 15.96 ms | 32.92 / 31.21 ms |
| Four repeats through `--authored-assets` | 121.8 / 129.0 | 16.88 / 16.21 ms | 30.53 / 30.71 ms |
| All eight pairs | 114.8 / 129.0 | 17.16 / 15.96 ms | 32.60 / 31.21 ms |

FPS rose in seven pairs. Frame p95 fell in all eight, and p99 fell in six.
The fixture starts with empty saved Entity lists. The
[crowded collision workload](mob-tick-diagnostics.md#nearby-list-reads-during-collision-queries)
and [fixed light drains](world-queries.md#saved-light-reads-after-acquisition)
exercise the two changes independently.

## Complete frames at Far distance

Add `--view-distance far` to run at Far distance. The runner writes the
setting before startup and checks the loaded setting against the request.
The authored save includes 1,369 populated Chunks from −18 through 18 on
each axis. Tiny keeps the existing 289-Chunk fixture. Each cohort uses
one distance, and qualification requires matching saves, camera and
graphics settings across its processes.

```powershell
python scripts/benchmarks/client_frames.py --executable current=PATH --authored-assets --view-distance far --artifacts far-runs --rounds 3
```

One Windows Release smoke run at 854×480 on DISPLAY2 completed 656 frames
and 200 World ticks, measuring 65.52 FPS. The live Provider held 413
Chunks at the end of warmup and 549 at the end of timing.

Three separate runs used host-clock measurements around the display
update, World drawing, Light drain and section compile calls. Each
run returned 200 or 201 World ticks and 2,125–2,147 section compile
calls during the measured frames.

| Time per frame | Range of medians across three profiles |
| --- | ---: |
| Complete frame | 14.84–14.97 ms |
| World drawing, including section compiles | 13.41–13.65 ms |
| Section compiles | 8.69–8.80 ms |
| SDK display update | 0.29 ms |
| Light drain | 0.001 ms |

Section compiles took 8.96–9.06 ms at the median on zero-tick frames and
4.45–4.51 ms on tick-bearing frames. This profile covers the stationary
save while its renderer builds sections over successive frames.

### Compile and dirty-queue timing during movement

Two Windows traces at `de712fda` measured ten seconds of forward movement at
854×480 with authored assets. Each returned 200 World ticks and completed the
normal pause-menu save. Nested timers measured section compilation separately
from the rest of the dirty-queue update. All 4,376 frame rows matched their
timing and work records.

| Warmup | Frames | Median frame | Median section compile | Median update outside compile | Section compile p99 |
| --- | ---: | ---: | ---: | ---: | ---: |
| 2 s | 719 | 13.805 ms | 7.689 ms | 0.155 ms | 8.855 ms |
| 25 s | 3,657 | 2.003 ms | 0.000 ms | 0.003 ms | 8.331 ms |

The early run spent most of its median frame in section compilation. After
25 seconds the median frame compiled no sections, and occasional compilation
still appeared in the slowest frames. The uninstrumented early control
completed timing and movement, then missed the save confirmation. These
traces locate the cost inside the update and supply no speedup comparison.

### Block descriptions during section compilation

Pass selection now supplies its Block description to the renderer for the
same Block. The renderer still captures the type before updating the Block's
bounds. Independent render calls get their description through the existing
dispatch.

Eight alternating Windows Release pairs compiled authored 15×16×15
sections with flat lighting, at 21 measured compiles per fixture and
process. Timings cover the compile call. Pass counts, vertex counts and
hashes of the complete vertex batches matched.

| Authored section | Median before / after | p95 before / after |
| --- | ---: | ---: |
| 64 solid Blocks | 92.8 / 92.6 µs | 95.3 / 95.5 µs |
| Filled with solid Blocks | 2.424 / 2.425 ms | 2.636 / 2.516 ms |
| Alternating solid Blocks and Ice | 8.460 / 8.369 ms | 9.206 / 8.961 ms |

Two groups of four alternating Far-distance pairs used the same observer,
save and textures. The first tested the render-description change in a
prototype, and the repeat compiled the production source. All 16 runs
returned complete focused frames and advanced World time by 200 or 201
ticks. The table shows the median of the per-process statistics.

| Windows group | FPS before / after | Frame p95 before / after | Frame p99 before / after |
| --- | ---: | ---: | ---: |
| First four pairs | 66.68 / 68.44 | 16.54 / 16.07 ms | 17.75 / 17.14 ms |
| Four repeats | 68.20 / 69.21 | 16.16 / 16.00 ms | 17.38 / 17.10 ms |
| All eight pairs | 67.93 / 69.21 | 16.25 / 16.00 ms | 17.56 / 17.10 ms |

FPS rose in seven pairs, while p95 and p99 fell in six. The median of
each run's longest frame rose from 19.48 to 21.09 ms.

### Longest frames while sections compile

Four further pairs timed both renderer revisions around the World draw,
section update, section compile, Display update and retirement calls.
All eight intervals used the same authored Far save and advanced 200
World ticks. The median of each process's longest frame went from
18.26 to 19.07 ms in this instrumented cohort.

The longest earlier frame took 21.20 ms with no World tick, and two
section compiles took 14.71 ms of that frame. The longest later frame
took 21.79 ms. Its single tick batch took 5.30 ms, and the World draw
took 15.58 ms, including one 9.51 ms section compile.

Across 5,481 measured frames, previous-frame draw retirement took at
most 0.070 ms. Section-child retirement took at most 0.064 ms in a
frame, and Display list publication at most 0.020 ms. Each measurement
uses the host clock. The frame and World-draw spans include nested work.

Three profiles of the later revision also timed individual World tick
calls. The median tick batch took 5.21–5.43 ms on frames that ran a tick.
Random block work took 2.62–2.72 ms at the median, and spawning took
1.80–1.86 ms. The longest frame in those profiles took 24.67 ms,
including an 8.92 ms tick batch and a 14.40 ms World draw. Within that
tick, random block work took 4.14 ms and spawning took 3.17 ms.

### Renderer source-frame updates

The Block renderer now inlines its two small operations for recording
the current program counter and popping a completed call frame. The
same checks protect an empty or failed frame stack.

Eight alternating Windows Release pairs measured 168 compiles per
fixture and variant. The authored sparse section went from 92.6 to
91.7 µs at the median. The solid section went from 2.418 to 2.401 ms,
and the mixed solid-and-Ice section went from 8.471 to 8.184 ms.
Pass counts, vertex counts and hashes of the complete vertex batches
matched for all three fixtures.

Two groups of four alternating Far frame pairs used the same stationary
authored save and graphics settings. The second group built the
production source. All 16 runs finished and advanced 200 or 201 World
ticks.

| Windows group | Median FPS before / after | Frame p95 before / after | Frame p99 before / after |
| --- | ---: | ---: | ---: |
| First four pairs | 68.79 / 69.66 | 15.99 / 15.86 ms | 17.12 / 16.95 ms |
| Four repeats | 68.61 / 69.44 | 16.05 / 15.90 ms | 17.25 / 17.53 ms |
| All eight pairs | 68.67 / 69.44 | 16.05 / 15.89 ms | 17.25 / 17.17 ms |

FPS rose in seven pairs, p95 fell in six, and p99 fell in three.
Across all eight pairs, the median of each run's longest frame
fell from 20.11 to 19.50 ms.

### Spawn candidate indexing trial

The trial reused the random Chunk tick's call-local coordinate index during
spawning. It stored ledger positions, preserved Set traversal and version
checks, and scanned the ledger above 512 entries or when a probe ran out.
The trial replaced two objects from baseline `3a9f04bb` in an MSVC Release
client build with the standard frame observer.

Eight alternating pairs measured nine authored spawn cases per process. The
40 resident samples per build rejected spawn predicates. The 32 cold samples
per build included Chunk acquisition and publication. Candidate visits, Random
draws and final spawning Random state, constructor and rejection counts, and
publications matched across all pairs. Each process also checked its later
random-block work independently.

| Spawning workload | Median before / trial | p95 before / trial |
| --- | ---: | ---: |
| Resident Chunks, rejected predicates | 0.785 / 0.753 ms | 0.854 / 0.805 ms |
| Cold acquisition and publication | 59.27 / 59.54 ms | 62.19 / 63.29 ms |

Two groups of four alternating Far pairs used the same authored save, textures,
854×480 viewport and fixed camera on `DISPLAY2`. All 16 runs passed the observer
checks and advanced 200 World ticks. The table reports the median of each
per-process statistic.

| Windows group | FPS before / trial | Frame p95 before / trial | Frame p99 before / trial | Longest frame before / trial |
| --- | ---: | ---: | ---: | ---: |
| First four pairs | 68.23 / 67.94 | 16.14 / 16.30 ms | 17.06 / 17.31 ms | 17.94 / 21.11 ms |
| Four repeats | 68.11 / 67.94 | 16.20 / 16.27 ms | 17.36 / 17.48 ms | 19.62 / 20.81 ms |
| All eight pairs | 68.18 / 67.94 | 16.17 / 16.30 ms | 17.12 / 17.43 ms | 18.62 / 20.85 ms |

Four more pairs ran the same baseline binary under both labels. Median FPS
was 68.03 and 68.07. Individual runs ranged from 66.54 to 68.73 FPS, and
their longest frames ranged from 18.47 to 22.86 ms.

World tick batch p99 fell from 6.73 to 6.38 ms across the eight pairs. The
pre-HUD span p99 rose from 16.05 to 16.30 ms. Two trial runs peaked on a
frame with zero World ticks, and the pre-HUD span accounted for over 97% of
both frames. That span includes draw, display update and pacing. The cause of
the longer tails remains uncertain. The index remains a prototype.

### Far draw, display swap and pacing

Four alternating pairs on Windows measured `21682c1e` with the standard
observer and a diagnostic build. Both builds used the same MSVC Release
inputs, authored Far save, procedural textures and 854×480 fixed view on
`DISPLAY2`. All eight runs passed focus, camera and World tick checks. The
diagnostic build collected host-clock spans in memory and wrote them after
timing. Median FPS was 68.89 with the standard observer and 69.77 with the
diagnostic build. This comparison checks the profiling setup.

| Host time in 2,788 profiled frames | Median | p99 | Maximum |
| --- | ---: | ---: | ---: |
| World draw | 12.97 ms | 15.32 ms | 21.44 ms |
| Section updates, including compiles | 8.49 ms | 10.22 ms | 15.22 ms |
| Section compiles | 8.35 ms | 9.78 ms | 14.78 ms |
| SDK display update | 0.269 ms | 0.673 ms | 1.708 ms |
| `SDL_GL_SwapWindow` | 0.021 ms | 0.295 ms | 1.070 ms |
| Display messages and input processing | 0.009 ms | 0.013 ms | 0.086 ms |

The longest frame took 22.16 ms. It ran no World tick and spent 14.78 ms
in eight section compiles. The swap took 0.026 ms. In the longest frame
with a World tick, the tick took 7.73 ms and one section compile took
4.41 ms of the 18.91 ms frame. The spans are nested host measurements.
The swap presented the preceding frame before the current World draw.
Every profiled frame ran with performance mode 1, which sets the section
update deadline. The World-render and inactive sleep paths were never called.

Two 45-second profiles of the same scene each completed 900 World ticks.
The last section compile started 20.78 seconds into timing in both runs.
Between seconds 25 and 45 the renderer compiled no sections. In those
five-second windows, median frame time ranged from 2.11 to 2.14 ms and
p99 ranged from 7.75 to 8.13 ms. The default benchmark window samples the
initial section build in this scene. After settling, every frame at or above
p99 included a World tick. The two longest measured frames in this period
took 12.38 and 11.31 ms, including tick batches of 7.01 and 8.47 ms.

Use a longer warmup when measuring the settled view. A freshly built observer
accepts 2 to 90 seconds. The benchmark checks the warmup duration in its
receipt before comparing the ten-second timed intervals.

```powershell
python scripts/benchmarks/client_frames.py --executable current=PATH --authored-assets --view-distance far --warmup-seconds 25 --artifacts far-settled --rounds 3
```

Two runs with the 25-second warmup measured 405.65–409.20 FPS with p99
frame times of 8.17–8.19 ms. Both timed intervals ran 200 World ticks.

### Random block ticks after Far settles

The [random block sample changes](world-queries.md#random-block-sample-dispatch)
were compared in four Windows Release pairs with the same authored save,
textures, 854×480 view and 25-second warmup. The executables shared the
observer and replaced only the scheduler and Registry runtime objects.
Every measured interval completed 200 World ticks with the camera fixed.

| Median of per-run statistics | Before | After |
| --- | ---: | ---: |
| FPS | 407.88 | 415.59 |
| Frame p50 | 2.103 ms | 2.132 ms |
| Frame p95 | 4.141 ms | 3.518 ms |
| Frame p99 | 7.945 ms | 6.785 ms |
| Longest frame | 11.144 ms | 9.897 ms |

FPS, p95, p99 and the longest frame improved in all four pairs. Frame p50
rose in all four. This cohort measures the stationary Far scene after the
initial section queue has drained. Every reported FPS string counted zero
Chunk updates.

Three repeats used the compiled production objects. Median FPS rose from
378.87 to 380.21, and median p99 fell from 9.11 to 7.36 ms. Frame p50 rose
from 2.191 to 2.253 ms. Four runs reported Chunk updates in the first FPS
string and every later string reported zero. Across the last eight seconds
of each run, median p99 fell from 9.12 to 7.30 ms, with lower p99 in all
three pairs.

Three instrumented pairs timed 600 ticks per build in the same scene. Median
tick batch time fell from 5.226 to 4.165 ms. The random block phase fell from
2.645 to 1.583 ms, and its sample loops fell from 2.296 to 1.233 ms. Those spans
are nested. Spawning measured 1.820 and 1.834 ms. The longest instrumented
frame rose from 11.255 to 13.639 ms, with 4.389 ms in its tick batch.

Four additional pairs used the default two-second warmup and included the
initial section work. Median FPS rose from 68.55 to 69.98 and median frame
p99 fell from 17.56 to 16.78 ms. Both improved in all four pairs. The longest
frame improved in two pairs and rose in two.

### Mob spawning position reads

Three Windows profiles at `585897da` captured 601 World ticks after a
30-second Far warmup. The camera stayed fixed and the FPS strings all
reported zero Chunk updates. The timers bracket individual calls and
contribute to the absolute timings. Position checks are part of trials
and include solid-support and material reads.

| Work per tick | Median calls | Median host time |
| --- | ---: | ---: |
| Spawning | 1 | 2.158 ms |
| Biome lookup | 867 | 0.423 ms |
| Weighted spawn entry | 867 | 0.088 ms |
| Spawn position checks | 3,480 | 0.821 ms |
| Solid-support reads | 4,443 | 0.972 ms |
| Material reads | 486 | 0.053 ms |

The solid-support count includes the initial candidate filters as well as
the trial positions. These measurements overlap within the scheduler.

Eight Windows Release pairs compared a lighter solid-support read in the
authored scheduler cases. It uses the Block array captured before acquisition
and copies a diagnostic record to the spawning caller on failure. The measured
prefixes matched in candidate visits, Random draws and end state, constructors,
rejections and publications.

| Spawning workload | Samples per build | Median before / trial | p95 before / trial |
| --- | ---: | ---: | ---: |
| Resident Chunks, rejected predicates | 40 | 0.800 / 0.767 ms | 0.884 / 0.910 ms |
| Cold acquisition and publication | 32 | 60.37 / 59.57 ms | 63.77 / 61.67 ms |

Four Far pairs with separate builds reduced the median World tick batch from
4.230 to 3.996 ms, with a decrease in every pair. Median FPS went from 387.56
to 377.41 and frame p99 went from 7.62 to 7.69 ms. FPS and p99 improved in two
pairs each. The median frame with no World tick rose from 2.192 to 2.264 ms.

Three more pairs used a byte-identical executable that selected the
solid-support path only for spawning. Median tick batches fell from 4.198 to
3.955 ms, and frame p99 fell from 7.86 to 7.25 ms. Both fell in every pair.
Median FPS was 388.81 with the original path and 388.78 with the trial path.
All reported FPS strings in both cohorts counted zero Chunk updates.

Two repeats used normal CMake Release libraries. Median Far FPS rose from
385.87 to 391.73, frame p99 fell from 7.59 to 7.24 ms, and the median tick
batch fell from 4.214 to 3.914 ms. Both pairs improved on those three
metrics. All reported FPS strings counted zero Chunk updates. The native
controls checked failure records and the spawning caller's error buffer on
success. A callback test replaced the Block array during acquisition.

### Single-point Biome sampling

The [octave sampler](../world/simplex.md) handles a 1×1 fill without going
through the nested grid loops for each layer. Spawning still goes through the
World manager's ordinary chunk lookup and updates its climate arrays.

Three Windows MSVC Release processes per build ran the native World manager
fixture with a warmed registry and single-element climate buffers. Each
sample repeated 867 lookups 220 times and divided the host time by 220. The
coordinates covered three 17×17 chunk squares centered at `(0, 0)`,
`(29, -31)` and `(58, -62)`. Each process first hashed the three climate
values and the returned Biome kind at every coordinate. All hashes matched.

Three more processes per build first grew the climate buffers to 256 elements.
The same lookup hashes matched, and every reused climate buffer had a
positive-zero tail after each checked lookup.

| Time per 867 lookups, 27 samples per build | Median before / after | p95 before / after |
| --- | ---: | ---: |
| Single-element buffers | 0.379 / 0.339 ms | 0.415 / 0.366 ms |
| Reused 256-element buffers | 0.411 / 0.372 ms | 0.438 / 0.400 ms |

Four alternating Far pairs used the same Windows Release observer and
libraries with only the simplex object replaced. All eight runs used the
authored 854×480 scene and fixed camera on `DISPLAY2`. After the 30-second
warmup, each run advanced 200 World ticks and every FPS string reported
zero Chunk updates.

| Median of per-run statistics | Before | After |
| --- | ---: | ---: |
| FPS | 390.14 | 390.00 |
| Frame p50 | 2.183 ms | 2.208 ms |
| Frame p95 | 6.040 ms | 5.985 ms |
| Frame p99 | 7.647 ms | 7.241 ms |
| Longest frame | 11.755 ms | 10.206 ms |
| World tick batch p50 on tick-bearing frames | 3.972 ms | 3.862 ms |

Frame p99 and World tick batch p50 fell in three of the four pairs. Median
FPS was nearly level. Two repeats used normal CMake Release libraries, with
only `mc_world.lib` changing. Both repeats lowered frame p99 and tick batch
p50. Their median frame p99 went from 7.621 to 7.524 ms and tick batch p50
went from 4.004 to 3.890 ms. Median FPS went from 393.25 to 391.56, and
the median longest frame rose from 10.175 to 10.582 ms. The frame comparisons
cover one settled scene.

## World save validation and compression

The World save checks the live descriptor and cache after each callback.
The next operation can use that result until it calls another callback.
Direct chunk-save callers still validate at entry. The metadata and region
compressors allocate their bounded zlib workspace without first clearing
it. zlib initializes its workspace, as it does with its desktop allocator.
[zlib stream allocation](https://zlib.net/manual.html)

Eight alternating MSVC Release pairs measured each fixed workload with the
same workload object and separate runtime libraries. The clean-cache case
ran all metadata callbacks with no disk I/O and checked all cache entries
and chunk save timestamps. The region cases wrote a 32-byte byte-array
payload through the complete region output path for 1,024 fresh-slot
commits or 3,000 same-slot rewrites.

| Workload | Median before | Median after |
| --- | ---: | ---: |
| World save with 784 clean Chunks | 30.30 µs | 14.46 µs |
| World save with 1,369 clean Chunks | 75.60 µs | 35.25 µs |
| Rewrite one resident region slot | 46.04 µs | 26.27 µs |
| Write fresh slots in a region | 89.25 µs | 52.62 µs |

All pairs improved. Region write counts, bytes written, and final file
bytes outside the timestamp table matched. The table contains actual
wall-clock timestamps. The fixed work measures save infrastructure for
clean caches and short payloads on one machine.

Two instrumented Far pairs used the same observer and scheduler objects,
authored scene, and fixed camera. Each 30-second interval followed a
30-second warmup and captured 600 ticks and 15 autosaves. The observer
matched each save span to its frame using the returned tick counts.

| Median of per-run statistics | Before | After |
| --- | ---: | ---: |
| Autosave p50 | 2.161 ms | 2.141 ms |
| Autosave p95 | 2.644 ms | 2.633 ms |
| Save-bearing frame p50 | 7.848 ms | 7.879 ms |
| Longest save-bearing frame | 8.496 ms | 8.710 ms |
| Frame interval p99 | 5.729 ms | 5.742 ms |
| FPS | 518.25 | 523.07 |

Median save spans fell in both pairs. The longest save-bearing frame grew
in both pairs, and overall frame p99 improved in one. The 19.818 ms frame
in the first baseline run occurred between autosaves. These intervals cover
one stationary scene with a settled cache.

### Region header reads and writes

The live save handler reads each region's two 4 KiB header tables in blocks.
Creating a header writes two 4 KiB sectors. A new-region control counted
8,192 reads and 8,192 writes before the change and two of each after it.
Both builds transferred 8,192 bytes in each direction.

Sixteen alternating Windows Release pairs ran `mc_test_source_regions`
against fresh copies of the same fixture. Each process opened a stored region,
read records, observed an in-place payload update, flushed the cache, and
created an empty region. Elapsed time includes process startup. The median
fell from 63.06 to 5.96 ms, with a decrease in all sixteen pairs. Console
output and the resulting region files matched byte for byte.

Three alternating rounds on an i9-10900F and RTX 3060 compared the baseline,
the header and Chunk-cache scan fixes, and those fixes with a reusable vertex
conversion buffer. All nine runs matched the authored Far scene at 854×480
and returned 200 World ticks after the two-second warmup. The table shows
the median of each run's statistics.

| Build | FPS | Frame p95 | Frame p99 | Longest frame |
| --- | ---: | ---: | ---: | ---: |
| Baseline `9530fac5` | 72.33 | 15.59 ms | 16.55 ms | 17.19 ms |
| Header and Chunk-cache fixes | 72.24 | 15.32 ms | 16.42 ms | 17.93 ms |
| With conversion-buffer trial | 71.02 | 15.60 ms | 16.52 ms | 17.84 ms |

The conversion-buffer trial removed allocations on repeated draws while
producing identical upload bytes. It measured lower FPS in all three
rounds than the fixes alone and was dropped. One run in the earlier cohort
overlapped a source-input edit, so that cohort did not qualify. The header
timing targets region acquisition and does not establish a frame-rate gain.

## Fixed-input observer

Build both comparison executables with the same observer source. The runner
selects physical `DISPLAY2` before launching and checks the bounds of the
Frame and Canvas before world selection and after timing. It alternates the
executable order and retains every attempt.

The observer drops nonzero mouse deltas during setup, then filters gameplay
keyboard and mouse events during warmup and timing. Window focus and close
events still reach the client. Normal tick, draw and swap paths run, and each
timed frame checks the Player's position and rotation against the entry pose.
This measures steady frames for a stationary scene. Input latency and active
play require separate measurements.

Three alternating Windows MSVC Release pairs on the i9-10900F and RTX 3060
passed with matching poses, active World work and both windows on `DISPLAY2`.
The baseline rebuilt two objects from before the lookup optimization. Both
executables shared the observer, the other runtime objects and the resource
fixture. All six runs used Tiny distance at 854×480.

| Round | Before FPS | After FPS | Before p95 (ms) | After p95 (ms) |
| --- | ---: | ---: | ---: | ---: |
| 1 | 27.12 | 26.89 | 90.79 | 86.82 |
| 2 | 21.11 | 26.60 | 111.77 | 83.61 |
| 3 | 24.03 | 28.03 | 108.40 | 74.36 |
| Median | 24.03 | 26.89 | 108.40 | 83.61 |

The first round's FPS fell slightly, while p95 improved in all three rounds.
The sample covers one stationary scene on one machine.

A second cohort balanced executable order over four pairs. All eight runs
kept the timed camera pose, but one baseline run lost native foreground and
paused World simulation. That cohort has no aggregate FPS comparison.

## World-frame storage reuse trial

The trial kept one retired World-frame allocation per renderer. A later
call cleared and reused it. A call entered spare storage after child
retirement and release of its renderer hold. A call with the final renderer
hold freed both allocations at retirement.

The Windows MSVC Release call occupies 472,344 bytes. Twelve alternating
native samples at that size ran 5,000 operations each. The median fell from
11.50 µs for allocation and free to 8.76 µs for clearing preallocated storage.
Each operation checked and touched the first and last bytes. Clearing reused
storage was faster in every pair. This isolates the allocation and clear costs.

The trial passed six focused Windows Release tests, four Linux Clang
ASan/UBSan tests, and the ten-load Windows save and reload profile. The
World-frame control covered refused retirement, state clearing on reuse,
and release of the frame's final renderer hold.

Four alternating Windows Release pairs used the same authored Far scene,
camera, assets and observer. All eight runs advanced 200 World ticks after
a 30-second warmup. Each run qualified on `DISPLAY2` at 854×480.

| Median of per-run statistics | Before | Trial |
| --- | ---: | ---: |
| FPS | 491.43 | 488.12 |
| Frame interval p95 | 3.183 ms | 3.239 ms |
| Frame interval p99 | 6.275 ms | 6.738 ms |
| Longest frame interval | 8.828 ms | 9.917 ms |

Frame interval p99 rose in all four pairs. Every measured frame stayed below
16.67 ms. The trial was dropped because the full client had longer frame
times despite less allocation work in the fixed-size benchmark.
All 394 frames in the slowest 1% of the eight runs processed a tick. The
median tick batch on tick-bearing frames went from 3.661 to 3.769 ms across
the paired runs.

## Frame report parsing

The observer splits the captured output into lines once. Each timing
distribution sorts its samples once and uses that order for p50, p95 and
p99. Means still sum samples in capture order.

Fourteen alternating Windows Python 3.14 pairs replayed the eight Far
captures above, totaling 39,031 frame rows. Median parsing time fell from
390.95 to 304.15 ms. Each pair was faster, and both parsers reproduced every
retained summary exactly. This measures report processing after capture.

## World scheduler costs in the settled Far scene

A Windows MSVC Release observer timed the existing World scheduler and its
children with QPC. The timed calls wrote samples to memory and the observer
emitted them after the capture. The baseline and instrumented builds shared
the authored 854×480 scene on `DISPLAY2` and advanced 200 World ticks each
after a 30-second warmup. Frame interval p99 moved from 6.723 to 6.806 ms
with the timers enabled. The table includes timer overhead. The spawn
candidate collection is part of spawning and the rows do not add up to the
scheduler's percentiles.

| World tick phase | p50 | p99 |
| --- | ---: | ---: |
| Scheduler | 3.177 ms | 5.262 ms |
| Spawning | 1.556 ms | 1.841 ms |
| Spawn candidate collection | 0.046 ms | 0.063 ms |
| Random block ticks | 1.539 ms | 2.088 ms |
| Scheduled block ticks | 0.002 ms | 0.003 ms |
| Provider tick | 0.053 ms | 0.120 ms |
| Save | 0.000 ms | 2.155 ms |

Spawning and random block ticks contributed similar median time. Spawn
candidate collection accounted for little of the spawning time. This capture
covers settled play with one stationary Player and one save cadence.

### Random tick Chunk capture reuse trial

The trial stored one reusable Chunk capture in each World random-tick call.
It still released the Chunk and its views at the end of each successful visit
and retained a failed capture until the owning call retired. Windows Release
and Linux Clang ASan/UBSan passed the focused Chunk, random block and World
scheduler tests. One initial Windows scheduler run failed while writing a
fixture region. Three repeats at the original path passed.

Eight alternating Windows Release pairs per workload measured 112 samples
per build. Each sample visited 361 Chunks and made 28,880 random block
samples. Both builds passed the work and state checks.

| Fixed workload | Median before / trial | p95 before / trial |
| --- | ---: | ---: |
| Air, ambient countdown active (`air_qhigh`) | 1.722 / 1.746 ms | 2.162 / 2.176 ms |
| Stone, ambient countdown zero (`stone_q0`) | 1.913 / 1.741 ms | 2.451 / 2.498 ms |

Four Far pairs used the same observer, assets and support objects. Only
`mc_simulation.lib` differed among the linked libraries. In the third pair,
the baseline window owned native foreground but the client was paused for all
3,525 frames and World time did not advance. That run invalidated the cohort.
The other pairs each qualified independently and advanced 200 World ticks per
run.

| Pair | Before / trial FPS | Before / trial frame interval p99 |
| --- | ---: | ---: |
| 1 | 480.74 / 486.68 | 6.712 / 6.666 ms |
| 2 | 478.02 / 480.76 | 6.296 / 6.468 ms |
| 4 | 487.12 / 468.80 | 6.077 / 6.929 ms |

The trial was dropped. It improved the Stone median and produced slower
frame p99 in two of the three qualified pairs.

### Warm Biome table lookups

A ready Biome Registry reads its live table without repeating class admission.
For nonnegative binary64 encodings through 1.0, both truncated products and
the index fit in C's integer ranges. Other doubles use Java conversion and
wrapping. The encoding guard preserves the floating-point flags of quiet-NaN
inputs. The table and floating-point checks run for every lookup.

Six Windows MSVC Release groups compared 867 chunk coordinates per pass on
one thread pinned to a logical CPU. Each group repeated the original binary as
a control. The returned Biome, all three climate bit patterns, reference-array
identity and suffix, and positive-zero climate suffixes matched in every run.

| Workload | Median cycles per lookup, before / after | Median reduction within paired groups | Original repeat |
| --- | ---: | ---: | ---: |
| Direct table, one-element climate inputs | 38.51 / 17.24 | 55.8% | −5.0% |
| Direct table, reused 256-element climate inputs | 38.42 / 16.43 | 57.7% | −2.5% |
| Complete Chunk Manager sample, one-element arrays | 1,520 / 1,532 | 1.1% | −1.7% |
| Complete Chunk Manager sample, reused 256-element arrays | 1,709 / 1,694 | −0.6% | −2.0% |

The direct lookup used fewer cycles in all six groups at both array sizes. The
complete sampler moved within repeat-run variation. The
[Windows timing receipt](../../tests/benchmarks/biome_lookup_windows.json)
includes the raw runs, binary hashes, and earlier arithmetic and class
admission trials. A regression check confirms the prior range guard set the
invalid-operation flag on quiet NaNs and the encoding guard preserves it.

### Cost within spawning

An ordered trace of 200 settled Far-view ticks recorded 173,400 point
samples. Every tick traversed the same 289 coordinates in the same order
for three categories. The second and third visits account for 115,600
of the sample calls. A tick-local scratch array can reuse the raw climate
values on those visits while the World still updates the real climate
arrays and performs the Biome lookup. The array is limited to 512 slots
and uses about 14 KiB in the traced one-player scene.

Single-point climate fills also use the bounded integer arithmetic
justified by their signed coordinate range, layer offsets and fixed scales.
In the Windows MSVC Release experiment, six paired groups replayed the
traced 867-call order. Every timed process used ten samples, discarded two
warmups and was compared with a repeat of the original executable.

| Climate and reference buffers | Median cycles per lookup, before / after | Paired reduction | Original repeat |
| --- | ---: | ---: | ---: |
| One element | 1,758 / 794 | 54.7% | 1.5% |
| Reused 256 elements | 2,016 / 1,002 | 48.4% | −1.2% |

The independent bounded-point trial reduced cycles by 7.2% and 7.9%.
The replay trial alone reduced cycles by 53.3% and 49.6%. Biome identities,
binary64 climate values and array suffixes matched in every run. The
[Windows receipt](../../tests/benchmarks/spawn_climate_replay_windows.json)
includes the captured order, object bindings and raw timing groups.

### Earlier spawning profile

The same authored Far scene ran another 200-tick Windows Release capture
with timers around individual spawning calls. Frames used the same fixed
pose and 30-second warmup. Frame interval p99 was 5.931 ms with the ordinary
observer and 6.033 ms with the additional timers. Each measurement includes
timer overhead, and several timed calls are nested.

| Spawning work per tick | Median calls | p50 | p99 |
| --- | ---: | ---: | ---: |
| Complete spawning phase | 1 | 1.889 ms | 2.182 ms |
| Biome lookup | 867 | 0.384 ms | 0.463 ms |
| Weighted selection | 867 | 0.085 ms | 0.119 ms |
| Bounded draws and coordinate updates | 3,462 groups | 0.172 ms | 0.204 ms |
| Position predicates | 3,462 | 0.599 ms | 0.718 ms |
| Solid-support reads | 4,443 | 0.695 ms | 0.818 ms |
| Material reads | 483.5 | 0.053 ms | 0.066 ms |

### Constant-bound random draws

The public bounded Random function and the World spawning caller use the same
private implementation. The compiler can specialize it for the caller's
constant bounds. The rejection loop, state transitions, and Gaussian cache
handling follow the same code.

Eight alternating MSVC Release pairs measured 112 samples per variant in a
mixed constant-bound loop. Each sample made nine million draws. The sum of
the outputs, final generator state, and Gaussian cache matched. Median time
fell from 2.748 to 1.389 ns per draw, and p95 fell from 2.882 to 1.490 ns.

A separate trial inlined the ready Registry check for solid-support reads.
Eight fixed-work pairs held the same resident Chunk, checked returned values,
and verified diagnostics, owner holds and Random state. The median moved
from 54.495 to 54.062 ns per read and p95 from 55.952 to 55.899 ns. The
Registry trial was dropped after this small result.

Four settled Far pairs initially measured both changes together. All eight
runs advanced 200 ticks. Median tick batch time on tick-bearing frames moved
from 3.580 to 3.554 ms. Median frame interval p99 moved from 5.797 to
5.734 ms and improved in two pairs. Median FPS moved from 518.30 to 516.11.

Two further pairs isolated the Random change in the normal Release client.
All four runs used the same fixed Far scene after a 30-second warmup and
advanced 200 World ticks each.

| Median of per-run statistics | Before | After |
| --- | ---: | ---: |
| FPS | 511.59 | 519.69 |
| Frame interval p95 | 2.672 ms | 2.575 ms |
| Frame interval p99 | 5.833 ms | 5.754 ms |
| Longest frame interval | 8.509 ms | 8.609 ms |
| Tick batch p50 on tick-bearing frames | 3.588 ms | 3.620 ms |

FPS and frame interval p99 improved in both pairs. The longest interval and
tick batch medians rose slightly. A separate instrumented pair used the
same observer source and frozen dependency libraries. Both runs advanced
200 ticks. Median time for the six draws and coordinate updates fell from
49.58 to 43.53 ns per group, including the timers. There were 3,462 and
3,486 groups per tick at the median, before and after. The comparisons
cover one settled scene.

### Two bound-one draws during spawning

A trial combined the two Random state updates in each vertical trial
coordinate. Both draws return zero. The native controls matched the next
draw, Gaussian cache and complete spawning receipts, including
publication and constructor state.

Eight pairs moved the resident spawning median from 0.659 to 0.648 ms.
The paired median fell 1.34%, with seven faster pairs. The paired median
for the publication workload rose 0.75%. Repeating the baseline binary
in both slots varied by 2.20% and 0.76% at the median absolute difference
in those workloads. The trial was reverted.

### Weighted spawn selection and client tick setup

Weighted spawn selection borrows the current list storage for one pick.
It visits the same entries in order, wraps the total and remainder, and
draws from the current World Random once when the list is nonempty and its
total is positive. It builds the detailed error record on failure and
clears the caller's diagnostic on success. Authored controls cover empty
and replaced lists, null and replaced entries, and weight overflow.

The client World tick resets the diagnostic fields around the inactive
Entity child payload. The Entity tick publishes its own report at return.
The client cleanup test poisons the inactive payload before two World-less
ticks and checks that an active retained child still blocks reuse.

Eight alternating Windows Release pairs per workload replaced one object
at a time. Weighted selection timed seven samples of 55,488 picks per
process and list length. Entry identity, output hashes and final Random
state matched. The client setup workload timed seven samples of 1,024
World-less ticks per process and checked the returned value fields.

| Fixed workload | Before median | After median |
| --- | ---: | ---: |
| Weighted pick, two entries | 47.30 ns | 24.69 ns |
| Weighted pick, six entries | 74.11 ns | 34.24 ns |
| Client tick with no active World | 10.52 µs | 3.66 µs |

All eight pairs were faster for each workload. The setup change skipped
363,440 of the tick record's 572,352 bytes on this build.

The combined client build used the same observer at 854×480 and Far
distance. Four qualified settled pairs each ran 200 World ticks after
a 30-second warmup and reported zero Chunk updates. A test-helper hash
changed during one attempt, invalidating that pair. The table uses its
repeat with frozen inputs and the other three qualified pairs.

| Median of per-run results | Before | After |
| --- | ---: | ---: |
| FPS | 524.23 | 528.71 |
| Frame interval p99 | 5.613 ms | 5.669 ms |
| Host frame p99 on frames that ran a tick | 7.824 ms | 7.732 ms |
| Longest frame interval | 8.721 ms | 10.767 ms |

FPS improved in all four pairs. Frame interval p99 and tick-bearing host
frame p99 each improved in three. The longest interval rose in three.
The largest interval over all runs fell from 16.213 to 12.171 ms.

Two moving Far pairs at the same resolution matched 200 World ticks,
42.91 blocks of movement, simulation counters and saved Player state
through Save and Quit. Median FPS moved from 76.58 to 76.25, and median
frame interval p99 rose from 15.660 to 15.859 ms. Median maximum host
frame time fell from 18.52 to 17.55 ms. One pair improved FPS and frame
interval p99.

## Render timing on settled frames without a World tick

The Windows Release observer ran the authored scene at 854×480 and Far
distance after a 30-second warmup. The 30-second capture advanced 600
World ticks and reported zero Chunk updates. Of its 15,509 frames, 14,909
ran neither a main tick nor a World tick. Each of those frames took the
fancy cloud path and submitted 6,432 cloud vertices in 72 draws.

| Host phase | Median | p99 |
| --- | ---: | ---: |
| World draw | 1.413 ms | 1.941 ms |
| Clouds, within World draw | 0.595 ms | 0.768 ms |
| Cloud draw calls, within clouds | 0.361 ms | 0.472 ms |
| First-person hand, within World draw | 0.236 ms | 0.346 ms |
| Opaque terrain, within World draw | 0.210 ms | 0.376 ms |
| HUD | 0.132 ms | 0.204 ms |
| Display swap | 0.116 ms | 0.693 ms |

Median swap time rose to 0.874 ms in the slowest 1% of these frames by
frame interval. The longest interval was 4.195 ms. That frame spent
3.693 ms in World draw, including 1.127 ms in clouds and 1.010 ms in
opaque terrain. Its swap took 0.177 ms.

A ten-second capture with additional timers recorded 4,848 frames
without a tick at the same cloud draw and vertex counts. The timings
below are elapsed time on the client thread, including time spent
inside driver calls.

| Cloud draw work | Median per frame | p99 per frame |
| --- | ---: | ---: |
| Buffer bindings and upload path | 0.118 ms | 0.166 ms |
| Native draw call | 0.109 ms | 0.150 ms |
| Vertex allocation and conversion | 0.033 ms | 0.054 ms |
| Display context checks through source entry | 0.028 ms | 0.046 ms |
| Uniforms and provoking vertex setup | 0.027 ms | 0.046 ms |
| Texture binding and sampling checks | 0.017 ms | 0.033 ms |

Each timed build passed a ten-second comparison against an uninstrumented
build. The starting assets and save, camera and 200 World ticks per run
matched, and all captures reported zero Chunk updates. The original
observer pair recorded 519.24 and 508.36 FPS. The pair with extra timers
recorded 515.16 and 504.72 FPS. These single pairs give an indication
of timing overhead and run-to-run variation. The longest intervals
without a tick in the two uninstrumented runs were 6.063 and 7.752 ms.
The timed captures covered shorter intervals.

An isolated conversion trial reused the previous vertex's conversion
when adjacent packed color or normal bytes matched. Eight alternating
Windows Release pairs per workload matched every output hash and final
MXCSR flags. The repeated NVIDIA workload went from 2.643 to 2.612 ns
per vertex. The varied NVIDIA workload rose from 2.620 to 3.557 ns and
was slower in every pair. The trial was reverted.

### Streaming uploads and cloud pass reuse

Two alternating Windows Release rounds used the settled Far fixture at
854×480. All six ten-second intervals matched the starting assets, save
and camera, returned 200 World ticks, and reported zero Chunk updates.
The variants changed only the native Display object.

| Upload path | Median FPS | Median interval p99 |
| --- | ---: | ---: |
| Current buffer updates | 529.01 | 5.587 ms |
| Replace storage on each immediate upload | 487.87 | 5.945 ms |
| Append uploads into storage for at least 8,192 vertices | 493.44 | 6.156 ms |

Both upload variants reduced FPS and raised interval p99 in both run
orders. A compiler ran during the first append measurement. The reverse
order finished at 506.44 FPS and 5.839 ms p99 for append, compared with
529.28 FPS and 5.561 ms p99 for the current path. The append trial used
the first vertex index to select the uploaded range and replaced
storage on wrap. OpenGL 3.3 specifies these buffer and draw operations
in sections 2.8.3 and 2.9.2.
[OpenGL 3.3 core specification](https://registry.khronos.org/OpenGL/specs/gl/glspec33.core.pdf)

An observer compared corresponding draws from the two fancy cloud
passes. The converted vertices, array flags and draw mode were equal
for all 5,940 pairs across 165 sampled frames. The observer reported no
lit draws in those samples.

A separate instrumented trial kept the exact packed bytes and converted
vertices for one cloud pass in fixed scratch storage. It reused them in
the second pass when the bytes, layout and context matched and the
MXCSR precision flag was already set. All 365,688 second-pass lookups
hit across two alternating pairs. Median cloud conversion fell from
32.25 to 26.90 µs per frame without a tick. Median FPS across the two
runs moved from 498.52 to 507.88. These builds included phase timers and
used a fixed scene. Cache lifetime, callback and fallback coverage are
still required before integrating the trial.

The benchmark report now includes the longest overall interval and the
longest interval without a tick, with phase spans from the clock samples
already taken in each frame. Replaying the earlier 16.213 ms interval
at frame 8223 places 16.051 ms after the tick block and before the
pre-HUD timestamp. That span includes the early SDK display update and
World drawing. The HUD and display-active span took 0.139 ms.

### Display-owned cloud cache trial

The runtime trial reserved about 575 KiB per Display on the first
eligible use. It kept packed and converted vertices from the first
cloud pass. A second-pass draw reused the conversion when the packed
bytes, layout, profile and context matched and MXCSR precision was
already sticky. Both passes still issued their usual uploads and draws.
Ordinary Tessellator draws and automatic flushes used the ordinary
conversion path.

Four alternating Windows Release pairs used the settled Far fixture at
854×480. The same observer and frozen dependencies linked against
three replacement objects for Display, Tessellator and cloud rendering.
All eight ten-second intervals matched the starting scene and camera,
advanced 200 World ticks, and reported zero Chunk updates.

| Median of per-run results | Before | Trial |
| --- | ---: | ---: |
| FPS | 526.70 | 522.57 |
| Frame interval p95 | 2.516 ms | 2.602 ms |
| Frame interval p99 | 5.688 ms | 5.665 ms |
| Host frame p99 without a tick | 2.557 ms | 2.633 ms |

FPS fell in three of four pairs. Frame interval p95 and host frame p99
without a tick rose in every pair. Overall frame interval p99 improved
in two pairs.

Two SDK movement pairs matched 200 World ticks, 42.91 blocks of
movement, and the saved Player state. Median FPS fell from 77.03 to
76.36. Median interval p99 moved from 15.317 to 15.294 ms. FPS fell in
both pairs. The runtime trial was reverted.

All 12 focused Windows Release tests passed on the trial and again
after restoring the baseline. A native upload control checked equal
vertex bytes and FP flags across all 64 starting sticky-flag
combinations. It also exercised altered bytes, a stale context
generation, unsupported FP controls from a real driver callback and
an upload error on a cache hit.

Under WSL with Clang ASan and UBSan, seven selected device tests
passed. Four lighting comparisons lacked a capture for the installed
Mesa driver. The optimized FP test stopped at the same normal-array
control on the original and trial builds. Recompiling the trial test
translation unit at -O0 passed all 387 FP checks.

The FP test now preserves exception effects across MXCSR writes
and samples under Clang. The restored runtime passed the optimized
FP test and seven other native checks with ASan and UBSan.

### Render-thread dispatch in the settled Far scene

The Windows Release probe sampled dispatch counters for the client
thread and used QPC for wall time at the same call boundaries. In
calibration, twelve 4 ms busy intervals each recorded zero context
switches and about 11.2 million cycles at the median. Twelve sleeps
lasted 11.257 ms at the median and each recorded one switch. The
probe reports cycles and elapsed time separately.
[Windows thread profiling data](https://learn.microsoft.com/en-us/windows/win32/api/winnt/ns-winnt-performance_data)

All five runs matched the authored starting save, textures, camera,
GPU and graphics settings at 854×480 and Far distance. They used swap
interval zero and reported zero Chunk updates. After the 30-second
warmup, the three ten-second observer checks ran 200 World ticks
each. They recorded 527.31 FPS with the original observer, 513.91
with wall timers, and 516.39 with wall and dispatch samples.

The two-minute dispatch run advanced 2,400 World ticks. This table
covers its 59,653 frames without a main or World tick. The slowest
1% were selected by frame interval.

| Measure | All frames without a tick | Slowest 1% |
| --- | ---: | ---: |
| Median swap wall time | 0.116 ms | 0.893 ms |
| Median swap thread cycles | 325,779 | 556,396 |
| Frames with a switch in swap | 6,818 of 59,653 | 531 of 597 |
| Median World draw wall time | 1.412 ms | 1.759 ms |

Swap showed the largest increase over each phase's own median in 443
of those 597 frames. A one-minute capture added a timer inside SDL's
Windows backend around Win32 `SwapBuffers`. It advanced 1,200 World
ticks and included 30,233 frames without a tick. In its slowest 303
frames without a tick, all 2,375 switches counted in the SDL swap
span occurred inside `SwapBuffers`. That call took 0.894 ms at the
median. The dispatch data identifies the call where the switches
occurred. The resource behind those waits remains unresolved.

The longest frame without a tick in the one-minute capture was 6.527
ms, including 5.559 ms and 15.60 million thread cycles in World draw
with zero switches there. Opaque terrain accounted for 1.355 ms and
clouds for 1.198 ms inside that span. The earlier 16.213 ms spike
remains unclassified by dispatch data.

The terrain selection frame trial recorded a second long interval
without a tick. It lasted 16.278 ms, with 16.113 ms in the pre-HUD
span and 0.139 ms in the HUD and display-active span. This observer
used the existing broad phase boundaries, so the individual call
responsible remains unresolved.

### Frustum CPU trials

Two independent Windows Release trials used the live culling code
on 5,408 sections. Six alternating pairs timed the same steady
camera and camera sweep. Both trials matched the cull results and
24,000 edge controls, including signed zero, subnormals, nonfinite
coordinates and all 64 initial FP sticky-flag combinations.

| Trial and workload | Before | Trial | Faster pairs |
| --- | ---: | ---: | ---: |
| Packed subtraction, steady | 88.328 µs | 90.127 µs | 2 of 6 |
| Packed subtraction, sweep | 71.308 µs | 73.585 µs | 1 of 6 |
| Single MXCSR control check, steady | 87.642 µs | 88.183 µs | 2 of 6 |
| Single MXCSR control check, sweep | 71.277 µs | 70.311 µs | 5 of 6 |

Both trials were reverted. The existing scalar path had the best
median in both steady-camera comparisons. The terrain scan trial
measured work inside the opaque pass.
[Terrain section selection](chunk-rendering.md#terrain-section-selection-trial)

## Deferred World-frame selection storage and empty-hand pose

A World-frame call allocates 472,344 bytes in the Windows x64 build.
Its two selection records occupy 64,976 bytes. The frame initializes
the main record at admission and clears a selection record when its pass
is reached. This keeps one same-size allocation and preserves the two
possible occurrences and reverse retirement order.

The empty-hand pose borrows the caller's Math occurrence and keeps its
own error local. This removes a 280,376-byte scratch allocation before
the arm draw. A Math or floating-point failure still reports the
reached diagnostic and leaves the renderer available for another call.

Six alternating Windows Release groups checked 8,192 calls per sample.
The paired median fell 37.0% in frame admission and retirement with the
missing-Display prefix and 98.1% in the empty-hand pose through model-draw
namespace refusal. Same-binary repeat medians moved 6.6% and
1.7%. The setup loops measure CPU work before drawing.

The frame control poisons both selection slots on the deferred path,
checks both early camera refusals and retries a partially retired pair
of Hit occurrences. The arm control matches pose results across 16
model-flag combinations and checks missing model and part, null Math,
first and latched Math allocation limits, and floating-point refusal.
The full Windows controls pass dirt and snow aiming with both
coordinate profiles, and exercise a loaded no-hit frame. The World-frame
and first-person hand tests also pass under Linux Clang sanitizers.

[Windows measurements and build hashes](../../tests/benchmarks/client_frame_storage_windows.json)

## Cloud quad vertex writes

Cloud faces can append all four vertices with one tessellator
admission. The guard checks the current scene lease, strict
floating-point controls, quad alignment and room for the six stored
records below the automatic draw threshold. The existing scalar path
handles other receivers, partial writes and automatic draws. The
bounded path uses the same vertex conversions and duplicate writes,
including the untouched padding. Flat and fancy clouds keep their
existing draw boundaries.

Six alternating Windows Release groups measured 786,432 quads per
sample. The paired median used 64.4% fewer thread cycles in the
fixed no-draw write workload. Same-binary repeats went from
218.0 to 209.0 cycles per quad at the median. Every
process produced the same 8 MiB backing-store fingerprint and
expected final counters, including signed wrap. The short trials found reductions of
41.7% when sharing admission and 52.1% when also sharing
the write bounds check.

The CPU controls compare exact backing bytes, uploads, diagnostics,
counter wrap and the threshold that reaches an automatic draw. Five
focused tests passed in Windows Release and under WSL Clang
sanitizers. The cloud control compared 72 states and 72 final
batches and drew the authored offscreen scene.

[Windows measurements and build hashes](../../tests/benchmarks/cloud_quad_windows.json)

## First-person hand diagnostic writes

The retained hand call reserves 554,608 bytes in the Windows x64 build.
Its camera and held-item diagnostic outputs occupy 552,544 bytes.
The parent initializes its 2,064-byte working prefix and leaves each
output for the reached child to write. The shared held-item lifecycle
keeps detailed success output for public callers. The hand parent asks
for failure diagnostics, and refreshes a cleanup record if an earlier
failure still exposes it.

In six alternating Windows Release groups, initializing only the
prefix reduced cycles by 66.8% for admission and retirement with a
missing Display. Deferring those records and skipping unused cleanup
output used 98.7% fewer cycles in the rebuilt path at the paired
median. This fixed test ends before drawing.

The authored offscreen comparison times complete hand passes and
retirement. The paired median used 20.5% fewer cycles for the
full arm and dry overlay path and 60.8% fewer for the dry
overlay with the GUI hidden. The runner verifies all 64 outer matrix
profiles, four detailed held-item cases and the selected arm geometry.
The focused Windows and WSL sanitizer tests also cover public success
diagnostics, private failure-only outputs, and a retained child failure
through refused cleanup and retry.

[Windows measurements and build hashes](../../tests/benchmarks/first_person_diagnostics_windows.json)

## Upper-sky draw submission

The upper sky keeps 169 recorded draw commands. The live Display submits the
first normally, then packs the remaining independent triangles in source order
when lighting and texturing are off and the native state permits it. The packed
tail uses 32,256 bytes per live upper-sky list and follows that list's lifetime.
This reduces upper-sky native draws from 169 to 2 and total native draws from
505 to 338 per frame in the authored settled Far scene.

Six alternating Windows Release pairs each submitted 256 authored upper-sky
lists per sample. The paired median used 97.9% fewer render-thread cycles at a
fixed color and 92.6% fewer with changing colors. All six pairs improved in
both workloads. GPU completion ran outside the timed region.

One live Far process alternated ordinary and batched replay in groups of four
eight-frame blocks. After excluding the first two frames of each block and
frames that ran a World tick, the median upper-sky call went from 0.160 to
0.017 ms. The batched call was faster in all 85 groups. Median host-frame
time for those frames went from 3.017 to 2.862 ms, with 52 of 85 groups faster.
The elapsed times include CPU work inside OpenGL driver calls.

The two uninstrumented 854×480 Far pairs ran in opposite orders on an RTX 3060.
Each process warmed up for 65 seconds and held the same 784 Chunks through 200
World ticks and 5,776,000 Random Block samples. FPS went from 339.87 to 277.36
in the first pair and from 246.99 to 277.25 in the second. Frame p99 went from
7.83 to 10.18 ms and from 10.65 to 9.98 ms, respectively. Host CPU load changed
from 34.7% to 55.6% and from 66.7% to 52.5%. Those pairs leave the size of any
end-to-end FPS change unresolved.

The authored list fixture compares framebuffer bytes and checks native debug
fallback, reentry, sticky errors, list replacement and retirement. A separate
whole-sky device test using authored textures matched 48 recorded post-call
states. Six focused tests passed in Windows Release and under WSL Clang
sanitizers. [Windows measurements and build hashes](../../tests/benchmarks/upper_sky_submission_windows.json)

## Unlit immediate draw snapshots

Cloud and HUD batches can use the same small material snapshot as unlit
display-list replay. With lighting off and no staged attribute changes,
the draw copies current color and normal. Lit draws still compute their
normal matrix and publish any staged attribute changes at the draw boundary.

Eight alternating Windows Release pairs submitted 4,096 immediate batches
per timed sample through the actual Display API. Both variants produced the
same framebuffer hash and floating-point flags. Median render-thread cycles
per draw fell from 16,395 to 16,232 for three vertices and from 21,095 to
20,592 for 96 vertices. The paired median reductions were 1.51% and 3.53%.
Four same-binary control pairs showed reductions of 0.23% and 1.09%,
respectively. GPU completion was outside the timed samples.

Four alternating settled Far pairs changed only the Display object in the
same linked Windows observer. Each ten-second interval followed 30 seconds
of warmup at 854 by 480. The RTX 3060 runs matched assets, starting save,
camera, 784 resident Chunks, 200 World ticks and 5,776,000 Random Block
samples. Every interval kept focus and recorded zero Chunk loads or
terrain generation.

| Median of per-run results | Before | After | Improved pairs |
| --- | ---: | ---: | ---: |
| FPS | 686.03 | 690.54 | 4 of 4 |
| Frame interval p95 | 1.766 ms | 1.726 ms | 4 of 4 |
| Frame interval p99 | 3.977 ms | 3.922 ms | 4 of 4 |
| Longest frame interval | 6.379 ms | 6.642 ms | 0 of 4 |

The longest trial interval was 8.675 ms. These are stationary scene
measurements. Eleven focused Windows graphics checks passed, including
cloud geometry, first-person overlays and material replay. Five WSL
ASan/UBSan checks passed on Mesa llvmpipe, covering clouds, first-person
overlays, source fonts, GL startup and display lists.
[Frame and draw measurements](../../tests/benchmarks/immediate_draw_snapshots_windows.json)

## Direct indexing of the first spawn grid

The trial decoded the low 15 bits of each packed key into an offset from
the first Player's 17 by 17 grid. It verified the complete key and read the
full Chunk coordinates from that slot. Keys outside the first grid used
the ordinary ledger scan.

Eight alternating Windows Release pairs timed the spawning phase of the
authored World tick fixture. The median of per-process medians dropped
from 0.651 to 0.647 ms for the five rejection cases per process, with
thread cycles down 1.5%. The four publication cases took 53.107 ms before
and 53.577 ms during the trial. Every run matched the spawning counters
and passed the scheduler's independent checks for Random and block ticks.

Four settled Far pairs used the same observer and replaced only the World
tick object. Each ten-second interval followed 30 seconds of warmup at
854 by 480 on an RTX 3060. Each run held 784 resident Chunks and completed
200 World ticks and 5,776,000 Random Block samples without loading or
generating terrain.

| Median of per-run results | Before | Trial | Improved pairs |
| --- | ---: | ---: | ---: |
| FPS | 681.86 | 683.39 | 2 of 4 |
| Frame interval p95 | 1.779 ms | 1.761 ms | 2 of 4 |
| Frame interval p99 | 3.976 ms | 3.963 ms | 1 of 4 |
| Longest frame interval | 6.626 ms | 6.664 ms | 1 of 4 |
| Tick-bearing host frame p99 | 6.199 ms | 6.262 ms | 1 of 4 |
| Source tick batch p99 | 2.449 ms | 2.427 ms | 3 of 4 |

The small spawning savings and mixed frame results led us to keep the
ledger scan. The fixture now checks packed-coordinate wrap on both axes
and validates the full coordinates of a candidate from a second Player's
grid. It also fixes the initial Block sample generator state. Three
independent Windows runs produced byte-identical native traces. Windows
Release and WSL GCC ASan/UBSan both passed `world.tick` and
`entity.mob_spawning`.
[Fixed-work and frame measurements](../../tests/benchmarks/spawn_candidate_grid_windows.json)
