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

## Gravel surface sampling

The height-one sampler reuses up to 16 masked Z coordinates and fade
values across X rows. It computes each coordinate with the original
floating-point operations. Larger grids calculate the Z coordinate
as each row is sampled. The test compares individual columns with full
grids at depths 1, 15, 16, 17 and 33.

Eight alternating Windows MSVC Release pairs on one logical CPU shared
the same benchmark object and linked different Perlin objects. Every
pair matched the output hashes, generator and cave Random state, and live
allocation bytes.

| Workload | Calls per process | Median before | Median after | Faster pairs |
| --- | ---: | ---: | ---: | ---: |
| Gravel surface channel | 5,000 | 18.65 µs | 12.17 µs | 8 of 8 |
| Complete unpublished Overworld generation | 500 | 1.750 ms | 1.684 ms | 5 of 8 |

The gravel channel uses four layers of a 16×1×16 grid. Run
`mc_benchmark_noise_axes surface 5000` for that channel and
`mc_benchmark_noise_axes terrain 500` for complete generation.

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

## Perlin gradient selection

The shared Perlin corner helper selects its X/Y/Z operands with indexed loads,
then applies the original independent signs and addition. Its 16-entry table
retains the special directions 12 and 14. The specialized two-dimensional corner
keeps its original zero multiplication. GAME density and surface generation call
this same kernel. Both measured implementations include the Y-axis cache above.

Eight alternating Windows MSVC Release pairs compared the gradient helper from
`7f459ad3` with the indexed selector. Each pair shared the benchmark object and
frozen libraries, used strict floating point and pinned the process to logical
CPU 2 on the Intel Core i9-10900F. Noise used 2,000 calls per process and complete
unpublished generation used 500. Inputs, synthetic resources and returned output
checks match the earlier CPU benchmark. One shorter warmup pair was excluded.

Windows `QueryThreadCycleTime` brackets each operation and its two clock reads.
Construction, output hashing and teardown stay outside these cycle spans and
the elapsed spans. The benchmark reports zero cycles on other platforms.
Whole-process CPU time includes construction, hashing and teardown.

| Workload | Median cycles per call before / after | Median elapsed ms per call before / after | Median whole-process CPU seconds before / after |
| --- | ---: | ---: | ---: |
| 16-octave density grid | 1,757,024 / 1,162,778 | 0.871771 / 0.608069 | 1.390625 / 0.960938 |
| Complete unpublished generation | 8,302,834 / 6,907,806 | 4.558945 / 4.192594 | 1.632813 / 1.421875 |

Median cycle counts fell by 33.82% for density sampling and 16.80% for complete
generation. Both cycle counts and whole-process CPU time fell in all eight
pairs of each workload. Density elapsed time fell in every pair. Generation
elapsed time rose in rounds 1, 2 and 3. Each cell below gives before / after;
cycle counts use millions per call, and elapsed times use milliseconds per call.

| Round | Density cycles | Generation cycles | Density elapsed | Generation elapsed |
| --- | ---: | ---: | ---: | ---: |
| 0 | 1.757 / 1.166 | 8.300 / 6.805 | 1.444 / 0.706 | 4.533 / 3.186 |
| 1 | 1.753 / 1.161 | 8.261 / 6.941 | 0.842 / 0.615 | 4.042 / 4.510 |
| 2 | 1.767 / 1.173 | 8.278 / 6.908 | 0.887 / 0.556 | 3.940 / 4.082 |
| 3 | 1.763 / 1.163 | 8.172 / 6.935 | 1.079 / 0.652 | 3.816 / 4.344 |
| 4 | 1.742 / 1.160 | 8.305 / 6.908 | 0.863 / 0.490 | 4.706 / 4.469 |
| 5 | 1.758 / 1.162 | 8.398 / 6.875 | 0.841 / 0.579 | 5.242 / 3.670 |
| 6 | 1.761 / 1.165 | 8.369 / 6.892 | 0.881 / 0.601 | 4.658 / 3.380 |
| 7 | 1.744 / 1.162 | 8.402 / 6.911 | 0.829 / 0.810 | 4.585 / 4.303 |

