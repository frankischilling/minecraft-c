# Far-view frame times during terrain generation

In a 10.009-second Windows run, the client rendered 455 frames, advanced 200 World ticks and retained 43 more generated Chunks outside the authored save. The median frame took 18.33 ms. The 95th percentile was 43.15 ms, the 99th percentile was 65.53 ms and the longest frame took 101.55 ms. [Frame data](../../tests/benchmarks/far_frame_attribution/far-attribution.json)

| Measurement | Observed work |
| --- | --- |
| Longest frame | 62.88 ms in ticks and 38.35 ms drawing before the HUD. Population took 47.39 ms across three calls in the frame. |
| Longest WorldRenderer compile | 46.32 ms, including 39.76 ms constructing its Chunk cache. Generation took 9.95 ms and population took 29.33 ms inside that cache construction. |
| Generation during drawing | Drawing triggered 24 of 43 generator returns. World ticks triggered the other 19. |
| Light updates | 2.765 s across the run. The client removed 169,088 regions from the queue and reached Beta’s 499-region limit in 330 of 455 frames. |
| Longest light drain | 30.40 ms and 85.24 million thread cycles, with eight changed-cell and eight range callbacks. |
| Submission and swap | The longest swap took 0.91 ms. The longest timed Tessellator draw took 0.61 ms, and ending a display list took at most 0.017 ms. |

Generating terrain can run inside a renderer compile, and a compound operation includes time spent in its children. Adding those durations would count some work twice. Thread-cycle readings include time spent sampling the counters. The run measured CPU-side calls. It captured no GPU timestamps.

The scene used a seed-123 save with a 17×17 square of saved Chunks, Far render distance, an 854×480 window, performance setting 1 and swap interval zero. The camera stayed at yaw 180° and pitch −30°. After two seconds of natural warmup, the client ran ordinary frames for at least ten seconds. The host had an i9-10900F and an RTX 3060 with driver 581.42. The host averaged 60.80% CPU use during measurement. The observer sampled clocks at operation boundaries. Its overhead can affect how much work fits before a frame deadline, so the 45.46 FPS applies to this instrumented run.

The measurement packet records the sources, compiler flags and captured work counters. [Reproduction and checks](../../tests/benchmarks/far_frame_attribution/README.md)

## Section compilation during generated-terrain frames

Two Windows MSVC Release captures at `dad7ccc2` used the same Far-distance
seed-123 save, 854×480 viewport, imported textures and two seconds of warmup.
They advanced 200 World ticks each. The instrumented frame interval p99 was
28.18 and 29.21 ms. The two runs timed the sections of each draw separately.

| Observed work | First capture | Second capture |
| --- | ---: | ---: |
| Longest frame | 38.55 ms | 34.96 ms |
| Section compilation in that frame | 11.19 ms | 16.14 ms |
| Chunk acquisition inside that compilation | 0.02 ms | 12.77 ms |
| Block render passes inside that compilation | 11.15 ms | 3.34 ms |

Another zero-tick frame spent 16.16 ms acquiring Chunks and 7.22 ms in the
Block render passes. These spans include their child operations. In
particular, acquiring a Chunk can generate and populate terrain before the
section compiler sees it. The timed CPU-side swap took under 1 ms in the
sixteen slowest sampled frames, eight from each run.

For the white tint used by most standard blocks, the renderer can use the
exact result of `255 / 255` for all three channels. Tinted blocks still use
the original channel divisions. A ready EntityRenderer class also skips
the repeated active-use call. Both paths still read the anaglyph state and
use the existing flat or ambient-occlusion renderer.

Six alternating fixed-work pairs each compiled the same 10×16×10 filled
Stone section with flat lighting. Each process measured eight samples of
100 compiles after a 100-compile warmup. The packed vertex hash, 5,040
vertices, seven commands, one draw and World binding count matched. The
median of process medians fell from 0.865 to 0.860 ms, with four pairs
faster. The Chunk compile, flat-lighting and ambient-occlusion tests passed.

Four uninstrumented pairs also ran the generated Far scene on an i9-10900F
with an RTX 3060 and driver 581.42. All intervals qualified and returned
200 or 201 World ticks. Natural terrain work varied across runs.

| Median of per-run results | Before | After |
| --- | ---: | ---: |
| FPS | 61.61 | 61.65 |
| Frame interval p95 | 23.70 ms | 22.95 ms |
| Frame interval p99 | 29.33 ms | 28.21 ms |
| Longest frame | 35.95 ms | 41.34 ms |

