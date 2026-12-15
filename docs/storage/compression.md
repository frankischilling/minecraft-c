# Gzip and zlib memory compression

`mc_storage` exposes [compression.h](../../include/mc/storage/compression/compression.h).
The module accepts borrowed byte spans and returns an owned buffer. Select gzip
or zlib explicitly; neither operation opens files, parses NBT, or closes streams.
All zlib state stays private. See [dependency setup](../dependencies.md) for the
pinned static C library and offline builds.

`mc_compression_encode` produces one checksummed stream using default deflate
level 6. Gzip has MTIME 0, OS 255, and no optional fields. Output is intended for
interoperable readers. Deflate blocks need not be byte-identical to a particular
Java runtime or another compressor.

`mc_compression_decode` validates a complete stream, including its checksum and
trailer. Gzip concatenates adjacent members whose first two bytes are `1f8b`;
every recognized member must be valid. It leaves nonmagic trailing bytes
unconsumed. Zlib stops after its first stream. Optional `consumed` reports the
exact compressed member-end offset, excluding that tail. It does not represent
transport read-ahead or the compressed position of an NBT root. Raw deflate and
preset dictionaries are unsupported.

Defaults are 64 MiB input, 64 MiB output, 128 MiB peak live allocation and 1024
members. Allocation accounting includes the module's allocation headers, zlib
state, output capacity and both old/new buffers during growth. System allocator
overhead is outside this accounting. Caller limits can be smaller; zero byte
limits are valid, while the member limit must be positive. Exact output limits
must still allow trailer validation without requiring a fictitious extra byte.
Input limits apply to the entire supplied span, including any tail.

On success, release the result with `mc_compression_buffer_free`. That function
accepts NULL and resets a non-NULL result to `{NULL, 0}`. On failure, the result
and optional consumed count remain unchanged. Release an earlier owned result
before reusing its result variable. The header documents disjoint storage
requirements. Statuses distinguish invalid arguments/streams, truncation,
resource limits, allocation failure and unexpected backend failures.

To read a compressed compound, decode with explicit limits, call
`mc_nbt_read_compound` on the resulting span, and then release the decompressed
buffer. A successful NBT document owns its retained data. Check compressed and
raw consumed counts separately if the caller requires exact file framing. A
valid container can contain invalid NBT, and a valid raw root can occur before
invalid compressed data.

The original helper reads one compound and closes its wrapper before necessarily
checking the gzip trailer. The C memory module validates all recognized members
and rejects malformed trailers that the original can leave unread. This is a
documented malformed-input departure, separate from valid save behavior. The
[reference notes](../reference/compression.md) record the observed cases and
modern-JDK scope.

This module does not implement region addressing, world schemas, atomic save
replacement, copied-world round trips or writable-world compatibility.

## Native match comparison

On x86-64, the pinned zlib 1.3.2 build compares the body of each candidate
match 16 bytes at a time with SSE2. zlib still selects the candidates,
decides when to stop looking, and retains the first match at a given length.
CMake compiles a separate generated copy from the verified source. Offline
sources that differ from the pin and targets without the supported SSE2
path use the upstream comparison.

The Windows Release comparison compressed 128 authored and 256
client-generated Chunk records. Across nine alternating rounds, the median
paired time fell 9.6% for the authored records and 6.1% for the generated
records. Each process took the median of four measured passes after a warmup.
Windows Release and Linux Clang with sanitizers each matched all 4,704
compressed streams against stock zlib. Those cases covered the Chunk
records, match and window boundaries, compression levels, and explicit
flushes. An independent decoder checked the input bytes for every stream.

Twelve alternating Windows pairs also wrote 512 Chunks through the full
save path, then rewrote all of them twice. The initial pass fell from
352.62 to 318.45 ms at the median. The rewrite medians fell from 304.68
to 284.99 ms and from 303.27 to 275.81 ms. The median paired reductions
were 11.7%, 4.7%, and 10.1%. The resulting region files matched byte for
byte outside their timestamp sectors.

### Hash-chain filtering and sliding