The final cohort started while one small native compile/test was concluding.
Other host work remained active: aggregate CPU busy ranged from 94.38% to 100%, with a 99.47%
median. These cycle and CPU results establish reduced CPU work for the fixed
inputs. The elapsed results include scheduling contention. They establish no
complete-client FPS or improved worst frame times.

The [compact receipt](../../tests/benchmarks/noise_gradient_windows.json) retains
every pair, work/result hashes, source/build fingerprints and host load. It also
keeps an earlier eight-pair cohort without the cycle counter: median elapsed
density moved from 0.780876 to 0.529099 ms, and generation from 3.790564 to
3.248367 ms. Generation elapsed time rose in two of those pairs; both workloads
used less whole-process CPU in every pair. Host busy ranged from 87.86% to
99.72% in that cohort.

All pairs matched the full returned noise or Chunk-plane/climate/density hashes,
both Random continuations and live allocation bytes. The unchanged original
comparison passed 867 requests per side, including 158,250 exact double values,
399,872 permutation entries and 3,468 following Random longs. Windows passed
4,916 noise checks, 535,745 terrain checks and 99,082 generator contract checks.
Linux Clang with ASan/UBSan passed the 4,916 noise checks, and the updated optional
benchmark passed strict Linux syntax checking.

A supplemental matrix checked all 16 gradient directions against all ordered
triples of 16 floating-point values. It matched 36,352 non-NaN results bit for
bit and 29,184 NaN classifications. It observed 3,072 NaN payload differences;
the existing noise API excludes NaN payload identity. The receipt retains the
matrix inputs and counts. Finite outputs use exact comparison throughout.

## Gradient selection during client terrain generation

Two alternating complete-client pairs isolated the gradient object. Both
observers linked the same frozen current SDK libraries, support objects and
observer object. Each link placed an explicit before or after noise object ahead
of the common archives. The baseline noise source came from `7f459ad3`;
this comparison does not use that commit's whole client. `/VERBOSE:LIB` logs
confirmed that neither link loaded the archived noise object or reported a
duplicate-symbol selection.

All four runs used the authored seed-123 save and resources, camera 180/-30,
Far distance, 854x480, Source performance mode 1 and swap interval zero. The host
used the same Intel Core i9-10900F and NVIDIA RTX 3060 with driver 581.42 and an
OpenGL 3.3 core context. Only the central 17x17 Chunks were saved. Ordinary frames
generated surrounding terrain. Each process warmed up for two seconds, then
measured at least ten seconds with fixed input and a stable live camera pose.

The optional `--generate-terrain` scenario requires positive net growth of
nonblank cached Chunks outside the saved square during measurement. Checkpoint
reads occur outside measured frames. This counts retained generated terrain;
it does not count every generation call or prove matching generated coordinates.

Every run passed generation, scene, focus, simulation, cleanup and per-process
source/executable/DLL/resource guards. The four processes shared 2,476 guarded
project input hashes and identical authored input saves. There were no rejected
attempts. The [compact receipt](../../tests/benchmarks/noise_gradient_client_frames_windows.json)
retains build/observer/driver fingerprints, raw frame intervals, work endpoints
and all four outcomes. Each table cell gives before / after, with durations in
milliseconds.

| Round | FPS | Frame interval p99 | Longest interval | New retained generated Chunks | World ticks | Host CPU busy |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 30.94 / 32.48 | 98.740 / 92.737 | 157.926 / 119.050 | 26 / 26 | 192 / 188 | 97.98% / 98.86% |
| 1 | 32.40 / 29.72 | 98.444 / 182.857 | 119.798 / 280.042 | 27 / 23 | 192 / 197 | 99.15% / 99.23% |