Frame interval p99 fell in three pairs. The fixed-work change was small,
and this cohort does not establish an overall FPS gain.
[Saved-world benchmark](../../tests/benchmarks/client_frames.md#saved-world-client-frames)

## World tick attribution after the generation changes

Two ten-second Far-view captures at `c90e1544` recorded 414 and 443 frames
and advanced 200 and 201 World ticks. Both used the authored seed-123 save,
854×480 window, and two seconds of warmup. The light queue drained 155,705
and 169,851 regions. Host CPU use averaged 82.7% and 78.7%.

| Longest frame in each capture | World tick | Other work |
| --- | --- | --- |
| 95.61 ms | 36.56 ms, including 28.92 ms in autosave | 40.76 ms in lighting and 16.66 ms drawing the World |
| 64.09 ms | 41.97 ms, including 39.99 ms in random ticks | 15.35 ms in lighting and 5.39 ms drawing the World |

The 64.09 ms frame included two terrain population calls totaling 33.84 ms
and one generation call taking 2.21 ms. The 95.61 ms frame performed no
generation or population. Timers cover inclusive operations and add overhead
to the captures. The two runs separate the population stalls from stalls
where autosaving and a long lighting drain fall in the same frame.

### Lighting integer arithmetic trial

The trial inlined the existing Java integer operations within light
propagation. All fixed-work comparisons matched the queue and Chunk results,
including 37,924 Chunk GETs per unchanged drain. The changed-light workload
matched 43,465 GETs, 1,536 ordered callbacks and the light arrays.

The first two unchanged-drain groups ran eight and ten alternating pairs.
Their medians of paired elapsed reductions were 8.8% and 4.6%. A repeat
pinned to one logical CPU improved five of ten pairs. The pinned changed-light
trial took 0.3% more thread cycles at the paired median, with five faster
pairs. The same-executable control varied by 2.7% at the paired median.

All four pairs from the fully rebuilt Windows Release client qualified.
Median FPS moved from 43.71 to 42.06, and median interval p99 from 64.16 to
66.29 ms. The trial had higher FPS in one pair. Host CPU use and the number
of newly generated Chunks varied. The integer inlining trial was reverted.
[Phase timings and comparison samples](../../tests/benchmarks/propagation_integer_windows.json)

## Population arithmetic and renderer cache bindings

Ore and clay placement reuse the scaled trig value at each pair of endpoints.
Each segment evaluates its shared half-extent once. The same binary32 and
binary64 operations feed the candidate traversal, with scalar SSE2 retaining
the double results in registers. Random draws, axis order and World calls
follow the existing sequence.

The renderer's ChunkCache constructor checks four live provider bindings
before each getter. This avoids collecting a full descriptor for every
cell. Acquisition still records the original cell and its Store lease
before proceeding to the next cell.

In six alternating Windows Release comparisons of the 289-Chunk startup
grid, the source-owned fixture ran 20,992 ore placements and 12 accepted
clay placements in each run. The median aggregate geometry time, including
the reached World calls, fell from 1.478 to 1.414 seconds. All four Chunk
snapshots matched byte for byte. Each run emptied the light queue in 801
drain calls.

Eight uninstrumented startup pairs matched those snapshots and drain
counts. Median wall time moved from 5.456 to 5.378 seconds. Four pairs
improved.

In a separate set of six Windows Release pairs, creating and retiring a
resident 3×3 ChunkCache took 1.804 µs at the median, down from 1.843 µs.
Each timed sample built and retired 65,536 caches. All nine cells acquired
their Chunk lease, and each sample ended with the original World holds
and cache size.

## Population diagnostics on successful placements

The Overworld population loop supplies its active child record to ore and
clay placement. Successful calls leave that scratch storage in place.
A failure still produces the reached Registry, material and mutation
diagnostics. Public placement calls still return a canonical success record.

Four alternating Windows MSVC Release comparisons used the same seed-23
World and 49 startup positions after initial view construction. All builds
matched the population return order, the constructor clock prefix and
four Chunk snapshots. Each sample ran 36 population calls, including
2,952 ore placements and 360 clay placements. Clay timings include
placements that return early after the starting material check.

| Timed work | Median thread cycles before | Median thread cycles after | Lower-cycle pairs |
| --- | ---: | ---: | ---: |
| Whole population calls | 2,729.1M | 2,673.1M | 4 of 4 |
| Ore placement | 1,778.8M | 1,736.1M | 4 of 4 |
| Clay placement | 14.47M | 7.45M | 4 of 4 |

Median elapsed time across whole population calls rose from 1.866 to
2.024 seconds, with two faster pairs. A separate arithmetic
trial saved fewer cycles than diagnostic reuse. Combining both changes
also saved fewer cycles than diagnostic reuse alone, so the arithmetic
change was dropped.

The full 289-position startup check also matched all four snapshots,
256 population calls, the return order and 801 light drains. Every tested
build passed all 3,395 native checks. The full grid ran once per build
for output verification.

Four alternating graphical pairs ran the same authored route at Far
distance and 854×480, with two seconds of warmup and terrain generation
enabled. Both executables shared the same observer and dependencies.
Only the two population objects differed.

| Median of per-run results | Before | After | Improved pairs |
| --- | ---: | ---: | ---: |
| FPS | 37.35 | 36.16 | 2 of 4 |
| Frame interval p95 | 56.09 ms | 56.76 ms | 2 of 4 |
| Frame interval p99 | 87.03 ms | 80.35 ms | 3 of 4 |
| Longest frame | 115.02 ms | 128.57 ms | 2 of 4 |

The intervals advanced 185–195 World ticks. The paired runs generated
21 → 22, 21 → 31, 22 → 24 and 30 → 24 Chunks. These differences in work
leave the effect on stutter at equal generation work unresolved.

## Light propagation neighbor reads

Propagation reads an initialized Light static from its live namespace. An
uninitialized namespace still uses the original initializer. The six neighbor
reads use coordinates directly and retain their order, signed maximum and
failure sites. The regression controls replace the live Sky static and
exercise a missing light plane at the first and last neighbor reads.

The fixed Windows MSVC Release comparison used the same nine saved Chunks and
one logical CPU. Across 12 rounds, the median time for the 499-region drain
moved from 3.168 to 3.045 ms. Eight pairs were faster. The changed-light drain
moved from 4.773 to 4.627 ms, with seven faster pairs. Both builds retained
37,924 Chunk GETs per fixed drain and 43,465 GETs, 1,536 callbacks and the same
light arrays and callback order per changed-light drain.

A separate run generated terrain at 289 startup positions through the
source-owned provider. Eight alternating Windows Release pairs matched four
Chunk snapshots, the light queue, 801 drain calls and the provider counters.
Median time inside those drain calls moved from 1.795 to 1.760 seconds, with
five faster pairs. Median thread cycles in the same calls moved from 4.948
to 4.894 billion. The median paired change across the full startup process
was +0.31%. These measurements cover CPU work while terrain is loading.

Four alternating Windows Far-view pairs changed only the propagation object
in the benchmark executable. After ten seconds of warmup, all eight runs
completed a focused ten-second interval. Median FPS moved from 51.12 to
53.34 and median frame-interval p99 from 45.50 to 40.92 ms. FPS improved
in three pairs. The faster candidates generated fewer Chunks in each of those
pairs. These runs advanced 200 World ticks per interval except for one
baseline with 201 ticks. Differences in generated work limit the FPS
comparison.

### Chunk owner access trials

A Windows Release trial borrowed the Chunk during the sky-exposure and
column-blank reads. Setters still held their Chunk across callbacks. In
eight alternating pairs, the 499-region drain's median rose from 5.05 to
5.49 ms. The changed-light drain kept all 43,465 GETs and 1,536 ordered
callbacks. Its median thread cycles rose from 18.02 to 19.81 million.
Four generated-startup pairs matched all four Chunk snapshots and 801
drain calls. Other activity on the host limits the startup timing.

A second trial recorded positive presence lookups in the provider's
existing recent-entry hint. Eight Windows Release pairs alternated
saved-light reads across x=15 and x=16 in a fixture with 289 loaded
Chunks. Values, query counts and owner checks matched. Median time per
read rose from 141.38 to 146.33 ns. Both trials were dropped.

### Interior saved-light neighbors

Propagation checks the first neighboring light value through the usual
query. When all six neighbors lie inside the same Chunk and that query
validates a resident entry, the next five values come from its current
packed light plane. The fast path requires a full plane and adds the five
successful reads to the provider's GET count. Short or missing planes and
Chunk edges follow the ordinary reads. A shortened interior plane test
passes the center and −X reads, then reaches the original +X failure site.

Ten alternating Windows Release pairs each measured seven unchanged drains
of 499 regions. Median time fell from 1.440 to 0.826 ms and p95 fell from
1.532 to 0.902 ms. The samples matched 37,924 GETs, light planes and the
remaining queue. A separate ten-pair changed-light run at a Chunk boundary
matched 43,465 GETs, 1,536 ordered callbacks and the light planes. Median
elapsed time moved from 2.666 to 2.692 ms. The paired median increase was
0.61%, with four faster pairs.

A Windows focus timeout stopped both builds before their live Far intervals.
The fixed-work timings cover the drain only.
[Light-drain workload](../../tests/benchmarks/light_drain.md)

### Saved-light reads at X boundaries

Cells touching an X face still read the adjacent Chunk in the original
six-neighbor order. Afterward, a fresh resident read can supply the
remaining neighbors from the current Chunk's full light plane. The fallback
handles shortened planes, other boundaries, and exported providers. The
controls shorten the plane at positive and negative X boundaries and
check that the drain stops at the reached +Z read. Removing the full-plane
check fails the owned-cache control.

Twelve alternating Windows Release pairs updated light along x=15 and x=16.
The median of per-process medians fell from 2.651 to 2.439 ms. The paired
median fell by 7.9% in elapsed time and thread cycles, with all twelve
pairs faster. The same-executable repeat varied by 0.06% at the paired
median. Each drain recorded the same 43,465 GETs, 1,536 ordered cell callbacks,
and light-plane hashes. The native checks also matched Random state, ownership
and authored input files.

A separate 499-region drain with unchanged light retained all 37,924 GETs.
Its median moved from 0.812 to 0.805 ms, with a same-executable repeat of
0.814 ms. These timings cover the fixed drains.
[Light-drain workload](../../tests/benchmarks/light_drain.md)

### Saved-light reads at Z boundaries

A recent light read now supplies the plane it read. Propagation can sample
the remaining neighbors inside the Chunk directly and issue the ordinary
reads in order at the Z boundary. Incomplete planes and unqualified reads
follow the existing checks. The owned-cache tests shorten the plane on
both sides of the world origin. Removing the Z-edge plane-length check
fails the +X read assertion.

A Windows Release comparison used twelve alternating pairs per workload,
with seven drains per process. Values are medians of process medians.

| Changed-light workload | Before | After | Paired median change |
| --- | ---: | ---: | ---: |
| Z boundary | 2.466 ms | 2.212 ms | −10.4% |
| Mixed X and Z boundaries | 2.538 ms | 2.392 ms | −5.9% |
| X boundary | 2.490 ms | 2.470 ms | −0.7% |

All Z and mixed pairs were faster, and each drain matched 1,536 ordered
callbacks, the light planes, Random state and ownership. GET counts matched
within each workload at 38,351 for Z, 42,620 for mixed and 43,465 for X.
Same-executable paired medians moved by less than 0.2%. Two earlier X-only
cohorts measured paired increases of 1.2% and 1.4%.

Across ten more pairs, the 37,924-GET unchanged drain moved from 0.838 to
0.833 ms at the median. The baseline repeat measured 0.845 ms. Its p95
and the two comparison p95 values ranged from 1.02 to 1.23 ms. These
comparisons measure drain time.
[Light-drain workloads](../../tests/benchmarks/light_drain.md)

### Sky exposure on a recent Chunk

A recent provider entry can establish presence and complete the GET for
sky exposure in one call. The Store borrow lasts through the height read.
Other sky queries keep the separate presence and acquisition calls.
Setters still hold their Chunks across callbacks. The native control
checks the GET count and the failure at the height read when the backing
is missing.

Ten Windows Release pairs reduced the median 499-region unchanged drain
from 0.796 to 0.657 ms. The paired median fell 17.2% and all ten pairs
were faster. The same-executable paired median moved 0.09%. Every drain
matched 37,924 GETs, the remaining region and the light planes.

Twelve further pairs compared the mixed X/Z changed-light workload.
The median went from 2.416 to 2.239 ms and the paired median fell 7.6%.
All twelve pairs were faster. Each run matched 42,620 GETs, 1,536 ordered
callbacks, light-plane hashes, Random state and ownership.
[Light-drain workloads](../../tests/benchmarks/light_drain.md)

### Column checks and sky-light rechecks

An instrumented mixed changed-light drain spent a median of 1.53 ms across
6,944 neighbor rechecks. That span included 0.40 ms in sky exposure and
0.33 ms reading saved light. The timers add overhead, and the child spans
are included in the recheck total.

A recent column lookup now borrows the Chunk for the blank check. A sky
recheck can read from the same admitted Chunk as the preceding height
lookup. The regression checks preserve the saved-light error location
when the plane is too short or the runtime call limit blocks the nested GET.

Ten Windows Release pairs reduced the median unchanged drain from 0.676 to
0.636 ms, with 37,924 logical GETs and the same light planes and queue
remainder. All ten pairs were faster, with a 6.0% paired median reduction.
The paired median moved by 0.7% when repeating the baseline executable.

In twelve mixed changed-light pairs, the median fell from 2.148 to
2.030 ms. All twelve pairs were faster, with a 6.9% paired median reduction
in elapsed time and 7.0% in thread cycles. Repeating the baseline
executable moved the paired elapsed median by 0.5%. Each drain matched
42,620 GETs, 1,536 ordered callbacks, the light planes, Random state and
native ownership.
[Light-drain workloads](../../tests/benchmarks/light_drain.md)

### Center Chunk reuse during Sky propagation

When the center saved-light read borrows a recent Chunk and the Block and
opacity reads complete without callbacks, the Sky height read uses that
same Chunk. All six neighbor reads can also use its validated Sky plane
inside the Chunk. Edges and incomplete planes use the ordinary reads.
The new controls preserve the error for missing height backing and the
first unavailable neighbor in a short interior Sky plane.

Ten Windows Release pairs reduced the median unchanged drain from 0.620
to 0.372 ms. All ten pairs were faster, with a 40.6% paired median
reduction. Each sample kept the same 37,924 logical GETs, light planes
and queue remainder. The repeated baseline moved by less than 0.1%.

| Changed-light drain | Baseline median | New median | Paired elapsed reduction | Faster pairs |
| --- | ---: | ---: | ---: | ---: |
| X boundary | 2.106 ms | 2.008 ms | 4.7% | 12 of 12 |
| Z boundary | 1.834 ms | 1.790 ms | 3.3% | 10 of 12 |
| Mixed boundaries | 2.046 ms | 1.957 ms | 4.2% | 11 of 12 |

Each trial matched its baseline's logical GETs, 1,536 ordered callbacks,
saved light planes, and authored files. Repeating the baseline moved
paired elapsed times by at most 0.7%. These timings cover the fixed
lighting drains.
[Light-drain workloads](../../tests/benchmarks/light_drain.md)

## Opaque terrain vertex cache

After ten seconds of warmup, the two slowest frames in a 64 MiB probe run
each uploaded about 65 MiB of converted vertices and evicted 584 and 601
buffers. The opaque terrain pass took 96.63 and 111.58 ms. Both frames
recorded zero generation and population calls. Across two instrumented
intervals the 64 MiB cache recorded 42,632 evictions and 3,509.7 MiB of
uploads. The 128 MiB cache recorded zero evictions and 163.1 MiB of uploads,
peaking at 99.7 MiB resident.
Opaque pass p99 fell from 86.78–98.19 ms to 4.03–5.76 ms. These are CPU-side
spans around the actual opaque submission, including the graphics driver.

Both tested limits allocated storage as draws arrived, using the existing
display-list commands and cache slots.

Four uninstrumented Windows x64 MSVC Release pairs ran on the same
i9-10900F and RTX 3060 with the same seed-123 save, camera, Far distance,
854×480 window and graphics settings. Actual source work ran for ten seconds
after ten seconds of warmup. All eight runs kept focus and passed the
frame and simulation checks. The 64 MiB runs advanced 198–199 World ticks
and generated 49–62 Chunks during measurement. The 128 MiB runs advanced
200–201 World ticks and generated 79–93 Chunks. The frame rates include
those differences in completed work.

| Median of four runs | 64 MiB | 128 MiB |
| --- | ---: | ---: |
| FPS | 30.83 | 45.31 |
| Frame interval p95 | 112.80 ms | 37.43 ms |
| Frame interval p99 | 143.82 ms | 46.97 ms |

The fixed device check replayed 1,764 authored lists with 79.9 MiB of
converted vertices. Across four processes per budget, the median process
time through GPU completion went from 78.91 to 3.55 ms. Each process
timed 32 repeats. Framebuffer hashes, covered pixel counts, section order
and draw work matched in all eight processes.

The [frame observer](../../tests/benchmarks/client_frames.md) runs this
scene with `--authored-assets --view-distance far --generate-terrain
--warmup-seconds 10`.

### Vertex cache budget during traversal

The 25-second Far water-crossing route reached the 128 MiB vertex cache
limit. In one instrumented run, the longest frame spent 47.57 ms in terrain
submission. It uploaded 730 previously cached buffers totaling 128.48 MiB
and evicted the same number. The frame generated and populated zero Chunks.
Two other profiled runs placed terrain submission near 50 ms in their slowest
frames. The SDK display update took under 1 ms on those frames.

Six instrumented runs sampled the 128, 160 and 192 MiB limits in opposite
orders. Each completed 500 World ticks and the same water crossing. The
runs added 305–316 resident Chunks. The table shows the median of two runs
per limit. Counted upload bytes include new and repeated vertex uploads.

| Observed result | 128 MiB | 160 MiB | 192 MiB |
| --- | ---: | ---: | ---: |
| Repeated uploads | 10,771.5 | 3,523 | 1,538 |
| Total vertex upload (MiB) | 1,148.7 | 361.6 | 352.2 |
| Frame interval p99 | 34.987 ms | 30.151 ms | 31.273 ms |
| Longest frame interval | 85.716 ms | 37.891 ms | 41.660 ms |

The client uses the 160 MiB limit with the same 4,096 slots. Buffer storage
is allocated as draws arrive. Both larger limits reduced the recurring
upload stalls. The 160 MiB runs had the shorter longest frames and require
up to 32 MiB more cached vertex data than the previous limit.

The fixed device scene replayed 2,916 authored lists with 153.77 MiB of
converted vertices. Each process timed 32 frames through GPU completion.
Across four alternating pairs, median process time per frame fell from
57.75 to 2.25 ms. Framebuffer hashes, pixel coverage, section order and
draw work matched in all eight processes.

Three alternating pairs with the ordinary Windows Release observer
completed the 25-second route. Each crossed water and advanced 499–500
World ticks. The table reports the median across the three runs at each
limit. The longest frame and p99 improved in all three pairs. Average FPS
varied across pairs, with a median near 59 at both limits.

| Observed result | 128 MiB | 160 MiB |
| --- | ---: | ---: |
| Average FPS | 58.96 | 58.46 |
| Frame interval p95 | 24.75 ms | 25.16 ms |
| Frame interval p99 | 36.34 ms | 30.83 ms |
| Longest frame interval | 75.85 ms | 46.20 ms |
| Resident Chunks added | 304 | 307 |

[Route profiles, frame intervals and device samples](../../tests/benchmarks/traversal_vertex_cache_windows.json)

## Retained display-list commands

Two longer runs stopped around 40 seconds when a Chunk rebuild reached the
128 MiB retained-command limit. An instrumented replay independently
counted 127.9 MiB of live commands and pending definitions at refusal.
The renderer was recording a 317 KiB command into a range with 18,396
commands and room for 65,536.

At 256 MiB, the same Far scene completed 65 seconds of warmup and ten
seconds of measurement. It advanced 200 World ticks and generated 44
Chunks during measurement, ending with 245.2 MiB of retained commands.
The display checks individual commands and ranges separately. It allocates
committed and pending definitions as commands arrive.

### Display-list descriptor pages

The terrain range reserves 786,432 consecutive names. Previously it
allocated a 32-byte descriptor for each name up front. The range now
allocates a 64-name page when a definition first needs one. An authored
Far run reached 495 Chunks outside the starting save. Its terrain range
held 254 pages with 16,256 slots. The page table and list descriptors
took 488,448 bytes, down from 25,165,824 bytes for the old dense array.
The retained vertex and command payloads have a separate budget.

Six alternating Windows Release pairs timed the actual Display range
creation and retirement functions. Each process sampled twelve ranges
per iteration. The workload checked sequential name assignment, the
final list state and removal on retirement.

| Definitions per 786,432-name range | Median time before | Median time after | Faster pairs |
| --- | ---: | ---: | ---: |
| 0 | 22.218 ms | 0.023 ms | 6 of 6 |
| 256 empty definitions | 15.269 ms | 0.101 ms | 6 of 6 |

The synthetic terrain benchmark matched the framebuffer hashes, covered
pixel counts and draw order for stationary and moving views on both grid
sizes. The first six pairs per workload had higher candidate medians. In
an eight-pair stationary repeat, the 17-grid went from 0.299 to 0.314 ms
and the 33-grid went from 0.502 to 0.491 ms. Four pairs improved on each
grid. Running the original 17-grid executable on both sides of an
eight-pair control yielded medians of 0.317 and 0.305 ms.

The natural Far run kept its 256 MiB command limit. In the two attempted
90-second warmup pairs, one candidate still generated Chunks during the
timed interval and another stopped in Living travel during warmup. One
baseline stopped at a Fire block render. These runs give no matched
gameplay FPS result. The frame observer can qualify a settled generated
scene with `--expect-settled-terrain`.
[Frame observer](../../tests/benchmarks/client_frames.md#saved-world-client-frames)

## Autosave attribution after 90 seconds

A Windows x64 Release observer timed actual autosave phases in a ten-second
Far-view window after 90 seconds of warmup. The focused client advanced 200
World ticks and generated 20 Chunks during measurement. Each of five
autosaves wrote 24 chunks. Saves took 47–77 ms, with 29–43 ms in deflate calls
and 1–3.4 ms in region commits. Compression accounted for 56% of the measured
save time across the five events. World metadata took 3.6–4.2 ms per save.

The [compression comparison](../storage/compression.md#hash-chain-filtering-and-sliding)
uses Chunk records from that run and also verifies the full save output.

### Autosaves during Far traversal

Two instrumented Windows Release runs on the 25-second water crossing
with the 160 MiB vertex cache recorded 12 autosaves each. Every autosave
wrote 24 Chunks and compressed about 1.89 MiB of raw Chunk data. The table
covers all 24 saves. Chunk writes include Region compression and commit,
so those rows overlap.

| Phase | Median | Range |
| --- | ---: | ---: |
| Autosave | 13.33 ms | 11.88–14.69 ms |
| Chunk writes | 11.11 ms | 9.39–12.45 ms |
| Deflate calls | 6.66 ms | 5.09–7.57 ms |
| Metadata, session check and auxiliary save | 1.98 ms | 1.92–2.40 ms |
| Region commit | 0.32 ms | 0.30–0.44 ms |
| Region NBT validation | 0.026 ms | 0.024–0.031 ms |

The two scoped runs generated 312 and 314 Chunks. The ordinary observers
qualified on the same route. Timer overhead is included in the phase
figures, particularly within the many short deflate calls.

A trial compared 64 bytes at a time in the SSE2 deflate matcher. The
isolated codec used 3.0% fewer cycles on 300 saved Chunk records. After
rebuilding, the Region replay's paired median elapsed time fell 0.6%,
with five of eight pairs faster. In three profiled traversal pairs, the
median of the process autosave medians rose from 13.42 to 13.59 ms.
The trial produced identical compressed bytes and was dropped.

The final-link change improved the fixed codec and Region replays.
In two profiled traversal pairs, the median of the process autosave
medians was 13.44 ms at both settings. Ordinary traversal FPS moved in
opposite directions across the two pairs. The median fell from 59.28
to 56.51 FPS and median frame p99 rose from 31.02 to 31.95 ms. The runs
added 299–311 Chunks. These comparisons leave the effect on live frame
times unresolved.
[Final links in a constant run](../storage/compression.md#final-links-in-a-constant-run)
[Frame and autosave samples](../../tests/benchmarks/traversal_autosave_windows.json)

### Save snapshot and metadata attribution

A Windows Release probe measured 48 saves of one-Chunk source World fixtures
with either an empty Chunk or an Item and Chest. Owned NBT snapshot assembly
took a median of 28–30 µs on first save and 6–9 µs on rewrite. Planning the
native tree layout took 0.3–0.6 µs. Region encoding took about 1.25 ms per
save. A second probe measured 1.48–1.80 ms in the combined World session check,
metadata output, and auxiliary save phase. These fixed fixtures cover the
same save methods as the Far traversal and use fewer Chunks.

Another 64 saves isolated the metadata file operations. The two level.dat
renames together took about 0.9–1.0 ms, and the existing backup's deletion
added about 0.21 ms on rewrite. GZIP output took 0.14–0.18 ms. The
World session check took 0.06–0.07 ms and each measured inner Chunk session
check took about 0.055 ms.
[Windows path preparation measurements](../world/save-handler.md#windows-native-path-preparation)

## Surface draws and base terrain cursor

The surface passes use the shared inline Random helper for their fixed
bounds. They still consume every draw and retry. The base terrain cursor
handles the current-row position and interpolation inline. Row transitions
continue after the current Block store, including on the native provider
path where lookups can fail.

Eight alternating Windows Release rounds used the Core i9-10900F and
strict floating point. Each round compared the two changes separately
and together. Output hashing and retirement ran outside the timed generation
spans. The figures are median paired reductions in thread cycles.

| Fixed workload | Surface draws | Base cursor | Both |
| --- | ---: | ---: | ---: |
| 500 numerical Chunk generations | 8.0% | 7.3% | 14.1% |
| 289 native ChunkProvider generations | 3.2% | 2.5% | 4.2% |

Another eight rounds put the combined reduction at 12.0% for numerical
generation and 6.7% for the native provider. The additional trial that
discarded the unused surface draw result at higher Y reached 11.9% and
6.6%, respectively. The noise-only control shifted by 2.0% in the first
cohort.

The numerical and native runs matched Chunk arrays, density, and the state
of both Random owners. The linked production build reproduced both receipts.
A surface regression forces a rejected
bound-five draw at the start of the scan. Another 768 cases matched base
Block output and final MXCSR flags across signed zero, subnormal, infinite
and NaN inputs.
[Per-pair results](../../tests/benchmarks/terrain_inner_loops_windows.json)

## Opacity reads during Chunk finishing

The heightmap and skylight pass borrows the ready Block opacity array and
the Chunk's Block bytes once per call. Every sample still reads the selected
opacity value. A cold Registry or missing array goes through the ordinary
active-use and element checks, including their failure order. The controls
replace the live opacity array between calls and exercise missing Block and
opacity arrays.

Eight alternating Windows Release pairs generated the same 289 Chunks
through the native ChunkProvider on a Core i9-10900F. Median thread cycles
fell by 19.4% across the pairs. Median elapsed generation time moved from
877 to 705 ms, with all eight pairs faster. Chunk arrays, density, and both
Random states matched. The benchmark times generation before hashing and
retiring each Chunk.

Separate instrumented runs put the local heightmap and skylight pass at
177 ms before and 33 ms after, using the median of five samples for each
build. In those runs density sampling remained the largest phase at about
247 ms, followed by caves at 132 ms.
[Phase timings and per-pair results](../../tests/benchmarks/chunk_finishing_windows.json)


## Ready Block reads during Chunk generation

Base terrain, surface replacement and cave generation read ready Block
slots inline. They still resolve the live slot on each read. The cave
water scan can reuse the flowing- and still-water IDs for one ellipsoid
when both fields are available in the ready Registry. The ordinary path
retains the byte reread after flowing-water active use and the failure at
the reached field.

In an instrumented Windows baseline, 290 cave passes took 192 ms at the
median. Path steps accounted for 72 ms and water checks for 65 ms. Those
times include clock reads and cover the initial warmup Chunk.

Eight matched pairs used the same 289 native ChunkProvider generations on
a Core i9-10900F. Output hashing and retirement ran outside the timed
spans. Windows Release thread cycles fell by 19.5% at the median paired
reduction, with elapsed generation time moving from 629 to 496 ms at the
median. WSL Clang Release thread time fell by 28.3%, from 599 to 429 ms.
Every paired comparison favored the candidate on its primary measure.

Block arrays, density and both Random states matched. The regression
checks a negative flowing-water ID with the still-water slot absent.
Matching flowing water completes normally. An Air scan reaches and
reports the missing still-water field.
[Phase timings and paired results](../../tests/benchmarks/chunk_generation_block_reads_x64.json)

## Quiet lake writes

Lake placement passes its existing mutation diagnostic to the in-place
quiet Block setter. The setter handles each write's diagnostic reset and
preserves partial writes on a reached failure. Spring placement still uses
the notifying setter.

Ten alternating pinned Windows MSVC Release pairs timed 16 accepted lake
placements per run in the authored World query fixture, split between the
client and dedicated World owners. The median paired thread-cycle reduction
was 29.3%, with nine pairs faster. Median time per placement moved from
0.891 to 0.654 ms. Both builds passed all 6,315 query checks and matched
ordered Chunk plane digests, Random states, queued lighting, scheduled
ticks, and saved Region bytes outside the timestamp sectors.

[Paired timing and replay data](../../tests/benchmarks/quiet_lake_writes_windows.json)

## Saved-light reads from the resident Chunk

When the source-owned provider's most recent entry matches the requested
key, saved-light queries can establish presence and complete the ordinary
GET from the same live entry. The hit still checks acquisition bindings,
pending state and the selected Chunk, and counts one GET. The Store borrow
and packed light read remain shared with the generic path. Misses, raw
exports and mutation scopes continue through the separate presence check
and getter.

| Pinned Windows Release workload | Pairs | Median before / after | Median paired cycle reduction |
| --- | ---: | ---: | ---: |
| 499-region unchanged drain | 10 | 5.63 / 4.33 ms | 25.1% |
| Changed-light drain with callbacks | 12 | 8.11 / 6.95 ms | 16.8% |

The fixed drains retained 37,924 GETs per unchanged sample and 43,465 GETs
per changed sample. All 1,536 callbacks in each changed sample matched in
order and content. The checks also matched Chunk planes, queue remnants,
Random state, held references and reached failure diagnostics. An owned
cache regression covers a resident key with invalid pending metadata.

A separate packed-key inlining trial had a 1.0% median paired increase in
cycles and was dropped. Sampled unchanged drains made 27,944 saved-light
reads each. Sampling adds overhead and covers nested calls.

[Paired fixed-work results](../../tests/benchmarks/saved_light_resident_windows.json)

## Packed neighbor reads during Block-light drains

Interior Block-light propagation reads the six neighbors from the center
Chunk's saved-light plane when the Block and opacity reads keep that view
current. The four horizontal neighbors share the center's nibble parity,
so the six-neighbor reduction uses one shift for those reads. The Light
statics and emission read stay in order. Short planes and Chunk boundaries
follow the existing checks, and provider counters still record each
logical read.

Alternating pinned Release pairs drained 499 regions covering 3,992
voxels per sample. Each Block-light pair was faster.

| Build | Pairs | Block light before / after | Median paired Block-light reduction | Sky light before / after |
| --- | ---: | ---: | ---: | ---: |
| Windows x64 MSVC | 10 | 0.524 / 0.395 ms | 24.9% | 0.373 / 0.374 ms |
| WSL x64 GCC | 8 | 0.476 / 0.339 ms | 29.2% | 0.311 / 0.317 ms |

Both modes matched the queue, Chunk planes, World Random state, logical
GET counts, and reached failure diagnostics. The benchmark checks each
direction as the brightest neighbor at both center nibble parities.

The optional `mc_benchmark_light_drain` target measures this workload.
Use `--light block` with the benchmark driver to select the Block-light
case. [Fixed-work benchmark driver](../../tests/tools/world/benchmark_light_drain.py)

## Lake and spring placement diagnostics

The population loop gives lake and spring placement its active child record.
The placement code initializes the mutation diagnostic when it reaches a
write. It also initializes that child when an earlier failure needs a full
diagnostic. Rejection and other successful paths that reach no write can
leave the mutation record untouched. Public calls still return canonical
success diagnostics.

Eight alternating Windows MSVC Release pairs ran 8,192 spring attempts per
process across four authored cases and two World owners. The attempts
included early rejection and a successful return without placement. Median
thread cycles per batch moved from 270.5 million to 20.8 million, with a
92.4% paired median reduction and all eight pairs faster. An unchanged
executable control had a 0.4% paired median reduction. The timed cases
matched decisions, Chunk data, lighting and scheduled work. The broader
fixture also exercised accepted placements and failures after a write.

The sampled baseline prepared a 25,656-byte placement diagnostic for each
attempt. A separate trial that reused the record while still initializing it
eagerly reduced cycles by 55.7%. The regression supplies a stale mutation
diagnostic and checks that a spring failure before any write returns the
canonical mutation fields.

[Paired timings and fixture checks](../../tests/benchmarks/spring_placement_diagnostics_windows.json)

## Height and lighting queries during ore writes

Two instrumented Windows Far-view runs split 173
terrain population calls into stages. Ore placement accounted for about
60% of the elapsed population time in both runs. Quiet setters accounted
for about 70% of the ore time. One frame spent 25.48 ms in population
while a Grass update ran, including 14.15 ms in ore placement.

Height queries and light submissions can resolve presence and GET from
the provider's most recent entry when its live key and payload pass the
usual checks. This also works during a population scope, where the current
map entry must still match the key. The scoped hit counts one generic
GET. Misses, raw exports and execution-owned calls use the existing
presence and GET paths.

Ore and clay placement prepare the mutation portion of their diagnostic
when a write or failure needs it. The public placement and constructor
entry points still return complete diagnostics.

The combined screening build used 4.3%
fewer cycles at the paired median in four 289-Chunk startup replays.
The Release build used 4.1% fewer cycles at the paired median in a
separate eight-round comparison and improved in every pair. A second
copy of the baseline executable varied by 0.01% at the paired median.
All runs matched 3,395 checks, 801 light drains and four Chunk snapshots.
[Timing and replay data](../../tests/benchmarks/population_quiet_writes_windows.json)

## Retained diagnostics during population

The quiet block setter used by ore, clay and lakes can reuse its diagnostic
after a successful write when the actual hooks return directly and the
column height stays the same. The setter clears the sites it records along
that path. If a reached hook or height update can leave nested details, it
resets the full diagnostic before returning success. On failure, the caller
receives the recorded sites and nested cause from that write.

An instrumented startup replay compared the complete diagnostic against the
ordinary initializer every time it skipped a reset. It also matched the
startup transcript and all four Chunk snapshots. Separate native tests
covered an equal write, an out-of-bounds write, a height change, a same-height
replacement and retained failure details after an earlier write succeeded.

The Windows Release screening build used 4.7% fewer thread cycles at the
paired median over eight fixed 289-Chunk replays. Seven of eight pairs
improved. The rebuilt Release code used 5.0% fewer cycles in a separate
six-round comparison and improved in every pair. A second invocation of
the baseline varied by 1.1% at the paired median in that comparison. Each
process matched 3,395 checks, 801 light drains and four Chunk snapshots.

All four live Far-view pairs qualified. Median p95 moved from 29.60 to
28.61 ms and improved in every pair. Median p99 moved from 37.88 to
36.08 ms and improved in three pairs. Median FPS moved from 54.47 to
54.41. Median generated Chunk counts were 84.5 and 85.0 in the ten-second
measurement intervals.

Resets that copied only nonzero spans were faster when measured repeatedly
on one diagnostic in isolation. All three scoped reset variants used more
cycles at the paired median in the startup replay. Inlining coordinate
arithmetic across the same workload produced mixed results.
[Paired samples and replay checks](../../tests/benchmarks/retained_mutation_diagnostics_windows.json)

## Recent Chunk lookups during block reads

During an active acquisition, ordinary block reads can reuse its World
hold when the provider's recent entry satisfies the GET. The provider
checks the live bindings, key, payload and pending state. A miss enters
the existing acquiring getter, which can load a Chunk or run population.
A successful recent lookup leaves the caller's failure diagnostic intact.

An instrumented 289-Chunk startup replay recorded 240 population calls,
3,666,805 ore and clay candidate reads and 414,844 writes. Each replay
matched 3,395 checks, 801 light drains and four Chunk snapshots. A cache
test checks the preserved diagnostic on a packed-key hit inside a real
acquisition callback and checks the failure result for invalid pending
data.

The broader trial saved 2.9% of thread cycles in the rebuilt Release
startup replay. The acquisition-scoped trial saved 4.5% of thread cycles
at the paired median, with three of four startup pairs faster. The live
observer that linked the scoped runtime object measured median p99 of
51.85 and 46.47 ms, and median FPS of 49.40 and 50.35.

The rebuilt scoped code used 6.7% fewer cycles at the paired median, with
five of six startup pairs faster. A second invocation of the baseline
varied by 1.1% at the paired median. The two broader live trials and the
rebuilt scoped live comparison reused the frozen baseline simulation
archive for their candidate arm. Their frame figures measure variation
between runs of the baseline code.
The verified rerun linked the scoped runtime object. Median FPS moved from
49.04 to 46.45 and p99 frame time from
47.90 to 56.90 ms. The tail was higher in
all four pairs. Median host CPU use was 67.9% and
74.3%, and the candidate generated fewer Chunks in three pairs.
[Paired results and replay checks](../../tests/benchmarks/recent_chunk_block_reads_windows.json)
[Verified Far-view pairs](../../tests/benchmarks/verified_chunk_frame_links_windows.json)

## Empty pending Chunk validation

Two instrumented Far-view captures recorded 39,601,616 and 33,821,448
acquisition validations. Every sampled pending set was empty. The
acquisition path now checks the empty descriptor and its optional history
directly. A nonempty set uses the full validator. The acquisition tests
cover stale ordered history, missing key storage and overflowing capacity
with both context validators, including preservation of the GET result on
failure.

On Windows MSVC Release, the isolated empty check moved from
36.3 to 23.6 cycles per validation at the median. It was
faster in eight of eight pairs, with a 35.6% paired median reduction
against 1.5% for the same-binary control. In the one-key case, paired
median cycles rose 2.9% for the candidate and 1.0% for the control.

The 289-Chunk startup replay matched 3,395 checks, 801 light drains and
four Chunk snapshots. Candidate cycles fell
1.5% at the paired median. The same-binary control
fell 4.2%.

The first Far-view observer comparison linked the frozen baseline World
and core archives in both arms. Its archived frame figures measure
variation between runs of the baseline code.
The verified rerun linked the original cache and set objects for the baseline.
Median FPS moved from 46.45 to 49.02
and p99 from 56.90 to 50.27 ms.
The candidate generated more Chunks in all four pairs. Median host CPU use
was 74.3% and 68.6%.
[Paired samples and replay checks](../../tests/benchmarks/empty_pending_chunk_validation_windows.json)
[Verified Far-view pairs](../../tests/benchmarks/verified_chunk_frame_links_windows.json)

## Consecutive saved-light and Block reads

Two Far-view profiles each recorded about 3.1 million current-voxel
saved-light reads with a live recent Chunk and valid Block payload.
Propagation uses that Chunk for the immediate Block read when the
saved-light lookup proved the live provider binding. A failed or inconclusive
lookup follows the ordinary Block getter. Regressions exercise owned,
mutation-scoped and exported caches, preserve GET counts and verify that
a missing light plane fails before the Block payload is read.

The fixed 499-region drain kept 37,924 GETs and moved from
3.29 to
2.90 ms at the sample median. Its same-binary control was
3.74 ms. The changed-light drain kept 43,465 GETs,
1,536 callbacks in the same order and identical light-plane hashes. Thread
cycles fell 25.7% at the paired median,
with six of eight pairs faster. The same-binary control fell
2.5%. The startup grid matched all four
Chunk snapshots and used 3.9% fewer cycles
at the paired median, with five of six pairs faster.

In the five-observer Far-view cohort, the paired read moved median FPS
from 49.02 to 45.97 and p99 from
50.27 to 52.89 ms. In the separate repeat
cohort, median FPS moved from 51.63 to 49.78
and p99 from 45.17 to 45.84 ms. The repeat
same-binary control measured 50.60 FPS and
47.26 ms p99. Host CPU load and generated Chunk counts varied.
[Verified frame, startup and drain results](../../tests/benchmarks/verified_chunk_frame_links_windows.json)

## Recent Chunk Store lookups

Repeated Store reads can reuse the last successful index slot after checking
its live Chunk identity. The hint uses the existing index header space on
x64. Insertions and removals can move slots, so a mismatched key uses the
ordinary hash probe. The Store list still owns the Chunks and defines their
enumeration order.

Ten Windows Release pairs reused the same authored lighting fixtures.
The untouched-light drain kept all 37,924 GETs and its median fell from
1.488 to 1.428 ms, with seven faster pairs. The changed-light drain kept
43,465 GETs, the same light arrays and all 1,536 callbacks in order. Median
thread cycles fell from 7.718 to 7.389 million, with all ten pairs using
fewer cycles. Same-binary controls moved by less than 0.5% at the paired
median in both workloads.

The fixed 289-position startup grid matched 801 drain calls, 3,395 checks
and four Chunk snapshots in every run. Three instrumented pairs timed
only the grid's Block queries and light drains. Median elapsed time inside
the queries fell from 8.67 to 8.50 seconds, and time inside the drains
fell from 19.53 to 19.00 seconds. Both phases used fewer thread cycles in
all three pairs. Across four separate uninstrumented pairs, the median
for the whole startup probe, including validation and snapshot I/O, rose
from 27.84 to 28.59 seconds.

Four Windows Far-view pairs ran the authored scene with live terrain
generation. Each process ran at 854 by 480 on an RTX 3060 and warmed up
for two seconds. The baseline and trial added 138–145 and 141–149 resident
Chunks, respectively. One trial advanced 201 World ticks. The other
seven intervals advanced 200.

| Median of per-run results | Before | Trial | Improved pairs |
| --- | ---: | ---: | ---: |
| FPS | 62.25 | 63.00 | 4 of 4 |
| Frame interval p95 | 23.139 ms | 23.343 ms | 2 of 4 |
| Frame interval p99 | 27.427 ms | 28.405 ms | 1 of 4 |
| Longest frame interval | 34.516 ms | 34.499 ms | 2 of 4 |
| Source tick batch p99 | 14.316 ms | 13.894 ms | 3 of 4 |

The fixed-work runs establish lower CPU cost in the measured lighting
phase. The different amounts of terrain work leave the effect on frame
latency at equal work unresolved. Seven focused Windows Release checks
and five WSL GCC ASan/UBSan checks passed, including Store retirement,
Block queries and light propagation.
[Measurements and build hashes](../../tests/benchmarks/chunk_store_recent_slot_windows.json)

## Settled Far-view frames and idle maintenance

The settled benchmark now requires the same resident Chunk keys at both
endpoints, unchanged map and insertion counts, and zero new cache misses,
loader attempts or generation attempts. Paired profiles must also have
the same resident keys. A two-second warmup on the fully saved fixture
failed qualification when 177 Chunks loaded during sampling. After 65
seconds, both saved runs qualified with the same 784 Chunks. The
generating fixture qualified with those keys after a 90-second warmup.

The two settled saved runs used the same build and measured 340.05 and
261.89 FPS. Frame p99 was 8.45 and 10.70 ms, with host CPU use at 30.9%
and 47.4%. The residency check establishes zero cold terrain work during
sampling. Frame rates still vary with other work and host load.

Empty maintenance during a client World tick can retain the owned Chunk
index after the full initial validation and both native calls. The
shortcut also applies to client world preparation with its local result.
Pending unloads and other configurations still use the full pass.

On Windows Release, the 289-Chunk fixed replay used 44.2% fewer
thread cycles at the paired median, with six of six pairs faster. The
same-binary control varied by 0.6%. The baseline rebuilt the index after
all 14,000 calls per process. The candidate performed zero rebuilds and preserved the resident Chunk
identities. In one linked Far-view pair, both runs had the same 784
resident Chunks. Across 200 and 201 World ticks respectively, index
rebuilds fell from 205 to 5.
FPS moved from 274.98 to 257.61 and p99 from 10.41 to 11.80 ms, with host
CPU use at 41.7% and 60.2%. This single pair establishes the change in
index rebuilds. An overall FPS effect remains unverified.
[Benchmarks and linked binary receipts](../../tests/benchmarks/settled_frame_maintenance_windows.json)

## Random Block sampling on settled frames

A 200-tick Far-view profile held the same 784 resident Chunks throughout
the timed interval. The client completed 5,776,000 random Block samples.
The observer recorded zero Chunk compiles. Spawning took 2.14 ms at the
median per tick, and random Block ticks took 1.71 ms. World drawing took
2.64 ms per frame at the median, including 0.52 ms in opaque terrain
submission. The longest frame took 16.96 ms, with 3.10 ms in spawning,
3.43 ms in random Block ticks, 3.69 ms in autosave, and 4.44 ms in World
drawing. These are CPU-side spans. The subphases sit inside their parent
calls.

The random tick scheduler checks the captured Chunk's Block array and the
ready Registry before sampling. It can reuse those arrays across consecutive
samples until an enabled Block tick, when it publishes the exact read
count and final position before running the callback. The next run reads
both live bindings again. A native regression replaces the Block bytes and
Registry flags during a callback. It checks that the next sample sees
both replacements and reports the correct position, read count and error.
An unqualified array or capture follows the existing checked reads.

Six linked Windows Release pairs measured 84 calls per build for each
homogeneous workload. Each timed call sampled the same 28,880 positions.

| Fixed workload | Median before / after | p95 before / after |
| --- | --- | --- |
| Air with ambient cooldown | 2.316 / 1.639 ms | 3.507 / 3.251 ms |
| Stone with ambient checks | 2.187 / 1.492 ms | 3.627 / 2.938 ms |

The mixed snapshot replay covered 361 active Chunks and 1,209 enabled
Block ticks per process. The baseline rejected an opaque entity or
TileEntity during the initial load, so the replay used a copy with
22 Entity and seven TileEntity entries removed. Block, metadata, lighting
and other Chunk data were preserved and checked. The paired median used
28.1% fewer thread cycles, with all six pairs faster.
The repeated-baseline control varied by 9.6% at the paired median.
The output arrays, Random state, scheduled counts and ordered callbacks
matched across all processes.

A separate linked client pair held the same 784 residents and reported
200 and 200 World ticks. FPS moved from
311.08 to 289.94 and frame interval p99 from 9.02 to 8.92 ms.
Host CPU use was 37.4% and 38.0%.
The p99 of frames that ran a World tick fell from 14.09 to 11.64 ms.
The p99 of frames without a World tick rose from 5.45 to 6.03 ms.
This single pair leaves the overall frame-rate effect unresolved.
[Frame and scheduler measurements](../../tests/benchmarks/random_sample_batches_windows.json)

### Chunk acquisition diagnostics during random Block ticks

The first successful getter in a random Block tick initializes the
canonical acquisition diagnostic. Later getters retain it on success
and still publish the full diagnostic on failure. The getter order,
Chunk holds and samples per tick follow the same paths.

Eight alternating Windows Release pairs per workload recorded 112 ticks
per build. Every timed tick read 28,880 positions across 361 saved Chunks.
Both executables passed 89,842 checks across all 15 native controls.

| Workload | Median before / after | p95 before / after |
| --- | --- | --- |
| Air with ambient cooldown | 0.973 / 0.831 ms | 1.174 / 1.005 ms |
| Stone with ambient checks | 0.918 / 0.837 ms | 1.051 / 1.032 ms |

[Workloads and comparison command](../../tests/benchmarks/world_random_tick.md)

## World material lookups

The material query still reads the Block through the current Chunk provider
before selecting a Registry. A nonzero ID can use the ready Registry's
current Block table directly. Cold or unavailable tables follow the existing
class-use and element lookup path. Air still queries its Material directly.
The ordinary call builds the default diagnostic at return and keeps the
complete error for reached failures.

The World query controls replace the Block table and check the returned
Material. They also cover a missing table, a null Block and a Block with a
null Material. Successful lookups clear the World diagnostic while
preserving the Registry owner's previously recorded error.

Six Windows Release pairs started with 289 saved resident Chunks and
repeated 1,024 coordinates over 262,144 material calls per sample. The
driver checked the selected Material identities and verified stable Chunk
ownership and Random state. All six pairs in each workload used fewer
cycles with the rebuilt code.

| Fixed case | Median cycles per call before / after | Paired median reduction | Same-binary control reduction |
| --- | --- | --- | --- |
| Air | 447.4 / 383.5 | 16.5% | -1.8% |
| Stone | 556.8 / 419.5 | 25.2% | -1.3% |
| Mixed Blocks | 535.1 / 432.4 | 18.2% | -0.7% |

A separate point-Biome trial removed an unused local diagnostic reset.
Its median paired cycles rose by
1.0%.
That result was within the observed same-binary variation, and the trial
was dropped.

The linked Far-view pair held the same 784 resident Chunks without
loading or generating more. It advanced 200 and
200 World ticks. FPS moved from 240.77 to 193.63,
frame p99 from 10.52 to 11.89 ms, and tick-bearing
p99 from 12.79 to 14.50 ms. Host CPU use was
57.3% and 74.3%. WSL tests ran during the comparison. The overall frame-rate effect
remains unresolved.
[Material lookup and frame measurements](../../tests/benchmarks/world_material_lookup_windows.json)

## Random generator state storage trial

The trial kept the random Block sample generator in a local variable
between calls that can change World state. It published the final value
before each enabled Block callback. Both builds passed all 89,842
World random-tick control checks.

Eight alternating Windows Release pairs per workload measured 112
completed ticks per variant. Each tick made 28,880 samples across 361
saved Chunks. The runner checked the same generator, Random and work
records in both builds.

| Fixed workload | Median before / trial | p95 before / trial |
| --- | --- | --- |
| Air with ambient cooldown | 0.923 / 0.975 ms | 1.112 / 1.144 ms |
| Stone with ambient checks | 0.948 / 0.963 ms | 1.131 / 1.087 ms |

Both medians rose, so the runtime trial was dropped. The callback test now
checks the generator state seen by an enabled Block, changes it on return
and verifies that the next sample uses the replacement state. A scratch
build that restored the old value after the callback failed this check.
The production build passed on Windows and on WSL with ASan and UBSan.
[Raw timing rows](../../tests/benchmarks/random_tick_lcg_storage_windows.json) · [Benchmark and receipt audit](../../tests/benchmarks/world_random_tick.md)
