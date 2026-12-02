# Lighting callbacks during terrain rendering

A changed light cell tells RenderGlobal which Chunk sections need drawing
again. On Windows x64 the callback allocated a 15,872-byte record, cleared
it, then immediately cleared its 15,200-byte error field a second time. Cell
and range updates now initialize that field once. A refused callback still
produces the complete diagnostic. The patch preserves the allocation limits,
callback order and collection of dirty sections.

## Windows CPU measurements

Each cohort used eight alternating before/after pairs on one logical CPU.
The table shows median thread cycles across the eight process medians. Each
changed-light sample drained a sky-light update across a Chunk boundary in
a nine-Chunk World. Every sample changed 1,536 cells, performed 43,465 owned
Chunk reads and produced the same callback sequence and before/after light
arrays. The one-million-callback workload used an already-dirty grid.

| Workload | First cohort, before → after | Pairs with fewer cycles | Repeat, before → after | Pairs with fewer cycles |
| --- | ---: | ---: | ---: | ---: |
| One million cell callbacks | 3.583B → 2.314B | 8/8 | 3.247B → 2.092B | 8/8 |
| Full changed-light drain | 25.12M → 22.47M | 7/8 | 22.63M → 20.74M | 5/8 |

In the repeat, the full drain used 8.3% fewer median thread cycles. Median
elapsed time went from 8.288 to 8.186 ms and improved in four pairs. Windows
ran other work during both cohorts. The receipts include the slower pairs.
[CPU results and workload details](../../tests/benchmarks/light_callbacks_windows.json)

## Far-view single-player frames

Two alternating pairs ran through the regular graphical client, starting from
the same authored save and generating terrain beyond the authored area.
Both builds included identical passive callback counters. The first pair
ran before then after, and the second reversed that order.

| Pair | Average FPS, before → after | Frame p99, ms | Longest frame, ms | World ticks |
| --- | ---: | ---: | ---: | ---: |
| 1 | 46.64 → 46.79 | 79.49 → 50.90 | 87.05 → 69.84 | 199 → 200 |
| 2 | 46.54 → 47.57 | 64.87 → 68.55 | 79.54 → 88.22 | 200 → 199 |

Average FPS rose slightly in each pair. The longest frame and p99 fell in
the first pair and rose in the second. The runs advanced different numbers
of ticks and generated different numbers of Chunks (53 → 51 and 52 → 58).
Host CPU load was 42–45%. The slowest frame in the second baseline ran just
two cell and two range callbacks. Variation in the work per run limits what these two pairs establish about stutter.
[Recorded client runs](../../tests/benchmarks/light_callbacks_frames_windows.json)

A subsequent Far run measured where frame time went during terrain generation. Light draining took 2.765 seconds across 455 frames. [Terrain frame measurements](far-terrain-frames.md)

## Running the changed-light check

Configure with `-DMC_BUILD_BENCHMARKS=ON`, build
`mc_benchmark_light_callbacks`, then pass the resulting executable and an
artifact directory to `tests/tools/world/benchmark_light_callbacks.py`.
The runner prepares all nine Chunks, verifies seven samples and keeps the
native output alongside the save.
