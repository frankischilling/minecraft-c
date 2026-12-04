# Hosted build performance

## Shared test objects

The Windows Release build compiled the same four gameplay test support files for 42 executables. They check World loading, rendered entities, entity refresh and input focus. All three sets of compiler options produced identical preprocessed bytes for each source. Together those four inputs totaled 4,403,016 bytes.

The CMake object library now compiles the four sources once. In the same configuration, Ninja generated four compile rules for them, down from 168. All 1,490 CTest names, commands and runtime properties matched before and after the change. Each executable keeps its own test entry point, compile definitions and link dependencies. The Windows frame observer obtains its support objects from the generated link rule and checks their filenames before linking.

## libcurl example targets

The resource downloader links the pinned libcurl library. CMake now disables the optional libcurl examples when configuring that dependency. In a Windows Debug Ninja build, this removed 128 example executable targets and 256 example compile rules. The generated Ninja file shrank from 8,290,891 to 7,694,367 bytes.

All 3,089 default build commands and the full CTest descriptions for all 1,406 configured tests matched before and after. The examples were already excluded from the default build. One warm configuration took 24.05 seconds with the examples and 26.65 seconds without them.

## Source binding checks

The checker resolves each manifest path once per run and hashes each canonical
file once. It still compares every manifest entry against the resulting digest.
Temporary-file tests cover conflicting entries for the same path, different
names for one file, and missing files and paths outside the checkout.

Six alternating Windows pairs with CPython 3.14.3 matched the full checker
output. Median wall time fell from 6.71 to 4.16 seconds. A separate trace counted
17,003 path resolutions before the change and 6,612 afterward. Both versions
reported 6,576 distinct current files.

## CTest shard balance

The five jobs for each compiler use the same checked-in cost table. The
shard runner keeps CTest dependencies and fixtures together, assigns the
heaviest groups first, and places each group on the shard with the lowest
estimated load. It gives unlisted tests one unit of cost and keeps CTest's
registration order within each shard. CTest still schedules tests inside each
job and enforces its resource locks.

