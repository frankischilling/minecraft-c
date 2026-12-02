# Terrain noise sampling

The general Perlin grid sampler caches up to 17 Y-axis coordinate records for
each layer. The Overworld density grid uses the same 17 Y coordinates in each
of its 25 X/Z columns. Each record retains the masked lattice cell, fraction
and fade. The sampler keeps the original per-column gradient reuse when the
masked Y cell stays unchanged, including its retained earlier Y fraction.
Y extents above 17 compute each coordinate while traversing its column.

The cache uses 408 bytes of stack storage on x86-64.

## Windows measurements

Eight alternating MSVC Release pairs ran on an Intel Core i9-10900F under
Windows 10. Each pair used the same benchmark object and libraries. The baseline
linked the Perlin source from `a0291b2facf1c98eadb18d486b3195fc1c04dcdf` in place of
the changed object. Both compiled with `/O2 /Ob2 /DNDEBUG /MD /std:c17 /fp:strict`.
Builds and other benchmarks stayed idle during measurement.

| Workload | Calls per process | Median before | Median after |
| --- | ---: | ---: | ---: |
| 16-octave 5x17x5 density sampling | 2,000 | 0.650779 ms | 0.604762 ms |
| Complete unpublished Overworld generation | 500 | 2.897668 ms | 2.789794 ms |

The median sampling time fell by 7.07%, and generation time fell by 3.72%.
Both workloads ran faster in every pair. The
[recorded samples](../../tests/benchmarks/noise_axes_windows.json) contain each
process result and source hashes.

Both workloads use seed 23, cycle Chunk X from -56 through 56, and hold Chunk Z
at 17. Noise sampling uses the constructed terrain generator's 16 low layers.
Generation calls the complete unpublished generator through climate sampling,
base terrain, surface replacement, caves and height/skylight finishing. The
fixture supplies constructed opacity values of 0 for Air and 255 for other IDs,
Grass/Dirt biome materials, and Sand for Desert and Ice Desert. The Chunk cache starts
empty and generated Chunks stay unpublished.

The benchmark excludes construction, output hashing and teardown from its
timed spans. It hashes all returned noise values. After each generated Chunk,
it hashes Blocks, metadata, Block light, Sky light, heightmap, density and
processed temperature/rainfall. Every pair matched these accumulated hashes,
both final Random continuations and the live allocation bytes. Generation retained
7,328 live allocation bytes during sampling and released them at teardown.
These measurements cover generation CPU work.

## Reproduction and checks

The optional target builds through the normal Release configuration.

```sh
cmake --build build-release --target mc_benchmark_noise_axes
build-release/mc_benchmark_noise_axes noise 2000
build-release/mc_benchmark_noise_axes terrain 500
```

Run each executable in alternating order for matched comparisons. Keep the
benchmark source, compiler, flags, other objects and input counts identical.
Compare `hash`, `generator_state`, `cave_state` and `live_bytes` before timing
results. `elapsed_ns` reports the sum of timed calls.

The public noise test checks independent columns against complete grids at
heights 2, 16, 17, 18 and 33. Its 4,916 checks passed on Windows Release and
Linux Clang with ASan and UBSan. The expanded
[original comparison corpus](../reference/noise.md) passed 867 requests per
side, including 158,250 exact double values, 399,872 permutation entries and
3,468 following Random longs. Its added grids cover the density shape and both
sides of the stack cache boundary.

## Integrated client frames

A separate Windows cohort measured frame times during Chunk loading. It compared `a0291b2f` with the combined Button, Player,
rendering and noise changes. Four alternating pairs used the same authored
seed-123 save, camera rotation 180/-30, Far distance, 854x480 window and disabled
swap interval. Each process warmed up naturally for 30 seconds and measured
at least 10 seconds. The host used an Intel Core i9-10900F and NVIDIA GeForce
RTX 3060, driver 581.42, with the same OpenGL 3.3 core context and Source
performance mode 1. Both executables used MSVC Release with strict floating point.

`WORKBENCH_WORLD_READY` verifies connected World/entity-render-manager views and
a returned entity frame. Warmup qualification verifies elapsed time. Every
interval continued adding cached Chunks after warmup. Timed-entry cache counts
ranged from 533 to 597 and final counts from 606 to 710. Cache misses and entry counts increased by the additional Chunk counts in
the table. The timings include this
continuing loading and rendering work.

All eight runs passed scene, focus, input, cache, cleanup and per-process
source/resource guards. All 2,468 common project input hashes matched across
runs. Helper line-ending normalization and reference-bundle fingerprint updates
followed completion. The final noise implementation and public test fingerprints
match the CPU measurement and validation bindings recorded above.

