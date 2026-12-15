# Executed-original Falling Sand ticks

This corpus qualifies actual client `ju.w_()V` against the supplied Beta 1.7.3
archive, SHA256 `af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c`.
Its 321-byte tick Code SHA256 is
`5cd57fd3ebc67c58bc361278a63b486bad4a4c4bf0618f7bb27c977113cf7c2f`.
The pinned classes include the genuine mover, World, Chunk, placement, inherited
drop, Stack and Item constructors. Archive bytes and complete selected class
declarations/Code attributes are pinned in `source-pins.json`.

Four fresh JDK17 target VMs execute 23 profiles and 30 calls each: ordinary and
passive JDI roles, in interpreter and default modes. Original classes load from
the unchanged supplied archive. Helpers construct real Worlds, canonical Chunks
and Falling Sand entities, author finite inputs, then invoke the actual tick.
JDI only observes Code, method entry/return, age/death stores and Throwable
frames; it never invokes methods or sets values. Guards reject network, native
libraries, process launches and filesystem writes. This component needs no
display or original resource installation.

The [protocol](PROTOCOL.md) includes consecutive free Sand/Gravel motion, normal
and no-clip matching source-block removal at first and later ages, mismatched
Gravel preservation, real Stone-floor collision and Dirt/Sand placement, a
Torch-blocked landing with one Item, ages100/101, integer-age overflow, remote
branches, zero carried ID, nullable World, callback interruptions and repeated
direct ticks after death. The last is a method control, not ordinary World
Entity-loop behavior.

All declared deterministic fields match between original and native, including
primitive actor/Item fields and bounds, whole-plane hashes, Stack data, actual
World/Chunk memberships, callbacks and Sand scheduling. Three complete Random
states are paired. An independent LCG audit checks four shared-Math
`nextDouble` calls per dropped Item and unchanged actor/World streams. Raw Item
private constructor clock seeds remain captured without being equated across
runs. Global Entity numeric IDs are excluded.

| Interrupted operation | Actual JU caller PC | Preserved prefix |
| --- | ---: | --- |
| Matching-source cell callback | 159 | Age/movement and Block removal complete; alive |
| Landing placement callback | 255 | Dead; destination Block written |
| Timeout publication callback | 312 | Item in World/Chunk; actor alive |
| Landing publication callback | 280 | Item in World/Chunk; actor dead |
| Null World after no-clip movement | 141 | Age/movement/damping complete |

The native error owns typed children and its exact source callback receipt.
The producer refuses receipt retirement until the tick error retires its child
occurrence. Native checks also exercise double retirement. These controls join
the existing 112 native tick/ownership checks.

Normal verification is archive-free and needs neither a JVM nor the original
JAR:

```text
cmake --build build --target mc_test_falling_tick mc_test_falling_tick_reference
ctest --test-dir build -R '^(entity\.falling_tick(_reference)?|tools\.falling_tick_reference_.*)$' --output-on-failure
```

`compare.py --self-test` and `python -O compare.py --self-test` run rejection
controls without a native process. Ordinary native comparison creates fresh
authored resources and World directories, retains stdout/stderr, checks stable
source/product/packet/resource inputs, and writes `comparison.json` on failure.

To recapture with the supplied archive and JDK17:

```text
python -B tests/reference/entity/falling_tick/capture_reference.py --client-jar PATH_TO_SUPPLIED_JAR --output .local/falling-original-new
python -B tests/reference/entity/falling_tick/export_reference.py --capture .local/falling-original-new
```

Private evidence retains four raw streams and two passive journals. The
exported packet preserves selected raw rows from each VM, unpaired Item entropy,
actual caller frames and loaded Code observations. Processing-only readers
remain separate from the pinned target producer sources.

This finite client component does not qualify renderer pixels, multiplayer,
whole-World tick ordering, every collision/fluid/fire/hook closure, allocation
failure during Item construction or arbitrary runtime World replacement.
