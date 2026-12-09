The optional Light-drain benchmark measures one complete public
`mc_world_runtime_light_drain` call on a constructed Source World. It checks
work and owner continuity before accepting a timing sample. It has no FPS
threshold and does not open a display.

Build it with the same Release compiler/configuration for each variant:

```sh
cmake -S . -B build-release -DBUILD_TESTING=ON -DMC_BUILD_BENCHMARKS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --config Release --target mc_benchmark_light_drain
python -B tests/tools/world/benchmark_light_drain.py --executable current=PATH_TO_EXECUTABLE --rounds 3 --artifacts .local/light-drain-benchmark
```

Pass two uniquely named `--executable` arguments to compare variants. The runner
alternates process order between rounds and retains all seven samples per
process, stdout/stderr, authored input hashes, semantic receipts and summary
statistics. Use matching benchmark code in both variants; a baseline predating
the harness needs the harness and optional target registration added without
runtime changes. A shared compiled benchmark object can link both sets of
runtime libraries. Executable/object hashes identify the retained products;
they are not cross-host timing or reproducible-build requirements.

The runner authors nine real saved Chunks, loads them through the ordinary
Source World constructor/getter, then submits 500 distinct SKY regions with
coalescing disabled. Each region covers eight air cells with saved sky15 and
height0. One measured drain processes the original predecremented Source budget
of 499 regions: 3,992 cells and 37,924 successful GETs, leaving one queued region.
Submissions, hashing, assertions, output, final queue retirement and file work
are outside the interval. No timed cell changes its stored value. The measured
query path uses public operations and never calls the new private canonical
query helper directly.

Each sample checks ordered queue bounds, every loaded Chunk plane/state,
listener calls, Random/profile state, live holds, allocation accounting and
cache counters. Additional untimed controls use actual setter callbacks to
observe a completed value15 store before removing its nullable Nibble, and to
export the live provider and force subsequent generic reads. A later native
work-budget failure must retain a canonical successful query child. The runner
also checks shortened light planes at X and Z edges of owned Chunks,
including negative world coordinates. It checks sky exposure on a recent
Chunk and the diagnostic for missing height data, then shortens the saved
plane to check the recheck failure. A saturated nested call count checks
the same saved-light error location. The interior Sky propagation controls
check the missing height error and the first unavailable neighbor at +X.
The recent setter also checks the saturated call count and the Store
lease visible inside a callback.
The X-edge cases stop at the +Z read. The Z-edge cases stop at the +X read.
The runner requires matching operation,
failure and value receipts across all processes and unchanged authored files
before reporting PASS.

[The retained Windows record](light_drain_windows.json) contains the actual
42 raw samples for the promoted shared-core implementation over the frozen
`f44895cb7a0b3ee2ba4287a366d0e302843b7ca9` closure. Only its query/propagation
objects changed; other later gameplay changes are excluded. Original propagation
controls also passed 1,479 checks per variant, and the updated query controls
passed 6,301 checks. The separate discarded prototype is excluded from this
record. Read its limits before using the finite CPU result; a scene FPS effect
requires a fully qualified frame comparison.

For changed light, build the optional mc_benchmark_light_callbacks target
and run it against a fresh copy of the same nine-Chunk fixture. Pass the
fixture directory as the first argument. The default covers x=15 and x=16,
z-edge mirrors it across z=15 and z=16, and mixed-edges splits 1,536 cells
across both directions. Each process reports seven drains and their wall
times, thread cycles, logical GETs, callback order and plane hashes.

The [provider-view comparison](light_provider_views_windows.json) uses the
current Windows MSVC Release dependency closure after the Vector failure-PC
correction. Each getter reads the same four live provider bindings directly,
without constructing the full provider field view. Admission, presence, GET,
lease, query order and failure diagnostics remain unchanged.

The initial 42 samples and separate 84-sample confirmation alternate process
order and retain every sample. In the confirmation, the median falls from
3.1315 to 2.92625 ms (6.55%); p95 falls from 3.3167 to 3.0693 ms. Both variants
share one compiled benchmark object and every other simulation archive member.
The record binds executable, object, source and dependency hashes to the raw
samples and matching work/failure/ownership receipts. Both variants also pass
6,301 query checks and 1,479 propagation checks, with byte-identical propagation
snapshots. These are finite CPU measurements, not scene FPS results.