Seven intervals advanced 200 World ticks. The baseline in round 1 advanced 201,
performing 5,804,880 random Block samples and 201,000 display samples. Each
200-tick interval performed 5,776,000 and 200,000 respectively. Warmup advanced
naturally, so timed-entry World times varied. The three pairs with 200 ticks in
both builds form a separate subset.

Those three pairs match the stated tick/sample counts. Their additional Chunk
work differs, as shown below.

The following values are medians of per-process results. Durations use milliseconds.

| Metric | All four before | All four after | Three 200-tick before | Three 200-tick after |
| --- | ---: | ---: | ---: | ---: |
| FPS | 51.45 | 56.89 | 53.18 | 54.88 |
| Frame interval p95 | 27.435 | 26.101 | 26.843 | 27.024 |
| Frame interval p99 | 31.006 | 29.987 | 29.196 | 31.731 |
| Longest frame interval | 41.347 | 42.222 | 41.614 | 50.490 |
| Tick-bearing host frame p99 | 34.390 | 32.166 | 29.803 | 34.682 |
| Host frame p99 without a tick | 21.980 | 22.720 | 21.902 | 24.047 |

Each raw cell below gives before / after. Round numbers follow capture order.

| Round | World ticks | Additional cached Chunks | FPS | Frame interval p99 | Longest frame interval |
| --- | --- | --- | --- | --- | --- |
| 0 | 200 / 200 | 78 / 87 | 49.34 / 54.88 | 39.777 / 31.731 | 49.990 / 51.895 |
| 1 | 201 / 200 | 73 / 102 | 49.73 / 59.01 | 32.815 / 28.243 | 41.080 / 33.954 |
| 2 | 200 / 200 | 78 / 74 | 53.18 / 48.28 | 29.196 / 33.108 | 32.658 / 50.490 |
| 3 | 200 / 200 | 106 / 113 | 57.77 / 58.90 | 27.286 / 27.466 | 41.614 / 29.734 |

FPS increased in three rounds. Round 2 lowered FPS and raised frame interval
p99. The three 200-tick pairs raised median p99 and longest-frame
intervals. Median process CPU time during measurement rose from 9.766 to
9.867 seconds across all four pairs. These results measure the combined changes
during loading in one stationary scene. Attribution to an individual change and
effects during unrestricted play remain unverified.

## Fully warmed client frames

Two further alternating pairs used the frozen `a0291b2f` and `31d314ab` runtime
archives, with the same Far scene, camera, resources, 854x480 window and NVIDIA
OpenGL 3.3 settings. The later Creature reach correction falls outside this
comparison. A private passive counter tracked successful Chunk compilation
statistic increments across the ordinary FPS counter resets.

Each process advanced ordinary frames to World time 1600. Admission required
784 cached Chunks, an empty actual RenderGlobal dirty list and at least two
seconds without compilation. Warmup took 79.52 to 80.12 seconds. Every process
had compiled exactly 5,408 sections before measurement. Cache counts, misses,
generic loads and compilation totals stayed fixed during all four measured
intervals. World time and the cloud counter advanced from 1600 to 1800, with
200 World ticks, 5,776,000 random Block samples and 200,000 display samples per
process. All existing scene, focus, cleanup and source/resource guards passed.

The [compact Windows receipt](../../tests/benchmarks/client_frames_warmed_windows.json)
retains each process's frame distributions, work endpoints, timed CPU load and
frozen build/observation hashes. It includes both completed pairs and zero
rejected attempts. Each table cell gives before / after, with durations in
milliseconds and host load as an aggregate percentage across 20 logical CPUs.

| Round | FPS | Frame interval p99 | Longest frame interval | Host CPU busy |
| --- | --- | --- | --- | --- |
| 0 | 122.74 / 132.48 | 20.429 / 17.891 | 25.270 / 22.229 | 99.52% / 98.27% |
| 1 | 122.09 / 134.98 | 22.193 / 18.064 | 60.420 / 42.860 | 99.53% / 98.65% |

The medians were 122.42 and 133.73 FPS, 21.311 and 17.977 ms for frame interval
p99, and 42.845 and 32.544 ms for the longest interval. Both pairs improved all
three measures. Independent WSL compute continued during this cohort. Timed
GetSystemTimes endpoints showed saturated host CPU, with lower aggregate load
in both candidate intervals. Two pairs under this contention establish a finite
comparison of the combined frozen changes. Individual component effects and
behavior on an otherwise idle host remain unverified.

The receipt binds the linked support objects and runtime DLLs for each build.
This command prints each round from the repository root.

```sh
jq '.profiles[] | {round, label, measured_fps, p99_ms: .frame_interval.p99_ms, max_ms: .frame_interval.max_ms}' tests/benchmarks/client_frames_warmed_windows.json
```