The table uses the median reported duration for each test across MSVC, GCC
and Clang in [the baseline run](https://github.com/frankischilling/minecraft-c/actions/runs/46552585519).
It lists the 100 tests with medians of at least six seconds, rounded up to
whole seconds. For tests present on only one or two hosts, the median uses
the available observations.

| Job | Largest shard sum with striping | Largest shard sum with costs |
| --- | ---: | ---: |
| Windows MSVC | 590.8 s | 448.1 s |
| Linux GCC | 774.0 s | 652.0 s |
| Linux Clang | 778.2 s | 483.8 s |

These sums redistribute the same logged test durations. Tests run in parallel,
and their durations can vary with the other tests running on the same host.
The sums estimate workload balance. In the
[weighted run](https://github.com/frankischilling/minecraft-c/actions/runs/46554864326),
the slowest test step fell from 198 to 144 seconds on GCC, 198 to 135 seconds
on Clang and 150 to 146 seconds on Windows. Each run passed the same 1,382
Windows tests and 1,441 tests per Linux compiler. Total workflow elapsed time
was 8m 57s before and 8m 31s after. Runner load and build times varied.

### Refreshed weights trial

Weights from two newer matrices reduced the projected maximum shard sum
in a third run. The hosted trials then ran the same 1,414 Windows tests
and 1,475 tests per Linux compiler. Their slowest test steps took the
following wall times. [Baseline](https://github.com/frankischilling/minecraft-c/actions/runs/47078590536) ·
[First trial](https://github.com/frankischilling/minecraft-c/actions/runs/47080867019) ·
[Second trial](https://github.com/frankischilling/minecraft-c/actions/runs/47083055175)

| Job | Previous weights | First trial | Second trial |
| --- | ---: | ---: | ---: |
| Windows MSVC | 140 s | 155 s | 139 s |
| Linux GCC | 148 s | 186 s | 195 s |
| Linux Clang | 148 s | 187 s | 192 s |

The larger Linux test steps lasted longer in both trials. The workflow
returned to the previous weights.

### Executables per shard

Linux and Windows save each job's CTest selection before building. Ninja
builds the executables that those tests use and any default executables
assigned to the shard for build coverage. Each shard keeps the common
default targets. Taken together, the five shards still cover the full
default Ninja build.

On a clean Clang 21.1.8 ASan and UBSan configuration in WSL, the default
graph contains 740 executable links and 3,196 commands. The five shard
graphs contain 178 to 195 executable links and 2,052 to 2,087 commands
each. They partition all 1,469 locally configured tests. A clean Windows
MSVC Debug configuration produces the same five target sets as the
previous Windows planner.

## SDK cleanup

The native Linux jobs remove the hosted Android and .NET SDKs while CMake
configures the project. These SDKs are not native build dependencies. Cleanup
is joined before the step returns, and a failed configuration still waits
for it. Configuration and cleanup keep their separate exit-status checks.

The cleanup now deletes each SDK directly. It no longer runs a recursive
`du -sh` immediately before a recursive deletion of the same tree. The
before/after `df` reports still record available workspace storage. The later
build/cache size report remains intact.

The motivating [hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/41921975633)
passed all four jobs. Its GCC configure/cleanup step took 324 seconds, while
CMake reported 56.2 seconds configuring and 1.2 seconds generating. After CMake
wrote the build files, the log waited 182.73841 seconds for the Android size
line (`12G`), then 73.951549 seconds until the .NET size line (`5.8G`).

Those intervals contain concurrent cleanup work and do not isolate each
operation's CPU or elapsed cost. They identify a delay in the joined cleanup
after configuration had finished. Removing the duplicate size traversals
does not change the SDK deletion targets, compiler settings, test selection,
sanitizers or runtime. No precise CI speedup or gameplay FPS gain follows
from this log alone; later job durations retain their own runner/cache scope.

## Linking sanitizer executables

Hosted Linux executable links use LLVM lld through the compiler driver.
Builds retain debug line tables and the ASan and UBSan runtimes. Shared
library links use the default linker.

An Ubuntu WSL comparison relinked five storage and World-saving tests from the
same Clang 21.1.8 ASan and UBSan objects. Both linkers compressed debug sections.
Eight alternating pairs ran up to four links at a time on four logical CPUs.
Median batch time fell from 1,297.84 to 427.95 ms with lld 21.1.8. The five
executables grew from 122.85 to 124.84 MB in total. This sample measures local
links for those five targets. Hosted build time also includes compilation,
downloads and cache handling.

### Debug section compression

Linux runners with at least 80 GiB free during configuration link sanitizer
executables with uncompressed DWARF. Below that threshold the runner uses
zlib compression and removes the unused hosted SDKs.

Eight alternating WSL2 pairs relinked the same 16 sanitizer executables
with LLD 18.1.8 and up to six concurrent links on four logical CPUs. Omitting
debug section compression reduced the median batch time from 6.65 to
5.96 seconds and was faster in all eight pairs. Total output grew from
1,351 to 1,478 MB. The comparison reused the same Clang 21.1.8 objects and
archives for every link.

For all 16 executables, the entry point, program headers, loaded sections
apart from the build ID, and decoded DWARF matched. LLVM's symbolizer returned
the same source file, line and column for each executable's main function.
The measurements cover linker time and executable size. [Raw link samples
and binary checks](../../tests/benchmarks/ci_linux_debug_links.json)

## Linking clean Windows Debug executables

Windows CI links Debug executables with `/INCREMENTAL:NO` and keeps `/debug`
for PDBs. The job builds in a fresh directory and restores compiler cache
entries. It has no prior executable or incremental link database to reuse.
Local Debug builds keep the default linker flags.
[MSVC incremental linking](https://learn.microsoft.com/en-us/cpp/build/reference/incremental-link-incrementally?view=msvc-170)

Six alternating Windows MSVC 19.51 pairs linked eight test executables from
the same Debug objects. Each batch wrote fresh outputs and ran up to four
links concurrently. Median batch time fell from 1.486 to 0.627 seconds. Every
pair was faster with `/INCREMENTAL:NO`. The eight builds produced PDBs in
both modes, and the setting eliminated 35.1 MB of incremental link databases
per batch. The sample measures local clean links. Hosted runtime also depends
on runner load, compiler cache restoration and test execution.

Hosted Windows Debug builds now use LLVM's `lld-link` with the MSVC compiler.
Ninja runs up to four jobs and each LLD process uses one thread. Executable
and shared library links keep `/debug` and disable incremental linking.

On a Windows x64 host limited to four logical CPUs, two alternating pairs
relinked the same 731 executables and shared libraries from MSVC 19.51 Debug
objects without recompiling. MSVC's linker took 111.08 and 110.05 seconds.
LLD 22.1.0 took 88.95 and 82.52 seconds. Median time for the full build's
link steps fell from 110.57 to 85.74 seconds. A separate clean LLD build
passed 12 focused CTests. All eight sampled executables from each linker had
matching PDB identifiers and retained debug information. These are local
link measurements.
[CMake linker selection](https://cmake.org/cmake/help/latest/variable/CMAKE_LINKER_TYPE.html)

## Hex output in storage and population tests

The Chunk storage probe encodes 128-byte blocks before writing to stdout.
The population probe reserves space for each byte array or saved file once,
checks the JSON size limit, and writes lowercase hex directly into its buffer.
Both probes still emit two digits per byte. The named-data and full World save
replays validate the origin snapshot through their comparison functions once
before checking the additional snapshots.

Three alternating Windows MSVC Debug pairs ran the same six Python test
commands with up to four workers. Both sets of probes used the same linker
flags and the same Python checks. All 36 test commands passed.

| Test | Median before | Median after |
| --- | ---: | ---: |
| Chunk storage reference | 28.07 s | 19.19 s |
| Dedicated population replay | 25.68 s | 19.98 s |
| Named-data replay | 23.33 s | 13.59 s |
| Full World save replay | 13.42 s | 9.09 s |
| Save and readback replay | 17.31 s | 9.59 s |
| Population ring replay | 14.57 s | 9.65 s |
| Elapsed batch | 37.94 s | 23.23 s |

Each case ran faster in all three pairs. The figures include Python checks,
native process startup and fixture I/O on this machine. A separate replay
matched the exit status and both output streams for all 275 Chunk probe
requests, including the seven malformed input checks.

## Screenshot pixel validation

The client test decoder takes PNG filter-zero rows directly from the bounded
deflate output. It also fills the three color channels of an opaque RGBA row
with slice assignments when a capture is RGB. CRC, deflate and pixel checks
still run. Mixed-row RGB and RGBA fixtures cover all five filters, including
predictors that use a preceding unfiltered row.

Alternating Windows runs used one Release client executable and the same
authored fixtures. All 60 captures were RGBA with filter-zero rows. All
paired captures produced identical decoded RGBA digests. Durations cover
each complete test command.

| Test | Pairs | Median before | Median after | Median paired reduction |
| --- | ---: | ---: | ---: | ---: |
| World inspection | 4 | 8.73 s | 5.59 s | 33.0% |
| Client startup | 2 | 12.36 s | 6.57 s | 46.8% |

[Paired test durations and pixel digests](../../tests/benchmarks/client_png_decode_windows.json)