The x86-64 build compares candidate prefix and suffix bytes in native words.
For a candidate to beat the current match, all bytes through the current
length must match. The same search order and stopping rules continue to
select the match. When zlib slides its window, SSE2 unsigned saturating
subtraction adjusts eight 16-bit hash positions at a time. Positions below
the slide distance become zero.

Six paired Windows x64 Release runs compared the combined change with the
earlier SSE2 matcher. Median paired compression time fell 9.7% on 423 records
captured from a live Far-view client, 3.8% on 256 earlier generated records,
and 13.3% on 128 authored records. The generated CMake build matched stock
zlib byte for byte on 5,127 streams, including boundary, level, strategy,
window, and flush controls. An independent decoder reproduced each input.

Twelve paired runs through the complete save path compared the codec versions
with the same region cache. Median paired elapsed time fell 6.2% for the first
512-Chunk write and 8.4% for the first rewrite. The second rewrite was 2.9%
slower at the paired median, with six pairs faster and six slower. Region
contents matched outside the wall-clock timestamp sectors.

### Hash updates for repeated bytes

When the encoder emits a distance-one match of at least 18 bytes, every
three-byte string inside that run has the same hash. The pinned x86-64
encoder writes eight previous-position links at a time. It splits the write
at the end of the ring and uses ordinary insertion for the final two string
positions, which can reach bytes beyond the run. The resulting hash heads
and links preserve candidate order and the compressed bytes.

A diagnostic pass on 423 records from an authored Far-view save counted
12.69 million eligible insertions out of 34.21 million match-insertion loop
steps. The Windows MSVC Release build ran eight alternating pairs per corpus
on one logical CPU of a Core i9-10900F. Every pair used fewer thread cycles.

| Chunk input | Records | Median paired reduction in encode cycles |
| --- | ---: | ---: |
| Saved during settled Far-view play | 423 | 20.7% |
| Client-generated | 256 | 27.2% |
| Authored | 128 | 42.5% |

In twelve Windows Release pairs through the complete save path, median
paired elapsed time fell 28.0% for the first 512-Chunk write, 30.3% for the
first rewrite, and 26.9% for the second rewrite. The region files matched
outside their timestamp sectors.

Windows Release and WSL Clang with ASan and UBSan each matched 9,687 streams
against upstream zlib on the same platform. The controls cover input and
window boundaries, compression levels, strategies, and explicit flushes.
An independent decoder reproduced every Windows input. The native regression
compares the complete previous-position table against scalar insertion at
ring boundaries and above position 32,767.

Three separately instrumented Far-view pairs captured 27 autosaves. Each
saved 24 Chunks. The autosave took 4.8% fewer main-thread cycles at the
paired median and used fewer cycles in all three pairs. The median of the
three process medians for elapsed time moved from 24.75 to 25.01 ms. The
longest autosave after the change took 78.29 ms.

All four uninstrumented Windows Far-view pairs completed a focused
ten-second interval. Median FPS moved from 37.31 to 39.74 and median p99
frame time from 86.82 to 73.80 ms. FPS improved in three pairs and p99 fell
in all four. Host CPU use ranged from 81.6% to 96.0%. The new build generated
more Chunks in every pair, so these runs include different amounts of
terrain work. [Per-pair measurements](../../tests/benchmarks/zlib_repeat_runs_windows.json)

### Constant-byte runs inside other matches

An accepted match can contain repeated bytes even when its distance is
greater than one. The pinned x86-64 encoder checks for these runs within
the match and batches the hash-chain links for complete three-byte strings.
The original insertion code handles strings that cross each run boundary.
The distance-one shortcut still handles matches it can batch directly.

A sampled baseline save estimated 692,431 thread cycles per written Chunk
for bulk compression calls and 72,114 for the Region commit. On the 423
settled Far-view records, another 18.65 million of the 34.21 million match
insertions could be batched inside other matches. The existing shortcut
covered 12.69 million.

Eight alternating Windows Release pairs per corpus compared the first
batching implementation with the previous encoder. Each process was pinned
to one logical CPU. Every pair used fewer encode cycles.

