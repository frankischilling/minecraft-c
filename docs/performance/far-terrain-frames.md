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
