# Lighting callbacks during terrain rendering

A changed light cell tells RenderGlobal which Chunk sections need drawing
again. On Windows x64 the callback allocated a 15,872-byte record, cleared
it, then immediately cleared its 15,200-byte error field a second time. The first
change removed the duplicate clear for cell and range updates. Marking now
also defers the remaining clear until a dirty-list append or failure. When all affected sections are already
dirty, the callback returns without clearing its nested error fields or
running child cleanup. Allocation limits, callback order and the dirty list
still follow the same path.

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

## Deferred marking diagnostics

Eight alternating Windows Release pairs each ran seven samples of 200,000
cell callbacks on a single logical CPU. The first sample in each process
warmed the fixture. All 5,408 sections started and remained dirty, with no
retained failures or changes to World bindings. Median thread cycles fell
from 302.9M to 151.3M and median elapsed time fell from 117.2 to 56.7 ms.
Both measures improved in every pair.

The same nine-Chunk drain described above matched all 43,465 reads, 1,536
callbacks, callback order and final light arrays across six pairs. Median
elapsed time was 4.801 → 4.469 ms. The drain improved in three of six
pairs, and the median paired changes were below 1% in elapsed time and
thread cycles.

Four valid Far-view pairs ran the moving client with new terrain generation
at 854×480 after a two-second warmup. Both executables linked the same
observer object and SDK dependencies except for the archive containing
these marking changes and the repeated Registry check used by ambient
occlusion. One baseline window lost focus and a new pair replaced it.

| Median of per-run results | Before | After | Improved pairs |
| --- | ---: | ---: | ---: |
| Average FPS | 51.95 | 52.60 | 3 of 4 |
| Frame interval p95 | 33.56 ms | 35.64 ms | 1 of 4 |
| Frame interval p99 | 45.88 ms | 50.25 ms | 1 of 4 |

Each candidate interval generated more Chunks than its baseline. The pairs
generated 63 → 84, 70 → 71, 76 → 79 and 42 → 45 Chunks. Each interval
advanced 197–201 World ticks. These runs leave the effect on stutter at
equal generation work unresolved.
[Ambient occlusion section compile](chunk-rendering.md#repeated-ambient-occlusion-registry-checks)

## Recent light writes and section marking

In an instrumented mixed-boundary drain, 1,536 light setters took
0.897 ms at the median. This included 0.380 ms in the RenderGlobal
cell callbacks. Each nested timer adds overhead, and its duration
counts toward the parent span.

A verified recent Chunk now supplies the light setter's presence and
GET. The setter still leases that Chunk through the write and all
callbacks. RenderGlobal wraps the expanded block endpoints before
converting them to section coordinates. It can skip division when a
section is already in range or the grid dimension is a power of two.
The regression checks cover negative coordinates, wrapped endpoints,
and each axis's zero-dimension error. The setter checks also verify
the callback's live lease and the error when the runtime call limit is
reached.

Twelve Windows Release pairs per workload compared the combined changes
with the preceding build.

| Changed-light drain | Baseline median | New median | Paired elapsed reduction | Faster pairs |
| --- | ---: | ---: | ---: | ---: |
| X boundary | 1.991 ms | 1.900 ms | 4.5% | 12 of 12 |
| Z boundary | 1.761 ms | 1.707 ms | 3.1% | 10 of 12 |
| Mixed boundaries | 1.958 ms | 1.878 ms | 3.4% | 11 of 12 |

The drains matched every light plane, all 1,536 callbacks in order,
logical GET counts, Random and ownership state, and the authored
world files. The repeated baseline moved by at most 0.3% at the
paired elapsed median. The unchanged-light control measured 0.363 ms
at the median on both builds.

## Running the changed-light check

Configure with `-DMC_BUILD_BENCHMARKS=ON`, build
`mc_benchmark_light_callbacks`, then pass the resulting executable and an
artifact directory to `tests/tools/world/benchmark_light_callbacks.py`.
The runner prepares all nine Chunks, verifies seven samples and keeps the
native output alongside the save.

## Reusing resident Chunks

On a mixed boundary, lighting repeatedly switches between neighboring Chunks.
After a miss on the last Chunk, the provider now checks its existing index.
It validates the live key and payload before combining the presence check and
GET. A stale or missing entry falls back to the ordinary lookup. Within one
column, propagation can reuse a validated light plane while the cells stay
unchanged. It drops that reference before any call that could replace it.

The table gives milliseconds per drain. Each value is the median of eight
process medians, with seven samples per process. Each pair alternated which
build ran first. Both builds used Release settings on the same Core i9-10900F.

| Workload | Windows before | Windows after | WSL2 before | WSL2 after |
| --- | ---: | ---: | ---: | ---: |
| X boundary | 1.972 | 1.483 | 1.664 | 1.237 |
| Z boundary | 1.751 | 1.291 | 1.463 | 1.080 |
| Mixed boundaries | 1.941 | 1.440 | 1.622 | 1.195 |
| Sky, unchanged | 0.369 | 0.311 | 0.323 | 0.272 |
| Block, unchanged | 0.389 | 0.335 | 0.347 | 0.289 |

All 672 changed-light samples matched their workload's plane hashes, callback
order (1,536 calls), GET count and remaining work. The unchanged controls
drained 499 regions covering 3,992 cells. Each workload ran faster in all
eight pairs per platform. Callgrind counted 154.0 million instructions before
and 118.1 million after across seven mixed drains. These measurements isolate
lighting. [Settled frames](saved-world-frames.md#iron-door-reload) showed
no consistent speedup.

```sh
python -B tests/tools/world/benchmark_light_callbacks.py \
  build/mc_benchmark_light_callbacks "$PRIVATE_DIR" \
  --baseline "$BASELINE" --scenario all --rounds 8
```

[Per-process medians, hashes and frame summaries](../../tests/benchmarks/resident_light_frames.json)