| Chunk input | Records | Median paired reduction in encode cycles |
| --- | ---: | ---: |
| Saved during settled Far-view play | 423 | 32.9% |
| Client-generated | 256 | 51.8% |
| Authored | 128 | 45.3% |

Ten alternating pairs wrote 512 Chunks and then rewrote all of them twice.
Median paired writer-cycle reductions were 19.6%, 21.3%, and 23.4%, with
every cycle pair faster. Median paired elapsed-time reductions were 19.5%,
8.1%, and 19.1%. Elapsed time improved in seven, six, and seven pairs.
An independent decoder read all 513 stored records in each result. The
Region files matched outside their timestamp sectors.

Windows Release and WSL Clang with ASan and UBSan each matched 13,087
compressed streams byte for byte against upstream zlib on the same
platform. The additional controls cover internal runs, alignments,
window boundaries, compression levels, strategies, and flushes.
[Per-pair measurements](../../tests/benchmarks/zlib_internal_runs_windows.json)

#### Skipping probes on nonconstant matches

A run of at least 17 equal bytes beginning at any of the first 16 positions
must include bytes 15 and 16. If those bytes differ, the encoder can use
scalar insertion for those positions and resume probing farther along
the match. The check stays inside the available match bytes.

The first batching implementation used 21.1% more cycles on a synthetic
corpus of long periodic matches without constant-byte runs. With the
two-byte check, the paired median was 8.3% lower than the pre-batching
encoder and 19.8% lower than the first batching implementation. A second
copy of the pre-batching encoder used 3.6% fewer cycles than the first copy
in the same comparison.

Eight alternating Windows Release pairs per Chunk corpus measured
31.2% fewer encode cycles on settled-save records, 49.0% fewer on generated
records, and 41.1% fewer on authored records than the pre-batching encoder.
The settled records used 3.2% more cycles than the first batching
implementation in the same comparison.

Eight further pairs exercised all three 512-Chunk writes. Median paired
elapsed times fell 21.9%, 18.5%, and 15.0%. Cycle reductions were 21.8%,
18.4%, and 15.8%. Every pair used fewer cycles and less elapsed time
on each pass. The Region files matched outside their timestamp sectors.

Windows Release and WSL Clang with ASan and UBSan each matched 16,287
streams against upstream zlib. The extra controls include constant runs
starting at different positions within a repeated pattern.
[Per-pair measurements](../../tests/benchmarks/zlib_internal_runs_windows.json)

#### Final links in a constant run

On x86-64, a partial final group of previous-position links uses an
overlapping eight-entry store within the same contiguous range. The
overlap writes the same link values. The split at the ring boundary
still separates the two ranges, and ranges shorter than eight entries
use scalar stores. The native test compares the entire ring with scalar
insertion across all tail lengths and several wrap positions.

Eight alternating Windows Release pairs replayed 300 Chunk records
from the authored Far traversal. Median paired encode time fell 3.2%,
with all eight pairs faster. Thread cycles fell 2.9%, with seven pairs
faster. On 128 synthetic periodic records median elapsed time rose 0.4%,
in line with the repeat of the baseline. All output streams matched byte
for byte and an independent decoder reproduced the inputs.

Across two eight-pair rounds through the Region writer, median paired
elapsed time fell 0.7%, with 11 pairs faster. The replay wrote the same
300 records and measured 11 rewrites per process after the initial write
and first rewrite. Region images matched outside the wall-clock timestamp
table. The reader independently checked all 300 stored records.
[Codec, Region and traversal measurements](../../tests/benchmarks/traversal_autosave_windows.json)

## Adler-32 checksums

The pinned x86-64 zlib build uses SSE2 to update Adler-32 for spans of at
least 64 bytes. It accumulates byte sums and weights in 2 KiB blocks.
Short spans, noncanonical starting states, other targets, and offline
sources that differ from the pin use the upstream implementation.

Ten alternating Windows x64 Release pairs used the same input records
and the same zlib archive apart from the checksum object. Decompression
timed `uncompress` on prepared streams, and the encode measurement timed
level-6 zlib compression. The table gives median paired time reductions.