Median FPS moved from 31.67 to 31.10, p99 from 98.592 to 137.797 ms and the
longest interval from 138.862 to 199.546 ms. The first pair improved all three
metrics; the reversed pair worsened them. Timed-entry caches held 383 Chunks
before and 386 after in both pairs. Final counts were 409/412 and 410/409.
Timed-entry World times also differed. These elapsed-time intervals performed
different simulation and generation work under saturated host load.

The longest candidate interval returned five ticks, with a 106.107 ms tick
prefix and a 165.174 ms pre-HUD prefix. The latter includes ordinary World,
light, sound, SDK swap and pacing work; it is not GPU time or a measurement of
the gradient helper. The fixed-work CPU reduction above is supported separately.
This limited client cohort establishes no consistent FPS or frame-tail gain.

Reproduce this generation scenario with paired observers:

```sh
python -B scripts/benchmarks/client_frames.py \
  --executable before=BEFORE --executable after=AFTER --authored-assets \
  --view-distance far --generate-terrain --warmup-seconds 2 --rounds 2 \
  --artifacts FRAME_RECORDS
```


## Gradient signs in general Perlin grids

The general-grid sampler selects each gradient operand and applies its sign
bit before adding. The shared axis table retains directions 12 and 14.
Interpolation keeps its original grouping and uses the earlier Y fraction
for the cached corner terms while the masked Y cell stays the same.

Eight alternating Windows x64 Release pairs used the same work on a Core
i9-10900F. Median thread cycles fell by 46.6% across the pairs
for 1,000 density grids and by 14.8% for 289 native ChunkProvider
generations. The height-one gravel control used 0.2% more
cycles. Earlier trials that applied sign-bit selection to the shared scalar
helper used more cycles on that control, so the optimization is in the
general grid sampler. Noise values, Chunk arrays and Random states matched.

| WSL Release workload | Calls per process | Clang time reduction | GCC time reduction |
| --- | ---: | ---: | ---: |
| 16-octave 5×17×5 density grids | 1,000 | 10.4% | 54.1% |
| Numerical Chunk generations | 500 | 3.0% | 28.9% |

The x86 floating-point comparison matched 1,119,744 general corner cases,
including signed zero, nonfinite inputs, all rounding modes and final
MXCSR flags. NaN payloads were normalized. A public test compares the
general-grid and scalar samplers where each Y step enters a new cell.
[Pair timings and output hashes](../../tests/benchmarks/noise_gradient_signs_x64.json)

## Reusing operands at Perlin corners

The MSVC general-grid sampler prepares the three coordinate fractions
and their shifted values once when it reaches a new masked Y cell. Each
corner selects its signed operands from those six values. When the
next Y sample stays in the same cell, it uses the same cached corner
interpolations as before.

The initial portable trial also matched scalar results and exception
flags on GCC 15.2. Its density sampling time rose 6.9% and its numerical
Chunk generation time rose 1.9% across eight Linux Release pairs. GCC
and Clang retain the existing per-corner operand selection. The GCC
follow-up changed both medians by less than 0.1% and matched the
floating-point results again. The compiler guard left the MSVC
instructions unchanged.

Eight alternating Windows Release pairs shared the benchmark objects
and archives. The instances produced the same output and had the same
Random states and live allocation counts.

| Workload per process | Baseline median | New median | Paired elapsed reduction | Faster pairs |
| --- | ---: | ---: | ---: | ---: |
| 450 16-octave density grids | 39.94 ms | 32.07 ms | 20.7% | 8 of 8 |
| 160 numerical Chunk generations | 105.10 ms | 99.49 ms | 5.8% | 8 of 8 |
| 289 native ChunkProvider generations | 240.90 ms | 232.10 ms | 3.7% | 6 of 8 |

The baseline repeats moved by 0.2–1.9% at the paired elapsed median.
The height-one gravel control moved by 0.5%. The native generations
matched all five Chunk planes, density, climate buffers, both Random
continuations and checked retirement of each unpublished Chunk.

The numerical proof compared 1,904,640 values over 12,288 grids. It
matched finite result bits, signed zeros, infinities, NaN classifications,
and final floating-point exception flags. The matrix includes all four
rounding modes and both denormal handling settings.
