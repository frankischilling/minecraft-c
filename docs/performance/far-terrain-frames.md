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