| Chunk records | Checksum only | Decode | Encode |
| --- | ---: | ---: | ---: |
| 423 from a settled Far-view save | 68.6% | 27.0% | 3.1% |
| 256 client-generated | 68.5% | 22.6% | 12.4% |
| 128 authored | 70.2% | 25.8% | 6.1% |

Ten further pairs wrote 512 Chunks through the native save path and
rewrote all of them twice. The paired median reductions were 4.6% for
the initial write, 4.7% for the first rewrite, and 4.4% for the second
rewrite. The corresponding workloads improved in seven, seven, and nine
pairs. The region bytes matched outside the timestamp sectors.

The scalar and SSE2 builds produced identical outputs on 5,127
compressed streams. An independent decoder reproduced every input.
Another 14,257 checksum controls compared the implementation with stock
zlib, including unaligned spans, noncanonical seeds, and split updates.
[Per-pair measurements](../../tests/benchmarks/zlib_adler_windows.json)

### Zero runs in Adler-32

The checksum recognizes consecutive 64-byte zero groups within its
existing 2 KiB block. Each zero contributes the current first sum to the
second sum, so the verified prefix uses one multiply and add. The rest of
the block keeps the existing weighted sum. Tests compare the stored
checksum with a scalar calculation for unaligned inputs, all-zero inputs,
and zero runs interrupted near group and block boundaries.

Eight alternating pinned Release pairs encoded and decoded the same 300
Chunk records. The periodic input serves as a separate control. All
compressed streams matched byte for byte, and an independent decoder
reproduced the input records.

| Build | Median decode before / after | Median paired decode reduction |
| --- | ---: | ---: |
| Windows x64 MSVC | 15.421 / 15.061 ms | 1.8% |
| WSL x64 GCC | 13.153 / 12.801 ms | 2.4% |

Windows encode cycles fell 1.1% at the paired median. The WSL encode
comparison and the Windows native Region rewrite stayed within their
repeat-run variation. The Region images matched outside the timestamp
sectors. The reported decode times cover the codec.

## Copies in the inflate fast path

The pinned zlib fast decoder fills a distance-one match with its preceding
byte. It copies a disjoint match directly when the length is at most the
distance. Both operations require at least 16 bytes and a source in the
current output buffer. Short matches, other overlapping matches and
matches from the sliding window retain zlib's byte loop. CMake builds the
change from a verified copy of `inffast.c`.

Twelve alternating Release pairs loaded each of the three authored
[289-Chunk worlds](../world/storage.md#block-id-normalization) on a
Core i9-10900F. Both builds included the Block ID normalization change.
All five Chunk planes, cache counts, retirement and input files apart
from the session lock matched. Every paired load was faster. The table
shows median elapsed milliseconds and median paired reductions.

| Saved Chunks | Windows MSVC | Reduction | WSL GCC | Reduction |
| --- | ---: | ---: | ---: | ---: |
| Empty | 51.92 → 30.34 ms | 41.0% | 50.16 → 28.17 ms | 43.4% |
| Layered | 45.01 → 33.39 ms | 25.9% | 40.57 → 30.99 ms | 23.4% |
| Mixed IDs | 44.93 → 32.81 ms | 26.4% | 40.50 → 30.61 ms | 24.2% |

Eight Windows codec pairs reduced median decode from 15.18 to 6.48 ms
for 300 saved Chunk records and from 3.88 to 3.19 ms for the periodic
control. The paired reductions were 57.2% and 16.5%. Incompressible
input and periods of two through four bytes stayed within repeat
variation. Compressed bytes matched, and an independent decoder
reproduced every record in all four corpora. The compression test
also decodes a fixed block with repeated and disjoint matches on both
sides of the fast-path cutoff and checks the output limit.

The load measurements use cached files and include storage, parsing and
ChunkProvider admission. A separate Xvfb client comparison measured the
frame that opens the World and the settled frames after reload.
[Saved-world frame measurements](../performance/saved-world-frames.md)
