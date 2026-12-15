# Build and tests

## Single-player checks and frame timings

Three Windows Door scenes covered wood placement and opening, iron placement
and refusal with an obstruction above. Reselecting the wooden Door World
restored the closed halves and the saved Player. One fresh click opened it.
Independent decoding checked both saves. [Door checks](../world/doors.md)

A changed-light update across two Chunks uses 8–11% fewer median CPU cycles
in paired Windows measurements. Average FPS rose slightly in two Far-view
pairs. Frame p99 fell in one pair and rose in the other.
[Lighting callbacks and real client frames](../performance/light-callbacks.md)

Four original runs covered the Bow’s 28 prepared calls. The native
comparison matched 23 returns and five exception prefixes. The Windows
Slime contact scenes separately checked HUD and saved health at 20, 18
and 20 for a small Slime, a larger Slime in reach and one out of reach.
[Bow comparison](../item/bow-use.md) and [Slime contact](../entity/player-action.md#slime-contact)

Perlin gradient selection used 16.8% fewer median CPU cycles per generated
Chunk across eight Windows pairs. In two Far-view pairs that generated
terrain during play, median FPS went from 31.67 to 31.10 and frame p99
from 98.59 to 137.80 ms. The runs advanced different numbers of ticks
under heavy host load. [Individual pairs](../performance/noise-sampling.md#perlin-gradient-selection)

Stone Button placement, activation, release and neighbor changes matched
480 original cases. Three consecutive Windows client runs placed the Button,
powered redstone dust and reloaded the released circuit.
[Stone Button checks](../world/buttons.md)

At Far view distance, the client was still loading Chunks after 30 seconds.
Median FPS across four runs per build rose from 51.45 to 56.89. Three pairs had the same number of ticks in both runs.
Their median 99th-percentile frame interval rose from 29.20 to 31.73 ms.
[Full measurements and individual runs](../performance/noise-sampling.md#integrated-client-frames)

With all 784 Chunks loaded, two further pairs advanced 200 World ticks without
loading or compiling another Chunk. Median FPS rose from 122.42 to 133.73.
Aggregate host CPU usage was 98.3% to 99.5%.
[Warmed client timings](../performance/noise-sampling.md#fully-warmed-client-frames)

On Linux, 15 client and World checks passed under Clang 21.1.8 with ASan,
UBSan and leak detection. The Creature-distance mob tick passed separately.
Eight additional lighting tests require a matching reference driver. They
passed under software-rendered Mesa 25.2.8 with LLVM 20.1.2.
The same tests reported a missing reference profile under Mesa 26.0.8.

## Player sleep packet checks

Each packet mutation test now decodes a fresh tree from one serialized copy
of the accepted JSON. Both Python modes still reject the same 668 corruptions.
In a local Windows comparison, ordinary Python went from 12.29 to 6.31 seconds
and Python `-O` went from 12.58 to 6.58 seconds. The earlier hosted Windows
job spent 33.28 and 34.24 test-seconds on those cases, respectively.
[Hosted CI baseline](https://github.com/frankischilling/minecraft-c/actions/runs/44559762382).

## Chunk lighting query measurements

Two fixed-work Windows comparisons measured 42 samples per build and query.
Median brightness query time fell by 42–56% and minimum-brightness query time
fell by 41–43%. Material-query medians rose and several other getters varied
between runs. All 24 benchmark processes passed their state and ownership checks.

Four of six frame runs lost the fixed camera pose, invalidating the FPS
comparison. A separate save/reselection scenario passed 1,775 checks across 49
frames on `DISPLAY2`. The focused Windows and Linux selections passed 11 and
eight tests, respectively. [Measurements and reproduction](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/performance/chunk-rendering.md#packed-light-and-registry-lookups).

## Loaded MobSpawner preview

The full MSVC Release build and all 1,345 configured Windows tests pass in
472.08 seconds, retaining every earlier name with four additions and no skips.
GCC 15.2 passes 29 selected sanitizer tests; Clang 21.1.8 passes 20 plus two
selector/recenter regressions. Both use ASan, UBSan and leak detection. Local
all-target Linux builds ran out of WSL space; only the affected targets were
rebuilt after cleaning generated products. Full local Linux suites are not
claimed.

The monitor-2 scene passes 1,236 checks across sixteen full World/HUD frames,
ordinary save/reselection, one cached Pig rebound to the new World, live Entity
list exclusion and checked window cleanup. The named-factory fixture passes
552 checks on all three native hosts, with a separate finite original-backed
subset. [Implementation and limits](Spawner-rendering).

## Orphan Bed foot validation

Two fresh unchanged-original JDK17 runs agree on the normal wake and an Item
publication exception. Native comparisons select 44 values per case. Separate
controls exercise multiple drops, crop constructor order, a missing Math owner,
an outstanding callback scope and staged cleanup of a real sleeping-Player
Arrow hit. Ordinary and optimized Python reject nineteen damaged packet inputs.
[Testing details](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#orphan-bed-foot-drop-during-player-wake)

The complete Windows client suite passes 1,148 tests in 545.26 seconds. The
Linux Clang 18.1.8 Debug headless suite passes all 994 in 538.29 seconds with
ASan, UBSan and leak detection. All earlier names remain, nine are added on
each host, and none is skipped or unrun. Both native hosts match 88 selected
original values with checked cleanup. The first Linux sweep finds a leaked
Math hold in the multiple-drop test fixture; the corrected fixture retires
both occurrences before its final release.

Fresh monitor-2 scenes pass 1,515 Bed sleep/dawn/save checks and 396 Arrow/Pig
checks, with independent save readback, window cleanup and six inspected
images. The runtime qualification freezes 6,074 public files; formatting checks
all 2,378 C source/header/fragment files. These scenes cover ordinary wake and
an awake Pig. Graphical sleeping-Player Arrow damage remains unqualified.

## Recursive wake validation

Two unchanged original client runs agree on 405 values across three prepared
wake cases. Native tests compare 34 values per case, including both callback
snapshots, final Bed cells, raw pose and size words, the sleeping flags and
the return or exception. Native controls also check height changes, a failed
range observer, and cleanup of the actual retained wake during an Arrow hit.

The complete Windows MSVC Release client suite passes all 1,139 tests in
526.20 seconds. All earlier names remain and nine tests are added. The first
full sweep catches a redundant legacy producer retain during owned wake
cleanup. The final control saturates the receipt count and requires successful
retirement without changing that count or replaying a callback.

Linux Clang 18.1.8 Debug passes all 985 headless tests in 585.73 seconds with
ASan, UBSan and leak detection. Neither final suite skips or leaves tests
unrun. Each host matches all 102 selected original wake values and finishes
checked cleanup with empty native stderr. The earlier failed sweeps remain
separate in the detailed test record.

Two fresh monitor-2 scenes pass 1,949 Bed placement/sleep/dawn/save checks and
463 Arrow/Pig impact/pause/save checks. Independent state readback, window
cleanup and inspection of all six images pass. These scenes exercise ordinary
World wake and damage to an awake Pig; graphical sleeping-Player damage remains
unqualified. Formatting checks all 2,376 source/header/fragment files.
[Testing details](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#recursive-bed-notification-during-player-wake)

## Slime removal validation

The focused native tests cover signed size, exact-zero health, callback
mutation, publication order, Math refusal and checked cleanup. They also prove
that retiring a rejected call leaves the older work alive. Eleven ordered
records per native host match an unchanged client capture made with Windows
JDK17. Child constructor entropy is separate.

The final Windows MSVC Release client suite passes all 1,130 tests in 571.08
seconds. The final Linux Clang 18.1.8 Debug headless suite passes all 976 tests
in 592.10 seconds with ASan, UBSan and leak detection.

The two monitor-2 scenes pass 863 and 712 checks with ordinary Timer and World
ticks. Each returns terrain and HUD, pauses and saves through the SDK, and
independently reads four living size-one Slimes from committed NBT. Both
windows are gone after cleanup. The split, pause and title images were
inspected. Direct call receipts and original comparisons come from separate
tests.

The [test record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#slime-removal-and-splitting)
keeps the focused runs, broader runs and earlier setup refusals separate.

## Arrow damage and Ladder qualification

The complete strict Windows MSVC Release client build passes all 1,099
configured tests in 475.42 seconds. Linux Clang18 Debug with ASan, UBSan and leak
detection passes all 251 selected tests in 85.93 seconds. Neither run has failed,
skipped or unrun tests; full Linux-suite qualification remains separate.

Twenty fresh unchanged-original Ladder records match each native host. Both
original runs use Windows JDK17. Native fixtures pass 434 checks each, including
ordinary drops and failures; the original remote-World fixture excludes Item
construction and keeps notification counts separate.

Two rebuilt monitor-2 scenes pass: Arrow/Pig with 462 checks and Zombie with
466 checks. Pig health changes from ten to six with no surviving Arrow. Zombie damage changes Player
health from twenty to fifteen and statistic 2021 by five. SDK pause/save,
independent committed-state readback and absent windows pass. All six captures
were inspected. The first hit frames qualify terrain/HUD and state; actors are
visible in the paused frames, without an individual actor-draw receipt. The
Arrow scene is causal evidence, not a direct receipt for bytecode 741.

The 6,025-file public inventory stays frozen through builds, tests, original
comparisons and gameplay. Six current maps cover 14,641 entries and 6,024 files;
five bundles retain 224 source/helper pins and five exact digests. All 2,362 C
files pass the pinned formatter. Each scene preserves 2,374 source/product
inputs and 413 assets during execution. After those frozen runs, two
presentation inputs are normalized from CRLF to their exact staged LF bytes.
Python AST and exact Windows/Linux test inventories remain identical; all forty
affected tests pass again on Windows and sanitized Linux. Runtime/native C
sources and scene executables keep their qualified bytes. Three result documents
and four current maps record that successor without a retrospective byte claim.
Two admitted old-fixture failures and the strict-Clang conversion failures remain recorded; final thirteen protected
compatibility tests pass in 29.21 seconds.

The [current test record](https://github.com/frankischilling/minecraft-c/blob/0eefdcf476d3630cf5566b9fac56cce3a3cc201b/docs/testing.md#arrow-victim-damage-player-drops-and-presentation-ownership)
keeps finite native modes, historical comparisons and the remaining GS35 wake,
cold/foreign graph, delayed Slime, audiovisual and FPS limits separate.
Historical results below retain their original scopes.

The first exact-head hosted run passes formatting and both full Linux jobs
(1,170 tests each), but Windows Debug exposes three Math fixture comparisons
that assume pooled string addresses. The corrected fixture preserves exact
copied-proof and owner checks while comparing independent labels by text.
All three unpooled modes and five ordinary checks per host pass locally.
Bounded console diagnostics and retained CI Math captures now expose future
failures directly. [Follow-up run 42895038271](https://github.com/frankischilling/minecraft-c/actions/runs/42895038271)
passes exact head [`0eefdcf4`](https://github.com/frankischilling/minecraft-c/commit/0eefdcf476d3630cf5566b9fac56cce3a3cc201b):
all four jobs succeed. Windows passes 1,111 tests in 688.43 seconds, GCC passes
1,170 in 872.82 seconds and Clang passes 1,170 in 593.62 seconds. Formatting
checks all 2,362 C files. There are no skipped or unrun tests. The actual checkout
merge tree equals the published head tree. This includes the corrected Math
controls under Windows Debug; the earlier failure keeps its original scope.

## Arrow early-failure regressions

Six retained-parent modes now cover nullable World/code/Math, failed and cold
Math, and admission/FP refusal with real construction, typed inspection and
checked retirement. Local Windows MSVC Release and Linux Clang18 Debug with
ASan, UBSan and leak detection each pass the same 32 selected tests without
skips, in 55.24 and 34.04 seconds. The six new native modes pass 1,194 checks
per host; each normal/optimized Python protocol control passes twelve synthetic
positives and 205 refusals. The [testing record](https://github.com/frankischilling/minecraft-c/blob/df9538d0bc0d32126b1ccec1699b3a4bbe0ada0e/docs/testing.md#arrow-early-failure-controls)
retains the exact scope. These are targeted tests, not a full-suite or FPS result.

[Hosted run 42714384900](https://github.com/frankischilling/minecraft-c/actions/runs/42714384900)
passes this exact head: Windows 891 tests in 670.71 seconds, GCC 950 in
582.16 seconds, Clang 950 in 477.32 seconds, and formatting of 2,317 files.
There are no skipped or unrun tests. Every prior name remains, with exactly
eight additions per platform; the tested checkout tree equals the published
head. All three jobs compile and link the new fixture. The optional Arrow
workload is not compiled by these Debug jobs; its local Release comparison
retains its separate scope.

Repeated [Arrow World intervals](https://github.com/frankischilling/minecraft-c/blob/67a8dfe8cf6c5f1bd4980551fb2e03fa34445ad5/docs/performance/arrow-world-tick-baseline.md), [`67a8dfe8`](https://github.com/frankischilling/minecraft-c/commit/67a8dfe8cf6c5f1bd4980551fb2e03fa34445ad5):
twelve strict Windows Release processes pass 276 fresh intervals, 2,208 World
returns and 437,184 checks. Each process retains two warmups, 21 measurements
and 64 separate raw clock pairs; complete observations and checked cleanup pass.
Independent retained-data replay and source/product guards verify. Eighteen
affected regressions pass in 26.42 seconds. The eight-Arrow process medians
range 8.0175–8.2700 ms per eight-call interval. This is a local baseline,
without allocator attribution, an optimized comparison or FPS/Linux-workload
qualification. [Hosted run 42691268404](https://github.com/frankischilling/minecraft-c/actions/runs/42691268404)
passes Windows 883, GCC 942, Clang 942 and formatting 2316. No tests are
skipped or unrun; every prior test name remains, and the actual checkout
tree equals this head. Hosted Debug jobs do not enable the optional
benchmark, so this adds no Linux benchmark runtime qualification.


Optional [Arrow World tick workload](https://github.com/frankischilling/minecraft-c/blob/446fc86af727cb99278d727e01d3f5069f561b14/docs/performance/arrow-world-tick-baseline.md), [`446fc86a`](https://github.com/frankischilling/minecraft-c/commit/446fc86af727cb99278d727e01d3f5069f561b14):
three fresh Windows Release cells qualify empty/one/eight Arrows with thirty
loaded Chunks and eight real World calls each. All 4,752 checks and checked
cleanup pass; eighteen affected regressions pass in 27.81 seconds. Raw clocks
and complete observations are retained. These are single cold intervals,
without allocator attribution, repeated-cohort, Linux benchmark or FPS
qualification. [Hosted run 42686436401](https://github.com/frankischilling/minecraft-c/actions/runs/42686436401)
passes Windows 883, GCC 942, Clang 942 and formatting 2316 with no skipped
or unrun tests and the same prior test names. Its Debug jobs did not
compile the optional benchmark; local Release qualification stays separate.


Recorded Native close: [`c72316cb`](https://github.com/frankischilling/minecraft-c/commit/c72316cb3c02b16f1cb1f8e79f289f09badaceb7).
Windows MSVC Release and Linux Clang18 Debug ASan/UBSan with leak detection
each pass eighteen selected tests in 25.74 and 19.20 seconds, with no skips
or failures. Four real direct modes perform 175 checks; two existing SDK
modes add 390 checks and six World C entries. All seven target products,
complete captures, current Source and dependency/ownership guards verify.
The final eighteen-test logs are retained. The initial fixture compiler
failure and earlier missing-summary-log limitations remain documented.

[Hosted run 42677382059](https://github.com/frankischilling/minecraft-c/actions/runs/42677382059) passes this head:
Windows 883/883 in 666.00 seconds, GCC 942/942 in 603.70 seconds,
Clang 942/942 in 752.11 seconds and formatting of 2,315 files. Complete
logs show no skipped or unrun tests. All preceding names remain; exactly
six damage-close tests are added per platform. The checkout merge tree
equals the pushed head tree.
The [Living sound contract](https://github.com/frankischilling/minecraft-c/blob/c72316cb3c02b16f1cb1f8e79f289f09badaceb7/docs/entity/living-damage.md#recorded-native-close)
and [Player ally contract](https://github.com/frankischilling/minecraft-c/blob/c72316cb3c02b16f1cb1f8e79f289f09badaceb7/docs/entity/player-ally-alert.md#recorded-native-close)
describe the exact token and saved operand. Canonical ally fault branches,
consumed-nonOK, full victim741, unrestricted play and FPS remain open.


Arrow flight checkpoint: [`309f4d86`](https://github.com/frankischilling/minecraft-c/commit/309f4d86ab932747d4f49f9eb346cb4134e68e23).
Windows MSVC Release and Linux Clang 18 Debug with ASan, UBSan and leak detection
each pass fifteen selected flight/SDK/protocol/regression tests in 42.31 and
21.32 seconds. Each host executes six new native modes with 1,170 checks and
21 World C entries, without failures or skips. Source, actual runtime products,
complete captures and applicable input guards pass. Only final documentation
and its global admission record change after native execution.

The [finite original/native observations](Arrow-flight) retain all 126 fields at
seventeen paired snapshots, plus six unpaired original stages. Exactly 1,615 of
1,666 primitive cells match; constructor clock/entropy, Random, representation
and input differences remain visible. No whole-method or FPS claim follows.
The [new-head hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/42657228869)
passes this exact head: Windows 877/877 in 486.90 seconds, GCC 936/936 in
778.15 seconds, Clang 936/936 in 443.02 seconds and formatting of 2,314 files.
Complete retained logs confirm unique passed names and no skipped or unrun
tests. The prior green run below qualifies its own head only.

Saved-encounter reader: [`809b9637`](https://github.com/frankischilling/minecraft-c/commit/809b9637a99a1d7d8fc917060f4ac7b29cef0307).
[Hosted run 42667830526](https://github.com/frankischilling/minecraft-c/actions/runs/42667830526)
passes this head: Windows 877/877 in 557.14 seconds, GCC 936/936 in
792.64 seconds, Clang 936/936 in 796.74 seconds and formatting of 2,314 files.
Complete retained logs confirm unique passed names and no skipped or unrun
tests. The completed flight results above qualify `309f4d86`.

A fresh visible saved-Zombie encounter passes 435 native checks on physical
monitor 2, with genuine focus, health 20 to 15, statistic 2021 plus 5, returned
terrain/HUD, SDK pause/save/title, independent NBT/statistics, screenshots and
checked shutdown. All 384 saved Chunks remain inventoried: the target Zombie
and an additional Creeper in Chunk (4,-9) are retained. Source5890, assets413
and native products stay unchanged.

The preceding native child passes 430 checks, but its controller fails an
incorrect assumption that the save contains only one Zombie: it has the target
in Chunk (0,0) and another Zombie in (6,-9). Matching every paused tag and value
with exact types now requires one target match while retaining all extras.
Normal and optimized Python controls pass. Corrected processing of those old
files is separate from the later fresh whole-scene PASS; the original FAIL
remains retained. This supplies no FPS, unrestricted combat or original
audiovisual qualification.

Preceding repair: [`1a1ce139`](https://github.com/frankischilling/minecraft-c/commit/1a1ce139fd851c8c8404a20b3a504a8c8a1a9453).
[Repair run 42625153592](https://github.com/frankischilling/minecraft-c/actions/runs/42625153592)
passes Windows 867/867 in 673.85 seconds, GCC 926/926 in 603.63 seconds,
Clang 926/926 in 714.28 seconds and formatting of 2,306 files. It updates
stale selected controller/helper/source pins and
retains the omitted failure reports. A coherent five-target Windows MSVC rebuild
passes all twelve affected CTests in 39.56 seconds, with 807 native assertions,
complete captures and unchanged source/literal-input guards.

[Run 42620910071](https://github.com/frankischilling/minecraft-c/actions/runs/42620910071)
for `3ea96305` failed eight nested/activation/kernel preflight checks per platform:
Windows ran 867 tests, GCC and Clang 926 each; formatting passed.
Local Windows passes 56 tests in 222.28 seconds,
then nineteen new/shared checks in 93.86 seconds, covering 73 unique names.
Linux Clang Debug ASan/UBSan passes all 73 together in 142.60 seconds. The 56
query modes pass 3,173 native checks per host, without failures or skips. Both
selected builds pass; this is targeted coverage. The file guard's measured local
mean falls from 4.6294 to 2.5890 seconds with identical maps, without a hosted
duration or gameplay FPS claim.

The preceding [f732094f hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/42587387204)
passed Windows 830, GCC 889, Clang 889 and formatting 2,290 on attempt 1.

Earlier hosted checkpoint: [`4cfe4dc4`](https://github.com/frankischilling/minecraft-c/commit/4cfe4dc4964dc231b0dfac940a93bccb72aa79ba). All four jobs pass [run 42266346440](https://github.com/frankischilling/minecraft-c/actions/runs/42266346440): Windows 729/729 in 338.67 seconds, GCC 787/787 in 673.68 seconds and Clang 787/787 in 673.97 seconds, plus formatting of 2,189 files. Every preceding native test name remains, exactly four are added per host, none is skipped, and all four actual checkout trees equal pushed tree `0758d8c4e10f37a1a39c2bcf79d205a37508aac0`. Earlier failed full, fixture-binding and output-contract attempts retain their own scope.

The [sleeping Player reader](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/player-nbt.md)
adds four public cases: normal/optimized portable packet controls, native
ownership controls and the forty-row parent replay. Two fresh original VMs
each record 29 parent returns and eleven first exceptions. Both native hosts
match all forty rows, 9,909 typed scalars and 58 active source positions, with
7,600 within-call preservation cells. Portable readers pass 93 controls per
Python mode; optional private-sample transport controls pass 349 rejections
and five scope checks without launching a native process.

Two local Windows SDK profiles run on monitor 2. They check saved sleep,
Pause/Save and Quit, reselection, independent awake NBT and retained
Load/Respawn failures. Complete builds pass on Windows and sanitized Linux;
strict GCC syntax passes twelve units and clang-format 18.1.3 checks 2,189
files. The full selection history, stale scene-binding failures and exact
follow-up scope are in the [testing record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#player-sleeping-nbt-continuation).
This is finite component and prepared SDK evidence, with natural night,
original frames, whole restart and server gameplay still unqualified.

Complete public selections now pass Windows 780/780 in 577.15 seconds and sanitized Linux 766/766 in 1101.11 seconds, without skips. Every preceding public name remains and exactly four are added per host. All 5,552 guarded public inputs stay unchanged through both accepted cohorts; all 24 placed Windows game windows are on monitor 2.

The [Player tick parent comparison](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/player-sleep-tick.md)
adds six public cases: normal/optimized portable readers and native transport
controls, native parent replay and client cleanup. Focused Windows and
sanitized Linux cohorts pass 11/11 in 43.73/59.89 seconds, with all 5,522 public
inputs unchanged. Readers reject 362 changed copies per mode and transport
controls reject 2,859. Native replay matches 36 profiles and 1,625 scalars;
client cleanup passes 219 checks without executing a Minecraft frame.
Original parent returns, the 32-row differing App input and unselected native
continuation effects retain their explicit comparison limits.

Complete public selections pass Windows 776/776 in 349.20 seconds and
sanitized Linux 762/762 in 994.85 seconds, without skips. All preceding
names remain, exactly six are added per host, and all 5,523 guarded inputs
stay unchanged. All 24 visible Windows test windows are placed on monitor 2.

Preceding exact source `21effab7` passes
[run 42214978291](https://github.com/frankischilling/minecraft-c/actions/runs/42214978291):
Windows 719/719 in 426.28 seconds, GCC 777/777 in 613.64 seconds and Clang
777/777 in 472.51 seconds, plus formatting of 2,180 files. All four checkout
trees equal that pushed source; all preceding test names remain, with no skips.
This checkpoint precedes the Player tick parent changes.

The [Player sleep/wake qualification](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#player-sleep-and-wake)
adds seven registered cases without removing any preceding name. Complete
Windows and Clang Linux builds pass; Windows public tests pass 770/770 in
356.59 seconds, without skips, with all 24 visible windows on monitor 2.
Linux retains 755/756 public tests in 1,039.77 seconds, with no skips; the sole failure is the unchanged 180.01-second storage guard timeout. All 5,498 frozen public inputs remain unchanged.

Native replay matches all 76 original sleep/wake profiles and 9,784 scalars
on both hosts. Eight World caller controls, Bed occupancy and native HUD/Display
controls also pass. The complete stored-air World modes perform all 361 Chunk
acquisitions and 28,880 samples. Their range callback count may be zero;
positive range coverage is not claimed. Earlier padding, buffered-output,
shader-alpha, notification and footprint fixture failures remain recorded.
Original observations, source completion checks, sanitizer settings and
watchdogs retain their scope. The storage metadata fast path preserves all 1,503 protected inputs and the unchanged 76 guards. Direct Linux runs pass in 133.149 seconds before and 123.046 after; this pair establishes no benchmark percentage. Registered follow-up passes 11/11 Windows cases in 26.08 seconds and the concurrent Linux trio 3/3 in 159.13 seconds, with storage at 133.74 seconds under the unchanged 180-second limit. The failed full run remains separate.

The preceding exact `727d4aa9` source passes
[hosted run 42191771974](https://github.com/frankischilling/minecraft-c/actions/runs/42191771974):
Windows 712/712 in 409.76 seconds, GCC 770/770 in 350.89 seconds and Clang
770/770 in 435.79 seconds, plus formatting of 2,176 files. All four checkout
trees equal pushed tree `345db345cd31fcec04af310cfcecc516490548d8`.
These results do not qualify later source or the loaded-night route.

Hosted [run 42189248809](https://github.com/frankischilling/minecraft-c/actions/runs/42189248809)
at `fd11d600` passes Windows 712/712, Clang 770/770 and formatting. Every
prior native test name remains and thirteen are added in each completed job.
GCC fails before runtime on two fixture sign-conversion warnings; explicit
unsigned byte promotion resolves the reproduced local diagnostics without
changing production, original observations, assertions or strict flags.

The broader Bed public cohort passes Windows 763/763 in 353.88 seconds.
Sanitized Linux retains one unchanged 180-second storage-guard timeout at
748/749 in 955.85 seconds. No registered test is skipped, all prior names
remain and all 5,474 public inputs stay unchanged. A subsequent one-file
catalog change preserves all 1,502 protected entries and all 76 guards;
diagnostic profiles reduce directory enumeration while leaving workdir/alias
validation intact. Registered storage follow-up passes in 10.08 Windows
seconds and 124.95 Linux seconds; the Linux three-case cohort passes 3/3
in 136.85 seconds with unchanged inputs and watchdog. These results have
separate scope from the failed full run in the
[test record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#broader-public-suite-and-storage-source-catalog).

The [Bed placement/daytime qualification](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#bed-placement-and-daytime-interaction)
keeps the initial 12/13 component failures and the corrected World replay:
85 original profiles, 2,569 scalar comparisons and 4,834 native checks pass
on Windows and sanitized Linux. Five fresh headless cases pass in 19.46
seconds. The visible placement opportunity fails focus during loading before
any Bed action; its two Python input-fixture controls pass. All 5,473 public
files remain unchanged across that cohort. Loaded placement, notice and
save/readback receive no credit from the failed opportunity.

Canonical portable packets retain all observations, journals, historical
producer/helper identities and 98 JDK/SDK fingerprints; raw attempt trees
remain private. The [reader CPU cohort](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/performance/reference-readers.md)
uses twelve serial fresh processes and retains every one of 1,167 controls.
Normal-reader CPU medians are 66.95295% lower on Windows and 64.83001% lower
on WSL. Neither native execution, whole-CI time nor FPS follows from those figures.

Hosted [run 42167936398](https://github.com/frankischilling/minecraft-c/actions/runs/42167936398)
qualifies source `0f706d1`: Windows 699/699 in 385.35 seconds, GCC 757/757
in 565.98 seconds and Clang 757/757 in 305.51 seconds; formatting checks
2,162 files. Every preceding test name remains, with twelve Windows and
thirteen Linux additions, and no registered skip. All four merge-checkout
trees equal source tree `2c5ba121`. These results precede the new Item355,
Bed activation and sleep-prefix work.

The [saved-Bed qualification](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#saved-bed-respawn-geometry-and-hud-messages)
records native/original coordinate, exit, geometry and chat comparisons on
Windows and sanitized Linux. Valid/missing Windows scenes pass 1,013/977
checks in 14.86/11.00 seconds on monitor 2, including direct source save,
independent NBT readback and cleanup. Two original VMs accept copies of earlier
C-written Player files; this does not establish a complete World restart.
The initial chat-setup and empty-list assertion failures remain retained.

The frozen full suites retain Windows 769/770 in 449.91 seconds and sanitized
Linux 746/748 in 753.05 seconds, with all 5,412 files unchanged and no skipped
registered test. An old Bed-render frontier assertion is corrected to check
real geometry. The storage fixture reuses its normalization table within
each Chunk, preserving all assertions and the 180-second watchdog. Both
follow-up cases pass on each host; the failed full runs remain retained.
Eight fixed-work processes show identical outputs and a 98.519% lower
fixture-construction median. This establishes no gameplay FPS improvement.

At `148379ff`, the exact local selection passes 14/14 Linux cases and
15/16 Windows cases. The failed valid-Bed receipt completes replacement
with health 20, while Pause is open and Remote Desktop owns foreground
focus. Hosted run `42166741097` exposes a separate MSVC Debug local-view
warning. Explicit native-local initialization preserves the source call
order and strict diagnostics. The failed build and focus opportunity
remain recorded in the test guide.

At preceding checkpoint `b379e08f`, hosted
[run 42153149676](https://github.com/frankischilling/minecraft-c/actions/runs/42153149676)
passes Windows 687/687 and both Linux compilers 744/744. All four checkout trees
match the pushed tree, all prior test names remain, five are added per native
job, and none is skipped. These public cases keep separate scope from local
SDK foreground failures and the later saved-Bed source.

The [death/respawn guide](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/death-respawn.md)
records new Java-free death/scatter and World controls, a 72-row original
death-screen component packet and bounded Windows loaded integration. The
first loaded opportunity passes 1,049 checks in 14.83 seconds on monitor 2:
two real Respawn clicks and one partial-publication cleanup. Captures show the
death screen and healthy returned World. That scene covers World spawn;
Nether routes, Linux loaded play, original pixels/audio, general focus
reliability and FPS remain unqualified.
The strengthened opportunity passes 943 checks in 21.11 seconds, adding a
borrowed-display retirement assertion. Focused checks pass 14/14 on Windows
and 13/13 on sanitized Linux. The separate full runs retain Windows 750/755 and
Linux 731/735: older removal assertions and inherited-fixture guards fail.
The test guide records their corrections and subsequent reruns; these failures
remain separate from the preceding historical focus/draw failures.
Corrected selections pass 16/16 on sanitized Linux and 17/18 on Windows,
including a fresh 1,911-check Lever scene. The remaining respawn assertion gets
a three-opportunity diagnostic cohort: pass/fail/pass. Its failed receipt has
a healthy new Player and completed replacement, but Pause is open and Remote
Desktop owns foreground focus. The whole cohort remains failed.

Player damage has a Java-free 28-call original replay and separate armor,
burning-timer and fall-landing controls. The [test scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#player-damage-armor-and-landing)
keeps component comparisons, authored landing checks and the preceding Windows
reload-cycle run separate. The reload window ran on monitor 2; no fresh manual
pixel or FPS qualification is claimed.

Hosted [run 42135866656](https://github.com/frankischilling/minecraft-c/actions/runs/42135866656)
passes exact source checkpoint `359e663a`: Windows 682/682, GCC 739/739,
Clang 739/739 and formatting at 2,126 files. Every preceding test remains,
four Player/armor tests are added per native job, and none is skipped. The
interrupted local full suites remain incomplete, with separate foreground and
Zombie draw failures. Two later unchanged Zombie opportunities fail at row
selection and pass; the original draw cause remains unresolved.

## Grass and Leaves query diagnostics

The [qualification and reproduction guide](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/performance/random-block-ticks.md)
retains two separate CPU cohorts of 168 measured samples each. Complete planes,
persistent scratch, ordered queues, callbacks, Random state and native owners
match across the real detailed/failure bodies. A narrow untouched cave seed
word remains recorded independently. Three caller failure controls retain exact
nested diagnostics and provider GET counts; the existing eighteen leaf profiles
remain unchanged.

Full Windows and Linux builds pass. Each host passes 16 focused tests with
3,215 unchanged guards; Linux uses Clang Debug with ASan/UBSan and leak checks.
The six-process native frame cohort remains unqualified after two baseline
focus failures. All attempts and rejected harness builds remain retained,
without an FPS improvement claim or new original-game coverage.

## EW render getter diagnostics

The [CPU receipt and reproduction guide](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/performance/chunk-rendering.md)
retain eight processes and all 336 samples over six typed getters. One compiled
workload supplies identical actual calls. Native replay preserves 950 original
rows and passes 8,470 checks; a deliberate success-contract mutation is rejected.
Windows passes 22 focused tests with 5,058 unchanged inputs. Linux Clang Debug
passes 20 with ASan/UBSan, leak detection, Xvfb/software GL and 4,001 unchanged
inputs. These checks cover actual compilation, flat/AO faces, Fluid, Lever
geometry, Redstone and both benchmark adapters.

The separate six-process uninstrumented frame cohort remains failed. Two
baseline processes lose foreground validity, end paused and advance fewer
World-time steps than coordinator returns. All three optimized processes pass,
but no aggregate or passing-subset FPS gain is qualified. Every attempt stays
retained, including the earlier failed three-process baseline. General native
focus reliability and sustained FPS remain unqualified.

## Saved Lever circuit and Redstone particles

The [saved scene](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/reference/client/lever_placement/README.md) passes
one post-fix Windows opportunity: 1,945 checks, 19 evidence-corruption controls,
four ordinary SDL taps, Dust power 0/15/0/15 and powered save/reselection.
All 2,143 guarded source/product inputs and 413 assets stay unchanged. Six
actual terrain batches match active words from a new 160-row original scene
packet; the full CPU replay also checks inactive words. Outlines and selected
cell operands are checked independently. Natural Redstone particles occur
during returned World/HUD frames.

The prior actual missing-allocation failure remains retained. The implementation
adds genuine IM constructors, tick and XW draw. Two original VMs agree on 30
component rows; native replay matches all 30, audits 38 independent constructors
and rejects 53 corruptions. A deterministic WorldAccess regression and separate
CPU draw/admission controls pass. The documented unbegun-NW and NULL-display
fixture corrections preserve their failed runs and original comparison rows.
Windows MSVC Release passes all 20 focused tests in 11.29 CTest seconds.
Linux Clang 18 Debug builds the client and passes 20 focused ASan/UBSan tests
in 39.17 CTest seconds, with all 4,954 guarded non-document inputs unchanged.
The wider display-enabled Windows public run remains failed at 701/704 in
481.62 seconds. Cow and Ladder failures record `msrdc.exe` holding foreground
focus. A returned-frame light-control pause assertion also fails; focus/timing
is a hypothesis for that case, and its isolated counterpart passes in the same
run. No reroll or source repair replaces the failed evidence. General circuits,
Linux loaded play, focus reliability, original pixels/audio and FPS remain
outside this finite qualification.

The first `7b84fae3` hosted run passes both 733-test Linux jobs; Windows passes
675/676. MSVC Debug exposes a scene fixture that omitted Java's zeroed allocation
prestate before constructor stores. Two local debug-stack runs reproduce the
failure. Zeroing the fixture restores all 160 literal rows, with runtime and
original observations unchanged. Earlier SDK receipts retain their captured
source scope.

## Lever behavior and geometry

The [Lever component checks](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/world/lever.md) pass on Windows MSVC Release and Linux Clang 18 Debug with ASan/UBSan. Native replay checks 209 complete original effect records and two floor choices against its own Random stream. The original packet retains 244 calls per VM; its 33 left-click wrapper rows stay outside that replay. Separate actual mining-start tests exercise left-click toggles and a retained failed activation. Rendering matches 32 original flat-shading rows and all 576 words per row.

At `eb94d63b`, the full enabled Windows suite passes 652/652 in 238.64 seconds. The earlier 650/652 run remains failed; two negative Rail/Detector fixtures used a formerly unimplemented Lever child. They now use Button 77 without changing the failure-order assertions. Linux builds the graphical client and passes seven focused tests in 5.85 seconds, preserving 4,895 non-document inputs. GCC 13.3 syntax-checks 12 selected units. Loaded gameplay, persistence, original pixels/audio, arbitrary circuits, server lifecycle and FPS remain separate work.

Hosted formatting then exposes the local 18.1.8 versus CI 18.1.3 mismatch. The follow-up restores five initializer macro layouts and requires clang-format 18.1.3 before editing. Earlier format results keep their own version scope; gameplay logic and initializer data are unchanged.

## Redstone Torch lifecycle

The [client 75/76 replay](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/world/redstone-torch.md) matches 203 original case records on Windows MSVC Release and Linux Clang Debug ASan/UBSan. Eight fresh original VMs retain two complete repeats. Twenty-one packet controls pass; separate native controller controls audit the actual four processes. List lifetime and allocation controls pass 1,946 checks per host. The metadata texture packet separately covers 160 calls per original VM, 160 native calls and 54 native detail checks.

One Windows SDK opportunity observes lit76 and its actual future deadline, then natural off75, continued World/HUD/held frames and normal save/reselection. It passes 1,193 checks and independent NBT readback with all 3,784 conservative frozen inputs unchanged. The saved pressed Plate is a declared transient input. Four unpublished Item constructions retain an explicit unobserved Entity frontier; full entropy qualification remains false. General circuits, original GUI/pixels/audio and FPS remain separate.

The separately built public SDK fixture also passes its first opportunity: 1,232 checks, save at time 14, distinct-owner reselection at time 15 and all 3,792 frozen inputs unchanged. Its C and scene ledger match the first fixture exactly. Eleven final focused CTests pass in 19.22 Windows and 88.35 Linux seconds. The full Windows build passes.

## Redstone Item use and SDK placement

The [54-call replay](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/item/redstone-use.md) passes on MSVC Release and Clang Debug ASan/UBSan. Four fresh original VMs preserve separate use/support cohorts. Sixteen packet tests and 106 comparator controls reject corrupted outcomes, frames, entropy, queue/Set history and native protocol. All 17 focused CTests pass in 24.76 Windows and 30.40 Linux seconds.

One Windows SDK placement/save/reselection scene passes 3,051 checks in 8.41 seconds and 27 post-capture corruption controls. Actual terrain bytes, held count, used331 and independent Region/Player NBT agree. Placement compile operands are paired; reload initial compile is explicitly unpaired. This establishes neither a loaded original scene nor general focus reliability or FPS.

## Redstone World rendering

The five original cohorts contain 100 direct renderer calls. Their packet has 26 integrity and semantic tests. Windows MSVC Release and Linux Clang Debug ASan/UBSan each pass seven focused CTests and nine neighboring renderer regressions. Replay matches 310 literal records and the separate original owner receipt; the native dispatcher join has 70 assertions.

The signed input has twelve request slots and ten actual Chunk owners. Original packed keys alias the final two requests to loaded base Chunks. Native preparation and unique retirement preserve those aliases. A separate internal stress uses different Block/code Registries and establishes no ordinary Java cross-loader behavior.

[Redstone World rendering](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/redstone-world.md) records the commands, exact source scope and retained failures. No loaded rendering or FPS gain is claimed.

## Native product retention

Visible World controllers preserve the selected executable, adjacent native
libraries and available SDL candidates before launch. Eighteen filesystem and
controller tests pass on Windows and Linux, including preservation of native
failures when the final save snapshot also fails.

The first two-mode validation passes Torch placement and fails during support
mining. Its preserved executable contains the existing corrected SDL focus
body. Windows reports Canvas focus while SDL reports no keyboard owner; the
cause remains open. Finite green controls do not qualify general reliability.

[Capture contract and remaining focus work](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing/native-product-capture.md)

## Ordinary Torch placement and removal

Two fresh original VMs agree on 193 Torch effect records and nine exceptions.
Windows MSVC Release and Linux Clang Debug ASan/UBSan match every record and
independently audit each process's own 34 drops, without reseeding streams.
Packet and comparator tests reject 75 and 49 corruptions. Ten focused tests
pass in 17.66 Windows and 27.77 Linux CTest seconds.

The final Windows SDK placement and support-removal profiles pass 3,242 and
5,724 checks in 6.66 and 7.87 seconds. Each preserves 1,999 inputs and 413
assets, checks exact native Torch geometry and normally propagated light,
then independently decodes Region/Player NBT after save/reselection. All
thirteen files retain their bytes except the actual eight-byte session token.

[Detailed scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/world/torch-placement.md)
records the 441-Chunk prelaunch correction, three earlier lighting failures
and two native focus refusals. Neither runtime lighting nor focus handling
changed. No original-pixel, general focus-reliability, Linux loaded-play or
FPS result is claimed.

## Plant placement and save cycles

Two ordinary original VMs repeat all 864 plant predicate calls. Windows MSVC
Release and Linux Clang Debug ASan/UBSan match the complete 873-line transcript,
with 61 packet and 34 comparator corruption controls. Ten focused tests pass
in 16.50 Windows and 28.03 Linux CTest seconds.

Two Windows SDK placement/save/reload profiles pass 1,617 Sapling checks and
1,627 Flower checks, each in 8.00 seconds. Each preserves 1,992 inputs and 413
assets, checks exact native crossed-plant geometry, and independently decodes
the saved Block, metadata and Player Inventory. All thirteen files preserve
their bytes through reselection except the actual eight-byte session token.

[Detailed scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/world/plant-placement.md)
retains the pre-change native refusal, preparation and path-comparison
failures. No runtime change was made for the fixture corrections. Original
pixels/audio, Linux loaded play and FPS remain outside these finite checks.

## Item appearance and foliage GUI

Windows MSVC Release and Linux Clang Debug ASan/UBSan match all 4,307 selected
original lines: 202 Item class rows, 4,040 appearance profiles, 64 live-texture
profiles and completion. The original packet has 49 corruption controls and
the native comparator has 35. Native Inventory Block controls pass 19,999
checks per host; six parent-renderer regressions also pass on each host.

Sixteen genuine native GUI calls pass 350 checks per host. Windows takes 5.67
CTest seconds; Linux software GL takes 12.64 seconds for its outer cohort,
with leak detection and halt-on-error. Actual cleanup takes four calls/three
BUSY returns on Windows and 26 calls/25 BUSY returns on Linux. Both preserve
their captured inputs and all 413 assets. Linux isolates the actual account
game-directory path and preserves the host directory's contents and identity.

[Detailed scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/item/appearance.md)
retains the first Windows transport failure and pre-change UBSan overflow.
Native imported-texture checks establish no original-pixel, loaded-play or
FPS result. Historical Workbench joins and failed frame/focus cohorts remain
separate.

## Placement metadata comparison

Two fresh unchanged original VMs agree on all 4,040 metadata calls across
202 Items and 38 runtime classes. Windows MSVC Release and Linux Clang Debug
ASan/UBSan match the full scalar/class transcript. Both hosts pass eight
focused tests; Linux completes in 7.52 CTest seconds with leak detection and
halt-on-error. Real Item-use controls pass 861 checks on each host, including
five Wool/Log/Leaves placement prefixes and normal false-setter branches.

The historical Workbench receipt is sealed and has 74 public controls.
Its explicit `--current-sources` comparison still rejects source drift;
later unrelated edits grant no new SDK qualification and need no replacement
capture to keep the old evidence valid. No new FPS measurement is claimed.

## EW metadata CPU and frame scopes

The [metadata guide](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/chunk_cache_metadata.md)
records the optional public/failure targets and coordinator. One compiled
workload serves both accessors. Retained Windows qualification includes 950
unchanged original-reference rows, 3,541 native checks, 26 CPU control rows and
56 samples. Median cost per 65,536 reads falls from 9.06405 to 1.08805 ms;
the 87.995984% reduction applies to this getter workload, not scene FPS.

The separate [EW frame cohort](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/chunk_cache_metadata_frames_windows.json)
retains eight attempts: five pass admission and three lose foreground validity
and end paused. Source/product/asset guards pass, but the cohort remains FAIL.
No retry, aggregate or passing-subset gain estimate is claimed. Current public
suite outcomes are recorded below; the CPU timing scope is unchanged.

## Captured EW Workbench native completion

Four Windows SDK profiles pass 7,446 checks in 29.83 CTest seconds. In
Clean / Container / Player / World order, counts are 1,679 / 1,677 / 2,064 /
2,026 and CTest times are 7.57 / 7.31 / 7.33 / 7.59 seconds. All 1,979 inputs
(1,450 runtime, 527 harness and two binaries) and 413 assets remain unchanged.
The guard records zero last-input timestamp changes and the passive monitor
records one; neither observation identifies a human or establishes no input.

The fixture drives the documented BUSY-only bootstrap join with the normal
35,000-attempt bound, 1 ms delay and same retained nonnull owner. Controlled
menu/ownership refusals remain one-shot, and window/disk checks stay intact.
All four joins actually take one call with zero BUSY returns. Three separate
clean regressions pass 1,677 / 1,797 / 1,619 checks, also with one-call joins.
The earlier startup-resource-cleanup BUSY failure remains preserved; its exact
child is unresolved, and a natural BUSY-to-OK transition remains unobserved.
These results retain their native completion scope alongside the full suites.

## EW checkpoint public suites

Windows finishes 684/685 CTests in 247.42 seconds (255.9969 seconds outer).
Only `client.world_selection_animals` fails: its Pig profile records Source
focus 0, paused 1 and display-active 0 at 77 frames/35 ticks, with
`msrdc.exe` / `TscShellContainerClass` in the foreground. This is distinct from
the historical frustum failure. Three passive input-timestamp changes establish
neither a human nor the cause. No current full Windows pass is claimed.

Linux Clang 18 Debug passes 674/674 in 147.72 CTest seconds (268.4867 seconds
outer), using ASan/UBSan with leak detection, halt-on-error and stack traces,
under Xvfb/software GL. Both cohorts preserve 4,767 source inputs, 638 products
and 413 assets, with no drift or observer errors.

Both metadata CPU executables pass 6,342 fresh controls each on each host,
with zero timing samples. ChunkCache and Fluid pass, along with the 43-method
frame, 18-method static-CPU and 71-method native-packet audits on both hosts.
The earlier qualified MSVC getter timing remains separate from these semantic
controls, all historical full suites and the two failed frame cohorts.

## Ordinary frame admission

The [earlier frame receipt](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/client_frame_work_qualification_windows.json)
retains all eight attempts from four alternating rounds. Seven pass individual
admission. Round 1 current fails focus/native-foreground checks and ends paused,
with 191 World coordinator returns, 189 World-time steps and 189 calls each
to random-Chunk and random-display work.
Source, product and asset guards pass; the cohort remains FAIL. No aggregate
FPS or passing-subset gain estimate is claimed; there is no retry.

Each interval needs at least ten seconds, complete focused frames, finite
identical endpoint pose, and complete matching graphics identity. Outside the
timed window, the observer reads completed counters and live World time.
The parser requires coherent raw/checkpoint baselines and actual unpaused
simulation advancement. Individual zero-tick frames remain included, and
natural work totals may differ between processes. Every declared profile must
qualify and match save/assets/context/GPU/entry pose before cohort admission.
Legacy frame-only captures lack these independent checkpoints and keep their
original historical scope. Audit the new receipt with
`python -B tests/tools/benchmarks/test_client_frame_work_qualification.py`.
The [frame contract](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/client_frames.md)
records the endpoint and graphics-identity limits.

## Registry, cache and save progress

The current Windows Release rebuild completes 811 commands in 74.333 seconds.
Seven focused Registry/cache/source-saving tests pass in 1.42 seconds. The
registered-target Windows build then passes in 25.61 seconds. Public stage
passes in 0.55 seconds, its nine parser methods in 1.37 seconds and the CPU
auditor's eight tests in 2.95 seconds. Linux Clang 18 Debug ASan/UBSan builds
in 26.656 seconds and passes nine focused tests in 2.04 seconds, including
all six public stage cases, with leak detection and halt-on-error enabled.
An initial strict Clang test-literal failure remains retained; grouping the
literal preserves its intended bytes. The preceding repaired Linux build takes
118.257 seconds. These build times are not a controlled speed comparison.

The five-test Windows client cohort passes in 55.51 CTest/55.626 outer seconds:
World selection takes 35.45 seconds; farming passes 2,289 checks in 6.03 seconds,
Food 1,847 in 7.03, Dye 2,857 in 6.76 and Create World unit controls 207 in 0.20.
The last is not fresh World-creation SDK coverage. All 1,978 selected sources,
635 products and 413 assets stay unchanged. The 31-sample guard has zero changes;
the during-run monitor has one, so strict quiet and input-cause qualification
are not established.

A separate actual `client.create_world_loop` SDK run passes 2,616 checks in
26.50 CTest/26.639 outer seconds. Typed name/seed777, normal-loader HUD return,
initial-save=1, ordinary Save and Quit, independent disk/Player readback and
reselection through two distinct epochs pass; reload has initial-save=0.
The same source/product/asset counts stay unchanged, with zero guard and monitor
changes. The local option adds this test without changing runtime or Settings.
The first frozen full suites remain FAIL: Windows 683/684 in 291.08 CTest /
295.948 outer seconds, Linux 672/673 in 156.78 / 210.689 seconds. Their sole
failure is the previous Workbench packet's exact old runtime-source set.
Both retain all 4,754 sources, 635 products and 413 assets unchanged. Windows
products are 546 executables/88 libraries/one DLL; Linux has 547 ELFs/88 archives.
The Windows monitor records one change in 1,147 samples, without strict quiet
or cause qualification. All Windows native graphical/reload/creature tests pass.

A fresh four-profile Workbench successor passes 7,574 checks in 30.28 CTest /
41.386 outer seconds. Clean/Container/Player/World have 1,722/1,741/2,045/2,066
checks and 7.55/7.56/7.45/7.70 seconds. Its 1,450 runtime files, 526 harness files,
two binaries and 413 assets remain unchanged. Guard changes are zero and monitor
changes one; all 57 controls and current/private/history/log audits pass. The
prior Dye packet, validators, captures, binaries and failures remain immutable;
no old receipt is rebound. This fresh terminal-flow capture does not replace
full-suite results or establish an FPS, full-save or growth comparison.

Default cache controls are added after the frozen suites: all 780 pass on both
hosts, in 0.15 native/0.21 total Windows seconds and 2.16/2.18 Linux seconds.
GCC 13.3 syntax-checks 19 units under the actual C17/FP/sanitizer options, without
full GCC runtime credit. clang-format 18 passes all 2,050 files. Source-binding
preflight now calls the packet's unchanged strict audit before a long suite;
it refreshes no native receipt and supplies no bypass.

The final Linux full suite passes 674/674 in 151.85 CTest/205.075398 outer
seconds. Windows remains FAIL at 684/685 in 269.09/274.0573 seconds. Both preserve
all 4,754 sources, 636 products and 413 assets, and the Workbench packet passes.
Windows fails only the animal scenario's Pig draw-prefix gate: eight frames,
delayed=1, undrawn=7, entityframes=0, bt=0, paused=0 and screen=NULL. Returned-frame
guards succeed, but Pig frustum selection is false before presence/model calls.
The cause remains unresolved, without Timer/focus/input/FPS attribution or a
waiver/repeat. Its monitor records one timestamp change. The earlier native
animal pass, first packet-binding failures and older focus failures retain
separate scope.

Hosted exact-revision checks remain pending. The
[current change](https://github.com/frankischilling/minecraft-c/pull/52) tracks
their later result; it does not replace the native Windows failure. Earlier
hosted and broad results keep their old scope.

The [frozen Windows CPU receipt](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/static_cpu_windows.json)
keeps four alternating rounds/eight fresh processes for the Block public getter:
168.526 to 28.962 ns/get, 82.814% lower median cost, with 1,011 controls per
process. The selected cache validator reduces mixed-key medians by 96.625%,
97.323% and 93.703% for 513/1,024/4,096 entries. Deliberate one-bucket keys are
7.552%, 3.343% and 2.592% slower. All 780 controls per process pass. QPC is
primary; coarse raw CPU values, rejected candidates and unfavorable rows remain
retained. These are CPU workloads, not FPS or original-method comparisons.

The receipt keeps all 32 processes and 440 timed samples in their distinct
cohorts; its auditor and eight corruption-test methods pass. Separate Windows
public smoke checks pass 1,032 Block and 780 cache controls without timing or
comparison credit. Additional untimed checks and the new Block POSIX clock
path do not inherit historical binary or Linux timing qualification.

Six frozen Source save-stage profiles pass 378 native checks. The first full
save's 63-check capture remains the same process: its original parser failure
is preserved, while a pure retained audit requires exact Compound10 empty
lists before writing and Byte1 empty lists afterwards. All nine other checked
Chunk fields and unwritten record bytes remain exact. Five subsequent profiles
pass both progress failures, NULL override, nested restoration and permanent raw export.
The public projection has separate current Windows/Linux passes above. The
[saving contract](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/world/saving.md#source-progress-ownership)
records the shared Source/public/options behavior and lifetime limits.

The retained private Linux Food phase capture has 33.716 seconds in population
and 1,235,464 generic GETs after a definite historical observer export. Maximum
cache count is 382, excluding the larger-map path from that stall. The Source
progress escape is separate. Eligibility-only fixture reads now use the current
provider's scalar count; captured-provider rebinding and malformed-cache tests
retain their declared limits. No Source work, input, frame, clock or gameplay
assertion is repaired. Linux Food interaction, current scene FPS and full
parity remain unqualified. See [phase scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/performance/world-queries.md#retained-linux-phase-diagnosis).

## Dye checkpoint

Hosted [run 41794361719](https://github.com/frankischilling/minecraft-c/actions/runs/41794361719)
passes all four jobs for `44483ff9`: formatting checks 2,043 files, Windows
passes 630 tests in 257.93 seconds, GCC passes 687 in 517.30 seconds and Clang
passes 687 in 381.09 seconds. Every actual checkout is merge `3f6e98de`, whose
Git tree equals the pushed head's tree. These asset-independent checks have a
separate scope from the local Windows scene failures retained below.

The [bone meal comparison](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/item/dye-use.md)
replays a separately captured 39-wrapper original cohort on Windows and
sanitized Linux. Thirty-six complete selected outcomes match; three callback
effect prefixes retain distinct native LIMIT and original IllegalStateException
causes. Both actual Random owners, live GM.b aliasing, count/callback order,
all five Chunk-array diffs, final Block/metadata maps and used statistics stay
checked. Twenty-three comparator corruption controls and ten malformed-output
fixtures pass. Windows and sanitized Linux separately match 33 original Dye
icon profiles; the four focused Windows icon/render tests also pass.

The Windows `client.dye_loop` scene passes 3,136 checks in 7.96 seconds with
1,994 selected inputs/products and 413 assets unchanged. One ordinary input
matures Crop stage 0 to 7, changes the same Dye Stack from count 2 to 1 and
increments its real used statistic once. HUD/held icon 191, health 5, section
replacement and save/title/reselection pass. All 48 position/UV records at both
stages match executed-original Crops geometry; colors use a separate
source-lighting check. Independent Region/NBT decoding confirms Crop stage 7,
health 5 and slot 0 Dye 351/count 1/damage 15. This is not an original-pixel
comparison. Enable `MC_ENABLE_CLIENT_DYE_TESTS=ON` with display tests and
imported resources, build `mc_test_dye_loop`, then select `^client.dye_loop$`.

The first SDK process reaches its completed input receipt, then fails a compound
post-use assertion; the exact failed term remains unresolved. The first native
replay parser also rejects the existing bootstrap prelude before its exact
two-line contract is corrected. An initial cold-owner fixture wrongly expects
the Java-new facade to produce a cold RAW Item; the corrected test uses
Registry-owned RAW metadata. The original GM-first initializer failure and its
declared LF/path diagnostic projection retain their raw evidence. No passing
retry erases these failures or establishes the first SDK failure's cause.

Four fresh Workbench shutdown processes pass 8,259 checks in 61.63 seconds,
preserving 1,449 runtime files, 526 harness files, two binaries and 413 assets:
1,977 selected inputs. All 57 public controls and private/history/cohort-log
audits pass. The first guard refuses launch and remains NOT_RUN. The passing
guard records no timestamp changes; its passive cohort monitor records one,
which identifies neither a human nor a cause. The previous 8,499-check,
63.31-second Food/Registry receipt remains historical. This Workbench scenario
does not invoke Dye growth or measure frame rate.

The final Linux build completes, and its Clang 18 Debug ASan/UBSan public
suite passes 670/670 tests in 164.89 seconds under Xvfb/software GL, including
the 33-profile icon replay. The enclosing helper takes 221.574 seconds.
GCC 13 passes syntax-only checks for seven units; this supplies no full GCC
build or runtime credit.

Windows passes 679/681 public tests in 350.24 seconds, with chicken/Wolf focus
failures. A separately retained quiet repeat passes 679/681 in 317.34 seconds:
Wolf passes, Cow fails initial loaded focus, and the reload decoder rejects a
metadata-only rotation. Neither is a full Windows pass. All four Dye
packet/native tests pass in both Windows cohorts and Linux. Each bracket
preserves 4,742 source files, 544 products and 413 assets; Windows products
are 543 executables plus one DLL, and Linux products are ELFs.

The quiet guard has 31 samples and zero timestamp changes; its passive cohort
monitor records nine, identifying neither a human nor a cause. All 17 public
visible foreground tests share `mc_desktop_focus`; no overlap gap was found.
The reload native process completes ten epochs and 5,931 checks, and all ten
individual save-stage decoders pass. Only `after-3` to `before-4` changes
`alpha/level.dat` LastPlayed and rotates its prior bytes to `level.dat_old`;
Time 23, Player data and region bytes are unchanged. That interval includes
a completed loaded frame. Pause pass-0 saving is consistent with the bytes,
but the exact writer remains unresolved. No test waiver, automatic retry or
production repair follows. [Detailed test scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#bone-meal-block-use-dye-icons-and-loaded-crop)
retains the failures. Broader single-player completion, loaded Grass/tree
growth, Sheep coloring, original pixels/audio and FPS remain open.

## Earlier build and qualification scopes

Linux hosted builds compress final ELF debug sections with
`CMAKE_EXE_LINKER_FLAGS=-Wl,--compress-debug-sections=zlib`. Source-line
diagnostics, sanitizer instrumentation and the full test inventory remain
enabled. The change addresses a GCC runner disk-exhaustion failure during
linking. The parallel unused-SDK cleanup now also removes .NET to reserve
capacity. Local compression and sanitizer checks are separate from hosted
qualification. See [build details](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/building.md).

The Food/Registry frozen public cohort passes 677/677 Windows tests and
666/666 Linux sanitizer tests, with source/product guards unchanged. The
separate Windows Food scene passes actual clicks, HUD/held drawing and
save/reselection; Linux loaded input retains its own pre-input diagnosis.
See [current test scopes](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#food-use-and-registry-random-ticks).

The preceding farming Linux sanitizer cohort passes 663/663 tests. Windows passes
671/674; three saved Water/Lava/Ladder camera or picking checks remain failed.
The [test record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#hoe-and-seeds-use)
keeps their source/product guards and refused passive input retries. Linux CI
now overlaps Android cleanup with configuration and waits for both before build;
the orchestration controls establish no whole-job speedup.

The [Hoe/Seeds packet](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/reference/item/farming_use/README.md)
has 118 original calls from two ordinary VMs and a read-only JDI target with
identical stdout. Windows and sanitized Linux compare 57 Stack-wrapper effect
rows: 54 complete selected outcomes and three native callback-refusal prefixes
whose exception classes remain unqualified. All 24 packet corruption controls
and nine negative comparator controls pass. Separate actual-owner controls pass
519 checks, including 32 farming calls and a sealed-inventory refusal control. The 61 direct original Item calls remain
outside native replay.

The saved Windows farming scenario passes 2,343 checks in 6.84 seconds. Actual
clicks till Dirt and plant Seeds; the hotbar key, used statistics, two replaced
section definitions and all 48 original stage-zero position/UV words are checked.
Ordinary Save and Quit and reselection preserve Farmland, Crops and both Inventory
slots under independent Region/Player decoding. It retains 1,984 inputs and 413
resources unchanged. Broader farming, original pixels/audio, Linux loaded play
and FPS remain unqualified. See the
[farming contract](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/item/farming-use.md).

The final native Player-retain classifier preserves BUSY for a sealed terminal
Inventory. Its genuine lifecycle regression passes with the existing controls.
The rebuilt loaded farming scenario separately passes 2,640 checks in 9.76
seconds. Four fresh Workbench shutdown profiles pass 8,515 checks in 66.08
seconds; all 57 packet controls and capture/history/log audits pass. Each capture
retains 1,967 selected inputs and 413 resources unchanged. Earlier source/product
snapshots retain their own qualification scope.

## Crops checkpoint

Crops rendering matches 44 original calls, 88 native input/observation rows and
15,744 appended words. Three original VMs agree; all 20 packet corruption
controls pass. Four metadata stages extend the real section fixture to sixteen
profiles. A saved Windows Farmland/Crops scene passes 2,624 checks in 9.39 seconds,
including all 48 original position/UV records, picking/outline, mesh reuse,
light-driven recompile and cleanup. See
[Crops evidence](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/crops-world.md).

The optional [raw Chunk benchmark](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/world_random_tick.md)
retains all 504 timed samples across initial and independent confirmation
cohorts. Confirmation medians fall 14.92% for air and 9.60% for stone, with all
361 Chunks and 28,880 samples active. Complete error/cursor/owner/Random controls
and all 76 frozen-original/public outputs match. These bounded CPU results do
not establish an FPS improvement.

The current runtime's four Windows Workbench shutdown profiles pass 8,115 checks
in 60.86 seconds. Each capture retains 1,448 runtime files, 514 harness files,
two binaries and 413 resources unchanged. The earlier failed cohort and refused
input guard remain retained; the complete passing cohort follows a coordinated
idle interval without source or assertion changes. General focus stability
remains unqualified.

All 57 Workbench packet controls and public/private/history/cohort-log audits
pass. clang-format 18 checks 2,033 C/header/handwritten-fragment files. GCC 13.3
compiles all eleven changed/new C units across six actual configured Ninja option
sets with unchanged warning, C17, floating-point and sanitizer flags. This is a
compiler-substitution replay of the Clang configuration, not a complete GCC build.

The full Linux Clang 18 Debug ASan/UBSan public suite passes 661/661 tests in
181.82 seconds under Xvfb/software OpenGL. Windows MSVC Release passes 669/672
in 352.94 seconds. Creatures record Remote Desktop foreground; Zombie fails its
initial display-active gate; Water reports missing SDL keyboard focus despite
native Canvas focus. All 4,631 source inputs, including 1,448 runtime files,
match across hosts and remain unchanged. Windows preserves 537 executables and
413 resources; Linux preserves 538 executables. The Crops scene passes within
the Windows cohort. The three failures remain unresolved, and current bindings
cover 11,227 entries across 4,630 paths. See the
[test scopes](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md).

## Ladder checkpoint

Ladder rendering matches 35 original calls, 70 selected native rows and 960
appended words. Three original VMs agree; all sixteen packet corruption
controls pass. Four orientations compile through real sections, and a saved
Windows mounted Ladder scene passes 1,454 checks in 8.35 seconds with actual
Player camera, picking, mesh reuse, light-notification recompile and cleanup.
See [Ladder evidence](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/ladder-world.md).

The optional [ChunkCache benchmark](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/chunk_cache.md)
retains an initial 42 samples and an independent 84-sample confirmation. Both
published targets pass untimed controls. The internal accessor preserves values,
failure details and ownership while leaving success diagnostics untouched;
the public accessor still supplies its full success record. Its CPU timings
do not establish scene FPS. Original pixels and unrestricted play remain open.

The C17 Ladder fixture successor's four Windows Workbench shutdown profiles pass
8,340 checks in 60.01 seconds. All 57 packet controls and public/private,
cohort-log and historical-failure audits pass. Each capture retains 1,960
selected inputs and 413 imported resources unchanged. Formatting passes all
2,029 C/header/handwritten-fragment files with clang-format 18. Full suite
results and their exact scopes are kept in the
[testing record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md).

The full Linux Clang 18 ASan/UBSan public suite passes 658/658 tests in 162.30
seconds. Windows MSVC Release passes 658/668 in 270.92 seconds, with ten
graphical foreground/focus or saved-camera/picking failures retained. An idle
guard refuses a later Ladder recheck before launch. Both broad cohorts preserve
4,607 sources; Windows preserves 535 executables and 413 resources, Linux 536
executables. All 1,446 runtime files match across hosts. The earlier isolated
Ladder and fresh Workbench passes retain their own scope; no full Windows or
general FPS pass is claimed.

GCC's strict C17 build caught a nested-array qualifier conversion in the new
test helper. The parameter fix retains every assertion and all runtime bytes.
The same configured GCC command now passes, as do Windows and sanitized Linux
replays. The earlier 62.43-second Workbench receipt remains separate evidence.
CI also omits the recursive Android size probe; cleanup and both capacity
reports remain. Prior traversal-output intervals and their limits are recorded
in the [testing notes](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#hosted-runner-storage).

## Fluid checkpoint

Fluid World rendering now has 104 original CPU calls and 416 exact native
input/cell/geometry/pool rows. All nine original VMs complete, with matching
stdout within each cohort. The packet retains 9,504 appended words and
12,209 cache queries. Its 31 corruption controls, real section compilation and
Windows saved Water/Lava scenes pass. See the
[fluid evidence and limits](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/fluid-world.md).
Original whole-frame pixels, unrestricted play and FPS remain unqualified.

## Torch checkpoint

`client.torch_world` passes all 132 input/observation rows from 66 original
calls, including 14,640 appended words and separate own-backing/FP/cleanup
receipts. Twelve complete original target streams agree. Two retained JDI
observer-deadline failures have exact partial-trace prefixes; the completed
public cohort uses two ordinary VMs and a read-only JDI VM. Its trace retains
286 EW queries, 235 static reads, 13 live Code pins and all raw selected words.

The 167-action Windows rebuild and focused ten-test cohort pass, the latter in
5.18 seconds. Native Smoke/Flame draw matches 18 rows and 25,165,440 own-inactive
words with exact nested failure prefixes. The later helper build passes 33
actions; formatting still covers 2,021 files. The final Torch scene passes 1,624
checks in 13.87 seconds (13.91 CTest total). A separately entered World draw
visits both recorded callback-created identities once in all four DN entries,
with Timer/loop counts/clocks unchanged and checked World-call retirement.
Ordinary source execution then returns five World/HUD frames, two reuse frames,
one dirty recompile,60 vertices and `cleanup=1`. The identity proof belongs to
the entered draw. Earlier scene receipts/failures retain their distinct premises.
Final full public CTest runs pass 660/660 Windows MSVC Release in 338.89 seconds
and 653/653 Linux Clang 18 ASan/UBSan in 162.88 seconds. Each preserves 4,548 source
inputs and 532 products; Windows also preserves 823 assets. All 1,445 runtime
files match across hosts. Guarded execution/post-hash intervals remain separate
from these CTest times. Four Workbench SDK profiles pass 8,137 checks in 59.92
seconds, retaining 1,955 selected inputs and 413 resources; all 57 controls and
public/private/history/cohort audits pass. The three harvest scenes pass in
33.02 seconds, each retaining 1,956 inputs and 413 resources. GCC 13.3 passes 27
changed translation units across 28 actual configured option sets with 2,203
unchanged inputs on both hosts. The pre-documentation source-binding audit
covers 11,051 entries in 4,547 files. Historical Cactus totals below retain their
original scope; documentation/binding checks are separate.
The original packet audits 37
constructor roots per VM and compares 30 deterministic components across three
VMs. Original ticks explicitly use no-clip movement; native fixtures use real
World owners. Pixel, collision and general FPS qualification remain separate.

The preceding [Cactus CI at `193192e1`](https://github.com/frankischilling/minecraft-c/actions/runs/41678998367)
passes all four jobs: 608 Windows tests in 335.75 seconds, 665 GCC tests in
498.34 seconds, 665 Clang tests in 499.58 seconds and formatting for 2,015 files.
Those hosted checks precede the current Torch and particle work.

The first Torch Clang hosted build exhausted disk while linking. Linux jobs
now remove the unused preinstalled Android SDK/NDK and report disk/build/cache
sizes, while retaining Java 17, sanitizer coverage, line diagnostics and all
tests. [Runner storage](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#hosted-runner-storage)
keeps that failure and the provisioning scope separate from local results.

`client.cactus_world` compares 25 original wrapper/body calls and 5,232 appended
words. Its 19 packet controls retain three agreeing VMs, source query/store
traces and exact failure prefixes. `client.chunk_compile` checks a real
Sand/Cactus section. The opt-in Windows `client.world_selection_cactus` scene
checks an ordinary saved Player pose, visible Cactus, picking/outline, section
reuse, light-notification recompile and cleanup. Its isolated run passes in
11.53 seconds; a separate foreground-loss failure remains recorded.

`client.inventory_geometry`, `client.nw_translation` and
`client.piston_inventory_texture` cover the new Item geometry and texture
bodies. Hidden-display comparisons execute complete native calls, compare all
7,596 active submitted words and audit own-prior inactive words. Original
immediate and GL_COMPILE cohorts retain separate device scopes. The packet's
19 integrity controls use bounded role coverage across every batch; their
primary loop passes in 3.732 seconds after a redundant exhaustive negative
loop was stopped at 243.92 seconds. No positive geometry comparison is reduced.

The Cactus runtime passes all 654 Windows MSVC Release public tests in 344.06
seconds and all 648 Linux Clang 18 Debug ASan/UBSan public tests in 150.29
seconds. Both runs preserve 4,507 sources and 529 products; Windows also
preserves 823 assets. All 1,442 runtime files match across hosts. Linux uses
Xvfb/software GL with leak detection and halt-on-error. All seven changed C
translation units pass strict GCC 13 syntax checks; formatting covers 2,015
C/header/fragment files. The final documentation/binding follow-up has separate
verification. Earlier focus failures remain recorded alongside the successful
full cohort; uniform desktop stability and unrestricted play remain unqualified.

The rebuilt Workbench shutdown cohort passes four profiles and 8,337 native
checks in 61.47 seconds. Its 57 packet controls and retained private/log audits
pass. Leaf, Sand and Tall Grass mining/pickup scenes pass in 29.48 seconds with
unchanged selected inputs, resources and stopped/closed saves.

`client.inventory_block` matches 13,098 original behavior rows and the retained
17 Leaf rows. TallGrass tint and controller comparisons match 28 and 192 rows.
The asset-independent packets keep their own corruption controls.
`MC_ENABLE_CLIENT_SAND_HARVEST_TESTS=ON` and
`MC_ENABLE_CLIENT_TALL_GRASS_HARVEST_TESTS=ON` add separate Windows desktop
scenes with imported assets and display tests enabled. Both reach actual
mining, Item drawing/pickup, held rendering, Inventory and checked cleanup.

`MC_BUILD_BENCHMARKS=ON` also builds `mc_benchmark_light_drain`. Its
[fixed-work runner](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/benchmarks/light_drain.md)
compares public drains and retains every sample with state/ownership receipts.
The recorded 6.76% median CPU reduction is separate from frame-time testing.

The [concrete harvest tests](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/block-harvest.md)
match 63 original controller scenarios and 208 rows. Four failure-prefix controls
bring the native run to 67 processes and 6,158 checks. The original packet has
32 validation tests; its 29 direct calls are supplemental original observations.
Leaf inventory controls pass 2,863 checks and 17 original color/shape rows.
`MC_ENABLE_CLIENT_LEAF_HARVEST_TESTS=ON` adds the local Windows SDK scene when
display tests and imported resources are enabled. Its declared scene passes
469 checks in 7.56 seconds, with strict NBT, returned Item drawing and cleanup.

The CPU query observer now also measures provider presence hits/misses and
accepts 1, 289, 410 or 512 loaded Chunks. The additional recorded comparison
has 1,260 samples and changes only one compiled provider object. Its failed
six-process frame repetition remains separate and supports no FPS aggregate.

`MC_BUILD_BENCHMARKS=ON` adds the optional `mc_benchmark_world_queries` target.
Its [asset-independent runner](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/performance/world-queries.md)
compares fixed public queries and retains raw samples and state checks outside
timing. It needs a Release build, no original assets and no display. Timing
thresholds are excluded from CTest; these measurements do not establish FPS.
The public mining and tool tests also replay hash-bound original speed,
harvest, destruction and controller observations without Java.

The Windows-only `scripts/benchmarks/client_frames.py` toolkit builds an
observer from an existing Release Ninja/MSVC SDK configuration and compares
ordinary source frames in one authored save. Use a Visual Studio developer
shell and locally imported assets. Its [recorded frame intervals](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/performance/world-queries.md#matched-windows-frame-intervals)
include a valid matched pair and every failed attempt in the longer repeat.
The public toolkit smoke passes; general gameplay FPS remains unqualified.

## Current qualification

The expanded runtime passes 634/634 Linux Clang 18 ASan/UBSan public tests in
169.24 seconds. Its 4,374 copied files and 522 executables stay unchanged, and
all 1,438 runtime files match Windows. Windows Release passes 638/639 in 215.48
seconds with unchanged sources, products and assets. The one Creature/Slime
failure records Remote Desktop foreground loss and the source Pause screen;
earlier zero-draw assertions remain separately unconfirmed. The unchanged
Creature recheck also loses foreground, during Creeper after Slime passes.

Those full public suites precede a test-only GCC portability follow-up.
Runtime bytes remain unchanged. The follow-up removes a shadowed test local
and makes benchmark setup nibble extraction explicitly unsigned, outside
timing. All 19 changed C translation units pass strict GCC syntax checks;
Windows and sanitized Clang rebuilds and the color replay pass. Fresh Leaf
and four-profile Workbench SDK captures bind the updated test sources.

The [open-Workbench shutdown profiles](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/workbench-open-shutdown.md)
pass four fresh Windows MSVC Release processes in 60.97 seconds. Clean,
Container, Player and World hold cases pass 1,856, 1,970, 2,191 and 2,308
checks. The selected Source state and stopped save-tree bytes stay unchanged;
releasing only the actual blocker permits full cleanup. Public local Inventory
and genuine Player/OO controls pass 96 and 229 checks. These are native
ownership results, not original shutdown, GC timing or FPS comparisons.

The previous close/crafting selection also passes on this runtime: four
Windows CTests across five processes in 103.80 seconds. The full Windows build
and all 1,990 C/header/fragment formatting checks pass.

## Preceding automatic-close checkpoint

The [automatic-close scenarios](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/workbench-auto-close.md)
pass four Windows CTests in 102.10 seconds across five fresh processes. Removal
passes 747 checks in 19.38 seconds and distance passes 725 in 21.71 seconds.
The callback failure/fresh-default pair passes 505/500 checks; the crafting
regression passes 1,817 in 27.14 seconds. Exact source/harness inputs and 413
imported assets remain unchanged per process. Seven selected ownership/tick
tests pass after extending live pickup-particle terminal collection.

The final runtime passes all 631 Windows public tests in 361.32 seconds and
all 626 sanitized Linux public tests in 208.75 seconds. Windows preserves
4,298 authored files, 514 products and 823 assets; the Linux copy preserves
all 4,298 files and matches all 1,426 runtime sources. Linux uses Clang 18
Debug ASan/UBSan, leak detection, halt-on-error and Xvfb/software GL. Formatting
passes 1,982 C/header/fragments; ten current translation units also pass GCC
syntax/shadow checks with their actual target arguments. An earlier RDP-focus
failure, its passing isolated recheck and the final full pass remain distinct.
Documentation/binding-only follow-ups receive separate checks.

Storage measurements show 22,432 added
bytes in the per-tick World record on x64 MSVC and no new allocation. They
do not measure frame time or establish an FPS result.

## Preceding crafting qualification

The Workbench runtime passes all 630 Windows public tests in 326.54 seconds
and all 625 Linux public tests in 189.95 seconds. The Windows snapshot keeps
4,275 authored inputs, 512 products and 823 assets unchanged. Linux uses
Clang 18 Debug ASan/UBSan, leak detection and halt-on-error with Xvfb/software
OpenGL; all 4,275 copied files match between hosts. Formatting passes for
1,979 C/header/fragments and bindings cover 10,391 entries in 4,274 files.
Documentation/proof-only updates after those runs have separate binding
checks and leave production source unchanged.

The [Workbench SDK](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/workbench.md)
passes 1,853 checks in 22.96 seconds on Windows MSVC Release. It completes
crafting, placement/activation, Shift transfers, close drops, three equipped
Pickaxe frames, ordinary Save and Quit, exact NBT and cleanup. Independent
decoding checks all 40 Inventory cells, every live Item, the Table and 403
saved Chunks; unrelated region bytes, source inputs and assets stay unchanged.
The same runtime passes the ordinary Inventory SDK in 16.71 seconds with 705
checks and Pumpkin armor in 22.75 seconds with 828 checks.

Full Windows Release and Linux Clang 18 Debug ASan/UBSan builds pass. The
15-test component selection passes in 1.69 seconds on Windows and 4.34 seconds
on sanitized Linux. These results keep original/runtime, graphical/zero-draw
CPU prefix and static-only evidence separate. They do not qualify original
pixels, unrestricted play, Linux SDK gameplay, global focus stability or FPS.

## Preceding Inventory qualification

The Inventory runtime passes the full Windows MSVC Release build and the full
Linux Clang 18 Debug ASan/UBSan build. Linux passes all 615 public tests in
204.09 seconds under Xvfb/software OpenGL, with leak detection and halt-on-error.
Windows initially passes 618 of 620 public tests in 295.95 seconds. Its source
snapshot keeps all 4,175 inputs, 507 built products and 823 assets unchanged.
An old input test expected the former E-key Inventory frontier; it now uses the
remaining F11 fullscreen frontier. A separate save/title test records lost
Display focus without a specific foreground-owner receipt. Both isolated
follow-ups pass in 53.72 seconds. All 620 named tests have passing results
across those selections; the initial broad run remains failed.

The final Windows Inventory SDK profiles pass in 16.42 seconds with 741 checks
and 13.24 seconds with 806 checks for Pumpkin armor. They use real E/Escape
keys and left/right clicks, retain World ticks, draw the actual Player and held
Dirt, publish the carried six-Dirt Stack on close, save exact Inventory/Item
NBT and complete checked cleanup. Original Container comparison covers 73
calls; native quad kernels match 108 active words and audit 84 inactive words
against each process's own backing. See the
[Inventory contract](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/inventory.md).

Formatting passes for 1,965 C/header/fragments, and source bindings cover
10,141 entries in 4,174 files. Test/documentation-only changes after the broad
runs retain separate synchronization checks. These results do not qualify
original pixels, global graphical focus stability, Linux SDK gameplay,
unrestricted play or FPS. Hosted checks apply only to their exact commit.

The preceding held-Item runtime passed all 611 Windows public tests in
280.15 seconds and all 606 Linux public tests in 145.58 seconds. Its 4,105-file
source archive matched on both hosts. The following held-Item SDK and component
results retain that earlier source scope.

The same frozen runtime passes the Windows SDK Dirt profile in 14.20 seconds
with 1,446 checks and the Iron Sword break profile in 16.74 seconds with 3,631
checks. The isolated unarmed profile passes in 13.22 seconds with 2,106 checks.
Each observes three hand frames before and after the actual click, twenty GY
particles, removal at death age 21, a real post-death autosave and cleanup.
Independent decoding matches all 40 live Inventory slots to the NBT at every
actual save entry and in the final disk image. These latest three runs publish
Wool without picking it up. A separate earlier 13.38-second Sword pass proves
actual Wool pickup and its slot-0 clone; that result is not combined with the
latest run's counts.

The held Item component selection passes eight Windows tests in 17.75 seconds.
It includes 425 genuine attacks/37,416 checks, 422 exact selected original rows,
three Cow deaths with per-process entropy audits, and all 19,008 direct original
Sword/Bow geometry words. The attack and geometry packets pass ten and eight
corruption tests. Twelve additional Windows callback/order controls retain the
five original unarmed rows unchanged. A later six-test core selection passes
in 4.14 seconds. These earlier component selections retain their own scope. The
[component record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#held-item-attacks-and-direct-extrusion)
keeps these results separate from the historical full runs below.
The damaged-Item bar now passes nine profiles and 576 active XYZ/color words.
The original completes 24 draws; native CPU prefixes complete zero. Each
process validates its own inactive backing without a fabricated clear. The
three-test Windows selection passes in 0.76 seconds, including eight packet
controls. Its [fixture](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/reference/client/item_durability_overlay/finite.json)
and [provenance](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/reference/client/item_durability_overlay/provenance.json)
retain the exact comparison scope.

Sixteen public Inventory corruption controls run in CI. The producer observer
tracks only the actual active `GS.d` Sheep producer; its failed predecessor
counted an unrelated distant Seed Item, ID 295, after correct Wool publication.
The geometry test-only optimization replaces a three-row `deepcopy` and keeps
eight tests/478 comparison calls, source, captured helpers and fixtures intact.
Paired elapsed time decreases from 11.352 to 10.662 seconds, about 6.1%; this
measures packet tests and provides no client FPS result.

The historical Windows full run passed 593/602 in 215.03 seconds, with 3,293 selected
inputs and 823 resources unchanged. Two Slime/Cow failures record foreign
Remote Desktop foreground activation and correct Pause. Seven source-binding
gates separately reject metadata stale after diagnostic-fixture changes;
the declarations are now refreshed and the exact seven tests pass separately
in 13.29 seconds with comparisons and guards unchanged. The historical
593/602 run remains failed; the focused rerun did not itself establish a full pass. The preceding 26-test selection passes
24 in 188.02 seconds, including local attack in 12.65 seconds, with actual
`msrdc.exe` owners for Slime/Wolf focus failures. Whole Windows focus stability
remains unqualified; older uninstrumented owners remain unknown. Byte predicates
and focus behavior are unchanged.

The historical broad Linux full build and 597 public tests pass in 166.82 seconds with
Xvfb/software GL, display tests, Clang ASan/UBSan, leak detection and halt-on-error.
Later 747-check component controls retain separate source scope; the Linux SDK
death/autosave encounter remains unqualified. Earlier broad Windows failures,
isolated five-test and 1,900-check repeat passes retain their
[exact qualification scopes](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#current-targeted-and-public-qualification).
Hosted validation applies only to its exact tested commit.

## Create World and block geometry

The [Create World contract](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/create-world.md)
records the new name/seed screen, native SDK control input, real generation and
initial saving, and the separate full-session acceptance scenario. The client
remains pre-playable; finite menu or component tests do not qualify unrestricted
gameplay.

The current Windows Release lifecycle passes 3,266 native checks, with independent
decoding of 390 saved Chunks and captured Player/WorldInfo state. The final focused
selection passes 22 Windows CTests and 20 Linux Clang ASan/UBSan CTests, plus a
separate X11 SDK input check. Falling Sand passes 112 authored controls per host;
Wolf attack passes 75 controls and 24 exact unchanged-original CPU comparisons.
The newer [animal damage](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/animal-damage.md)
selection now passes seventeen Windows tests and sixteen Linux Clang ASan/UBSan
tests, followed by a separate passing Linux terminal-inventory regression.
Both hosts pass 146 authored checks and 27 original comparison rows, with
the completed sheared fatal return and distinct callback-failure scopes.
[Animal death and drops](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/animal-death.md)
add 2,709 native checks, 43 original CPU calls and 69 shared Entity-drop controls.
The retained drop module also serves Falling Sand. Other concrete overrides,
broader Player combat and Inventory compatibility remain unfinished.

The named-data identity validator now queues containers and avoids repeated
identity-syntax checks while retaining every reference occurrence type/class
check and the complete graph budget. One local Windows CPython 3.14.3 pair
changes from 25 tests in 31.124 seconds to 28 in 27.436 seconds. This measures
validator preparation; no hosted CI or gameplay-speed result is claimed.
[Measurement scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#named-data-identity-validation-cost)
records the graph size, profiler count and retained checks.

The region-writer validator retains every corruption check while avoiding
redundant snapshot copies. One local Windows Python pair changes from 34 tests
in 33.67 seconds to 35 in 28.37 seconds. [Testing details](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#region-validator-preparation-cost)
record hardware, profiler evidence and measurement limits; this is not a hosted
CI or gameplay-speed result.

The [crossed-plant packet](https://github.com/frankischilling/minecraft-c/tree/feature/normal-population/tests/reference/client/render_blocks_special)
compares 125 exact unchanged-original CPU rows on Windows and Linux ASan/UBSan.
Whole type1 climate color/jitter, GL and pixels are outside that comparison.
Native Water/Lava geometry passes 306 checks per host. A generated World also
exposed a native Snow-stack overflow; its minimized 22-layer cascade and retained
failure prefix now pass within the 700-check Snow suite on both hosts.

## Earlier broad qualification

At `c88e648`, all 98 selected targets build on Windows MSVC Debug and Linux
Clang18 ASan/UBSan. All 129 Windows and 122 Linux tests pass without
failures, skips or sanitizer findings. CTest takes 457.67/460.55 seconds;
complete test phases including following input audits take 458.08/501.85 seconds.
The same 2,610 compiled/helper/build/reference inputs remain unchanged
through both builds and tests and match the committed Git blobs.
All 26 fresh original-comparison wrappers pass, thirteen per host. A separate
current audit verifies 4,614 resolved paths, merging Windows separators
and `/mnt/c` aliases of the same file. Formatting checks 1,757 C files.
Six current binding tables pass with historical metadata preserved. Hosted
results keep their exact published-commit scope in
[hosted validation](https://github.com/frankischilling/minecraft-c/actions).

The full local selection above was recorded at `c88e648`. A subsequent
test-only GCC repair makes the existing cosine-count assertion's `&&` grouping
explicit within `||`, preserving C precedence and every expected count. GCC13
with the actual target flags rejects the original and accepts the correction.
Rebuilt Windows and Clang18 creature comparisons each retain 3,722 native checks,
366,155 selected original checks and twelve rejected comparator corruptions.
Production and build configuration are unchanged; hosted results keep their
separate commit scope in [hosted validation](https://github.com/frankischilling/minecraft-c/actions).

The client now draws eight default Mob kinds: Sheep, Pig, Cow, Chicken,
Spider, Slime, Squid and Creeper. [Mob drawing](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/mob-drawing.md) uses the actual TH/GV, concrete
renderer/model, PS and NW owners. Four independent loaded Windows sessions
for Spider/Slime/Squid/Creeper each return four World/HUD frames: delay,
unticked undrawn traversal, first draw and reuse, then checked cleanup.
The new families draw 22/5/9/6 parts and 18/2/18/8 shadow quads across their
two drawn frames. Existing-player statistics are declared inputs; these
controls do not qualify fresh-player tutorials or serialized Mob loading.

The creature comparison passes 3,722 native checks and 366,155 selected
original checks per host: 341 queries, 42 lists, 252 faces and twelve rejected
corruptions. Linux ordinary/read-only JDI and the audited matching-device
NVIDIA ordinary supplement keep separate scopes. Native global invocation
order, dynamic Block classes, original/native pixels and whole-frame equality
remain unpaired. Prepared matrices alone allow four float ULP or opposite-zero
numeric equality, with raw differences retained.

[PB particles](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/particles.md) now follow the actual Slime landing through N, eight distinct PBs,
DN tick, real World movement and layer 2 sprite drawing. Both hosts pass 1,863
native checks across five fresh processes and 67,444 selected original checks
over seventeen operations, including four actual null failures, 180 identity
pairs, 45 stream-progress relations and complete 48/48/384-word batches.
Four manifest and eight targeted comparator corruptions are rejected.
Eleven direct native constructor receipts have 77 separate scalar checks;
twenty original constructor intervals retain their own proofs. Constructor
entropy and raw landing x/z remain independent. Post-array current color,
concrete JDK buffer/List layout, boxed-Byte and flattened String identity,
full texture-state graphs and original/native pixels retain explicit limits.

[Mob ticks](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/mob-active-tick.md) include the actual Creeper attack/unseen bodies. Each host passes 615
native checks and 864 selected original comparisons: nine returns, the actual
null-World failure and two explosion-entry prefixes. The real FD/QX explosion
remains unfinished; later death/attacking stores receive no completion credit.
The sound fixture's empty WorldAccess List gives no audio-device coverage.

Single-player remains pre-playable. Wolf, Zombie and Skeleton with its genuine
held Bow remain unfinished. Active achievement/tutorial notices, real Canvas
focus/resize, Mob NBT and source-region writes, save/detach/reload, populated
item/HUD interactions, mining/placement, combat, further Block overrides and
TileEntities still require work. Server work follows single-player. Account
authentication is the sole approved gameplay exclusion.

Bare CTest uses authored native inputs. Optional original comparisons require
fully audited captures and never become constructor entropy, model, query or
image execution inputs. The PB packet requires its explicit post-capture
current-output audit; Creeper uses a separate raw-revalidated companion.
Independent process controls verify truthful failure reports and nonzero exits
on drift, bad provenance or undeclared stdout.

## Preceding client paths and Creature following

Focused Windows MSVC Debug and Linux Clang18 ASan/UBSan runs pass the actual
World path wrappers, shared ChunkCache, PathFinder and shared-cursor Path.
Each host passes 16,995 native checks over 64 paired scenarios: 143,871 typed
graph/state checks, six separate failed-Path constructor checks, 12,464 ordered
query attempts and 87,246 query words. Seven corrupted comparisons are rejected.
Eight native ceilings and actual shared-Path/outliving-World controls pass.

Mob following adds four full returns to the previous source-prefix cohort.
Each host passes 113,936 native checks, 19,832 typed field checks, 14,558
identity relations and all 72 events over 62 scenarios. The split is 52 full
returns, two callback failures, four source-null failures and four remaining
drop/hurt prefixes. All thirteen native controls and six reference negatives
pass. Constructor entropy remains independent.

At `f510367`, all 90 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 117 Windows tests pass in 220.67 seconds and all 112 Linux tests in
264.30 seconds, without failures, skips or sanitizer findings. The same 2,508
C, helper, build and reference inputs remain unchanged through both builds and tests.
All eight original-comparison suites pass on each host. Formatting checks 1,722
files; source bindings cover 8,107 entries across 3,450 current files.

Detailed source order,
ownership and limits are in [client pathfinding](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/world/pathfinding.md) and
[Mob active ticks](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/mob-active-tick.md). These scoped results do not
establish a playable client.

## Preceding client Mob active tick checkpoint

All 87 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 111 Windows tests pass in 185.60 seconds and all 107 Linux tests in
221.09 seconds, without failures, skips or sanitizer findings. The same 2,473
C, helper, build and reference inputs remain unchanged through both builds and tests.
Formatting checks 1,702 files; source bindings cover 8,002 entries and 3,414
current files.

Each host passes 113,477 Mob checks over 62 scenarios and twelve native
controls. Original comparisons verify 19,800 typed field and state checks,
14,476 cross-phase reference identity relations, and all 72 events. It distinguishes
48 full returns, two callback failures, four source-null failures and eight
missing-child prefixes. Every selected child operand and twelve sight-ray
argument words match. Six deliberately wrong reference mutations are rejected.
Constructor entropy remains independent and unnormalized.

## Preceding client random display checkpoint

All 78 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 93 Windows tests pass in 150.97 seconds and all 89 Linux tests in
209.98 seconds, without failures, skips or sanitizer findings. The same 2,441
C, helper, build and reference inputs remain unchanged through all four phases.
Formatting checks 1,685 files; source bindings cover 7,909 entries and 3,381 files.

Windows MSVC Debug and Linux Clang18 ASan/UBSan each pass 72,124 checks.
All 111 original state rows and 2,162 sound/particle events match exactly.
The twelve World inputs and 99 direct Block inputs cover all eleven original
display declarations. Three additional native sampler controls check the
independent local Random, null whole-table ordering and native retirement.
See [source scope and reproduction](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/world/random-display.md).

## Preceding client random Chunk checkpoint

All 76 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 89 Windows tests pass in 130.56 seconds and all 85 Linux tests in
172.59 seconds, without failures, skips or sanitizer findings. All 2,422 C,
helper, build and reference inputs remain unchanged through both builds and tests.
Formatting checks 1,679 files; source bindings cover 7,862 entries and 3,361 files.

This local cohort was run at source `5be0dea`. Hosted Linux Debug builds now
use `-g1` to retain sanitizer file/line traces while reducing repeated type
data in test executables. Local Debug defaults and Windows symbols remain
unchanged. Warning flags, sanitizers and the full test inventory stay enabled.

The selection includes World queries and the spring's returned client Grass
tick. Its bright prepared cavity checks the exact three supplied Random draws,
cleared immediate flag, complete arrays and unchanged World Random/profile.
The server Grass dependency and genuine failed-tick prefixes remain separate.

Each host passes 89,842 direct World random-tick checks. All 14 original frame
rows, 14 rows of five array/identity hashes and 59 callbacks match exactly.
The 18 direct Block profiles add 69,740 mandatory checks and 368 probe checks,
with 54 array hashes, 18 persistent scratch results and five complete dropped
Item records, including exact positions. Lightning adds 440 checks over five
constructors, 594 deterministic field comparisons (including 66 JDI-only
failed-object fields) and 35 separate scalar checks. Independent constructor
entropy remains separate from deterministic source Random inputs.

The audited original World/Block package checks 19 live method bodies, 801
detailed samples and 77 Random returns, with 205 class pins and the same 204
initialized classes in each VM. Native class-failure controls distinguish the
first source initializer exception from cached erroneous-class use, while
allocation limits and missing native dependencies stay native failures.

Those controls preserve saves, resources and all 72 original focus histories.
At that checkpoint, a focused profile completed 361 random Chunk coordinates
and 28,880 samples before reaching the display-call dependency at
`Minecraft.k:1311`. That call is now connected; further Block simulation
overrides, Mob ticking/storage/drawing, concrete display particles and gameplay
remain unfinished.
The null-byte-array control retires its retained call unrepaired; complete
Store shutdown with that malformed source field remains unsupported.

## Preceding default-Mob checkpoint

All 68 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 77 Windows tests pass in 105.78 seconds and all 73 Linux tests in
141.36 seconds, without failures, skips or sanitizer findings. All 2,387 C,
helper, build and reference inputs remain unchanged through both builds and tests.
Formatting checks 1,665 files; source bindings cover 7,766 entries and 3,324 files.

Each host passes 1,667 constructor checks over 33 actual constructors, with 8,244
independent original field comparisons and 165 separately labelled scalar checks.
Spawning adds 6,451 checks over 115 genuine predicates and 18 Chunk Random leaves;
136 selected predicate/Chunk/thunder rows match the original exactly. Original
constructor capture checks 25 live methods and 561 checkpoints. Predicate capture
checks 19 live methods and 2,138 checkpoints. Independent JVM/native constructor
entropy is not equated.

The World tests separately check false continuation, group counts, cumulative
totals, Sheep colors and real Skeleton publication/mounting. The current jockey
control completes four Spiders, one Skeleton and the full random Chunk body,
with independent Random/LCG checks and checked cycle retirement.
The focused loaded profile reaches `fd.l:195`/`fd.n:207` and uses the normal
terminal coordinator. Source-only cases and entropy boundaries are documented
in [Mob spawning](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/mob-spawning.md).

## GuiIngame checkpoint

The [GuiIngame fixture](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/gui-ingame.md)
records 26 complete original calls, including vignette and successful in-height
brightness. Native controls compare source state, Random, matrices and final
NW payloads, then inspect authored HUD pixels and nonblack blend results.
The visible loaded Windows profile requires a complete frame return. A fresh
repeated-loop profile reaches the unpaused Mob constructor and retires the
graph through the normal coordinator. Hidden inactivity preserves its actual
pause-screen save failure. Whole-frame and original pixel parity remain unverified.

All 55 selected targets build on Windows MSVC Debug and Linux Clang18
ASan/UBSan. All 64 Windows tests pass in 84.40 seconds and all 60 Linux tests
in 124.25 seconds, with no failures, skips or sanitizer findings. All 2,349
C/helper/build inputs remain unchanged. The 26 paired state/Random/payload
rows and matrix words match exactly. Authored pixel and nonblack blend controls
pass on both hosts; the native HUD PNG bytes are identical.

The [first-person hand](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/first-person-hand.md)
builds all 53 selected targets on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 62 Windows tests pass in 79.72 seconds and all 58 Linux tests in 120.12
seconds, without failures, skips or sanitizer findings. All 2,341 C/helper/build
inputs remain unchanged. Both hosts compare 64 original
outer outcomes/stack/mode, four complete RA states, arm compilation/reuse,
16 Biped poses and six face hashes. Outer matrix tolerance is 2e-6. Native
authored-skin pixels and pending-call/foreign-lookup controls pass. The loaded
Windows World draw now returns1013 and reaches parent delay/HUD383, while
preserving saves/resources and 72 input histories. Whole-frame, original pixel
and repeated gameplay parity remain unverified. Each host passes 1,741 hand/arm
checks and renders 146 authored-skin pixels.

The [cloud selection](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/clouds.md#qualification)
builds 48 targets on Windows MSVC Debug and Linux Clang18 ASan/UBSan. All 57
Windows tests pass in 75.89 seconds and all 53 Linux tests in 96.70 seconds,
without failures, skips or sanitizer findings. Both hosts compare 72 original
post-call states and 72 final NW batch hashes exactly. Current-color queries
follow the original order, including Mesa's attribute commit. Full frame and
original pixel equality remain unverified. The loaded Windows suite preserves
saves/resources and 72 input histories, then reaches the hand call at997.

The weather checkpoint passes hosted formatting and Linux jobs; Windows stops
before compilation on a GitHub HTTP500 dependency download. CI now caches only
verified archives and retries one qualifying transient download failure. Local
reuse, corruption and retry controls pass. The following
[cloud run](https://github.com/frankischilling/minecraft-c/actions/runs/41129544397)
passes formatting, Windows and both Linux jobs. No controlled speedup is claimed.

The [precipitation selection](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/precipitation.md#qualification)
builds 46 targets on Windows MSVC Debug and Linux Clang18 ASan/UBSan. All 55 Windows
tests pass in 74.43 seconds and all 51 Linux tests in 112.59 seconds, without
failures, skips or sanitizer findings. Each host passes 677 weather checks and
compares 100 original dry/null-camera prefixes. Native snow/rain rendering,
cleanup and alpha pixels have separate scope from original weather equality.
All 2,319 C/helper/build inputs remain unchanged. The loaded Windows suite keeps
saves/resources and 72 focus histories intact, then reaches clouds963.

The preceding [published particle checkpoint](https://github.com/frankischilling/minecraft-c/actions/runs/41120338107)
passes all four hosted jobs and 1,578 tests. Hosted checks apply to their exact tested commit. The following particle results describe that preceding increment.

The [particle selection](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/particle-rendering.md#qualification)
builds all 45 targets on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 54 Windows tests pass in 79.27 seconds and all 50 Linux tests in 103.43
seconds, without failures, skips or sanitizer findings. Each host passes
661 native draw checks and 44 shared-origin checks; Windows also executes
the real-batch replay control. All 2,313 C/helper/build inputs stay unchanged.
Seven Windows selection modes preserve saves/resources and both loaded modes
retain 72 input histories. The terminal profile reaches exactly weather932.
Original observations have separate finite scope and zero C comparison credit.

At checkpoint 9fb0b27 the Entity-pass selection builds all 42 targets on Windows MSVC Debug
and Clang18 ASan/UBSan. All 51 Windows and 48 Linux CTests pass in 70.85/105.25
seconds, with no failures, skips or sanitizer findings. Native distance/List
checks pass 193/95 per host; local Windows N composition passes 34 checks.
The retained original TH/LL comparisons keep their separate limits. Hosted
menu executables compile, while their resource-dependent tests stay local.

The [RenderGlobal controls](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/render-global-entities.md) use a genuine loaded native App and a
second SOURCE-constructed N. They cover real constructor/rebuild delays,
nondefault FTZ on a delay call, null World after both binds, nonempty Player
traversal and exact consumer cleanup. Original LL/TH comparisons retain their
separate scope; no composed original N or full-frame equality is claimed.

The [normal terminal coordinator](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/terminal-retirement.md)
now connects menu-run shutdown to actual prefix ending, checked LL/TH retirement,
complete retained-load classification and fresh selected-World admission. Early
bootstrap close keeps the same graph retryable while getters stay closed.
Retained screens and newly retained controllers still block their checked
cleanup after World consumption. All 40 targets build on both hosts; 49 Windows
tests pass in 68.21 seconds and 46 sanitized Linux tests pass in 98.26 seconds.
Seven Windows selection profiles preserve saves/assets and both successful
loaded modes retain all 72 focus histories. Authored partial Player NBT refuses
the coordinator with its acquired World intact. Complete Format/App/service
admission, partial-load shutdown, deferred old Worlds and complete frame drawing
remain unfinished. There is no original shutdown equivalence claim.

The [terminal prefix controls](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/terminal-retirement.md)
pass 41 Windows tests in 55.82 seconds and 39 Linux Clang18 ASan/UBSan tests in
79.85 seconds. All 32 selected targets build on both hosts. Real callback
failure and foreign WorldAccess membership exercise separate cleanup stages;
TH fields, the other N and a constructed GAME World stay live. This is one App
with two N owners, not a completed outer shutdown or two-App qualification.
Those recorded controls predate the normal coordinator qualification above.
Those current N calls are adopted; deferred old Worlds and draw children remain unfinished.

The [RenderManager CPU frame](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/render-manager-frame.md)
retains all 432 original rows on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
Its ledger credits 2,738 exact columns and two declared failure projections;
136 columns remain unqualified. Two new native tests pass in 6.15 seconds on
Windows and 77.08 seconds on Linux, including input hashing. Native sleeping
and lifetime controls use real World, Math and service owners and record all
15 expected rows. Sleeping behavior has no original-runtime equality claim.
Pig construction, actor Random/Watcher state and Java reflection counts remain
uncredited. The broader selection passes 35 Windows tests in 53.07 seconds and
34 sanitized Linux tests in 79.00 seconds, with no failures or skips. All 27
selected targets build on both hosts. Live RenderGlobal adoption, traversal
and draws remain unfinished.

The [TileEntityRenderer CPU comparison](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/tile-entity-renderer.md)
matches all 254 constructor/lookup, 251 null-World/failure and 96 frame-method
rows on Windows MSVC Debug and Linux Clang18 ASan/UBSan. The broader selection
passes 27 Windows tests in 46.56 seconds and 26 Linux tests in 47.60 seconds.
Native lifetime and quota controls use real RAW owners. The original Pig
constructor and instantiated Random/Watcher channels remain uncredited; native
arithmetic uses common pose fields on a genuine RAW LocalPlayer. This does not
complete RenderGlobal traversal, renderer drawing or playable frames.

The [vertex-lighting backend](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/lighting-raster.md) now consumes source normals, materials,
lights and the same matrix ledger. Separate NVIDIA and Mesa device captures
each match all 58 profiles and 59 full RGBA8 frames exactly. Material sequences,
compiled-list state, normal/color GPU inputs and numerical admission have their
own controls. The selections pass 19 Windows MSVC Debug CTests in 47.10 seconds
and 18 Linux Clang18 ASan/UBSan CTests in 34.23 seconds, without CTest failures or
skips. Windows N replay compares all 35 rows; llvmpipe compares 30 and leaves
five ARB occlusion rows explicitly uncredited. The loaded-World regression
takes 14.08 seconds. Check the [hosted matrix](https://github.com/frankischilling/minecraft-c/actions/workflows/ci.yml)
for the exact revision. Entity/TileEntity rendering510 and complete World
frames remain unfinished.

The [standard-lighting extension](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/standard-lighting.md)
matches all 86 original state/parameter rows on Windows MSVC Debug. Three
focused lighting tests pass in 2.05 seconds. The loaded-World test passes in
18.59 seconds, preserves all 72 focus histories and saves/resources, and reaches
Entity/TileEntity rendering at PX510 after lighting and eye-position return.
The state capture does not qualify pixels; repeated interactive frames remain unfinished. Hosted
[lighting source 0c0cc5a](https://github.com/frankischilling/minecraft-c/actions/runs/40968986848)
passes all four jobs and 1,520 tests: Windows 484/GCC 518/Clang 518, with zero
failures/skips and no dropped names from the preceding terrain checkpoint.
Both Linux sanitizer profiles match all 86 lighting rows; hosted Windows runs
the CPU control, with local device evidence described above.

The preceding terrain [source checkpoint 33f12b1](https://github.com/frankischilling/minecraft-c/actions/runs/40966959872)
passes all four jobs and 1,513 tests: Windows 483/GCC 515/Clang 515, with zero
failures/skips and no dropped names from 6ccdc82. Linux software contexts compare
30 ordinary N rows and leave five unsupported occlusion rows uncredited; strict
local Windows replay compares all 35. Linux CI now caches compilation separately
for GCC and Clang and saves successful builds before running tests. Warm builds
take 91/85 seconds, versus 304/294 during the preceding cache population. Both
compilers report 97.99% cache hits. These runs use different revisions and
runner instances; every test still executes.
The earlier native terrain qualification follows.

The [terrain-submission increment](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/terrain-submission.md)
implements N outer/subset paths, recenter/JO, TG buffers and ARB query operations.
At that checkpoint the frame called real N at PX486 and reached the explicit
U.b496 dependency. Seven selected MSVC Debug targets were built one at a time;
all eight focused CTests pass in 4.51 seconds, zero failures/skips. Whole-N
comparisons cover 12 CPU failure profiles and 35 exact device rows. The loaded
UI separately passes 704 checks in 12.69 seconds, preserves all 72 focus histories
and resource/save bytes, and reaches 496. Its inspected back buffer shows real
authored grass terrain with Sky and no HUD. That local result included no ALL
build or local Linux runtime suite. Issued-query
N execution, including a 17-entry case, and matched whole frames remain outside
the qualification. The [testing record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#terrain-submission-windows-qualification)
records the fixture corrections and first hosted attempt.

The following [standard Block geometry](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/render-blocks.md)
results belong to the previous checkpoint `6ccdc82`. Six focused MSVC Debug CTests
passed in 1.61 seconds. Exact replays covered 1,680
face/float-color rows, 25 flat calls, 48 AO calls, 25 Block colors and seven
actual static AO queries. Native DK controls published one draw with 36 expanded
vertices and preserved it across a following specialized-family failure.
The loaded UI passed 702 checks, preserved saves/resources and all 72 focus
histories, and reached PX486 before submission was connected. Its inspected
back buffer showed Sky without terrain or HUD. Hosted [source checkpoint 6ccdc82](https://github.com/frankischilling/minecraft-c/actions/runs/40947497797)
passed all four jobs and 1,490 tests: Windows 478 in 338.57 seconds, GCC 506
in 200.46 seconds and Clang 506 in 365.99 seconds. There were zero failures/skips,
no dropped preceding test names and five additions per platform. Formatting
checked 1,557 files. Runtime/test sources qualified there were those of `6ccdc82`;
subsequent record edits changed documentation and bindings. The
remaining totals below qualify the earlier cache/compiler checkpoint.

The preceding [cache/compiler checkpoint](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/chunk-compilation.md)
passes selected Windows checks for 950 original ChunkCache rows, 42 whole
selector profiles, a complete empty DK compiler call, eight sky-change profiles,
three lighting rows and 108 JDK17 sort histories. The loaded App/World/Player graph reaches the real
RenderBlocks geometry failure at `dk.a()V:464`, retained by
`n.a(Lls;Z)Z:442` under frame `px.a(FJ)V:396`. Save/resource checks and all 72
focus histories pass.

The final Windows MSVC Debug ALL build passes after the lease-publication fix.
All 512 selected CTests pass in 215.93 seconds, retaining every one of the 506
prior test names and adding six. Seven separate JDK/Sky device cases also pass.

Qualified source checkpoint
[`91da6e2`](https://github.com/frankischilling/minecraft-c/actions/runs/40937788071)
is terminal SUCCESS in all four hosted jobs, with 1,475 tests and zero failures
or skips. Every preceding hosted test name remains.

| Hosted profile | Tests | Test time (seconds) |
| --- | ---: | ---: |
| Windows | 473 | 241.13 |
| GCC | 501 | 344.56 |
| Clang | 501 | 348.19 |

Hosted Windows adds five tests because the device-only `client.chunk_compile`
case is disabled in that profile. Local Windows and both Linux software-GL
profiles execute all six additions. The hosted GCC/Clang runtime suites pass at
this source checkpoint.

Local Linux build evidence is separate. The phase 1 Clang full build completed
2,233 actions in 168.659 seconds. The current GCC full build also passes after
regenerating a zero-byte FreeType object caused by host-disk EIO. No local Linux
runtime tests ran after host-disk exhaustion; the Linux runtime passes above
come from hosted CI.

The preceding published fog/Sky/culling checkpoint
[`e65860c`](https://github.com/frankischilling/minecraft-c/actions/runs/40920088558)
passes all four hosted jobs and 1,458 tests: Windows 468, GCC 495 and Clang 495,
with zero failures or skips. Test times are 346.10/198.39/367.95 seconds,
respectively. This hosted checkpoint precedes the current compilation/callback
increment.

## Previous full checkpoint: fog, Sky and culling

The preceding source fog/Sky/culling extension passes Windows Debug ALL and all
506 selected CTests in 304.44 seconds, retaining all 502 preceding cases.
Fresh ext4 GCC13/Clang18 audio-enabled sanitizer ALL builds pass; all 489 selected
public tests pass in 286.34/290.68 seconds, respectively. Six additional
JDK-reference cases pass per compiler. All final runs have zero failures/skips.
Windows has 553 configured cases and 47 reference-label exclusions; each Linux
graph has 495 cases, with six JDK-reference cases executed separately.

That checkpoint's fixtures cover 366 World/provider sky rows, 48 fog-state rows,
30 exact authored GPU pixels, eight culling rows, four early Sky outcomes and 48 whole-Sky
post-call states. The local Windows Sky-device profile uses real startup and
compiled N lists with declared prepared World/camera operands. NV-absent Linux
replays compare common original fields separately from source-derived skipped
selector behavior. No complete original NV-false profile is claimed.
[Qualification](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#source-fog-sky-and-chunk-culling-qualification)
preserves the initial stale GL_FLAT assertion failure and the final full passes.
The correction verifies real FLAT/SMOOTH state and keeps invalid-mode admission
checks. Formatting checks 1524 files. Full terrain frames remain unfinished.

Earlier published [`06aa85f`](https://github.com/frankischilling/minecraft-c/actions/runs/40902957232)
passes all four hosted jobs and 1,448 tests: Windows 466/GCC 491/Clang 491, without
failures or skips. It precedes the fog/Sky/culling extension. The older b1bb968
initializer failure is retained in repository history and was fixed before that
green checkpoint.

## Earlier build and runtime results

Windows CI uses Ninja Debug with the x64 MSVC environment, explicit selected
JDK17 and the same four build/test workers and full suite. A local VS18 Ninja
ALL graph and all 461 asset-independent tests pass, with zero failures or
skips. Hosted VS17/Ninja also passes at the renderer-tick checkpoint below.
Its configure/build steps took 68/231 seconds versus 132/388 seconds at the
preceding input checkpoint. Source and runner differences prevent a controlled
causal speedup claim. No compiler/build tree
cache or omitted test replaces the existing source and dependency checks.

Published renderer-tick checkpoint [`07e41f6`](https://github.com/frankischilling/minecraft-c/actions/runs/40879213780)
passes all four jobs and 1,427 tests: Windows 461, GCC 483 and Clang 483, with
zero failures or skips. It precedes the focused-frame/pause/scheduler extension.

The preceding input/controller extension passes the complete Windows Debug ALL
build and all 488 selected CTests in 212.09 seconds, with zero failures or skips.
Both new public replays pass on MSVC, GCC13 and Clang18; Linux uses ASan/UBSan
and leak detection. Fresh original captures reproduce 63 inventory-wheel rows
and 60 controller rows. The loaded World-selection graph reaches input
return1073, then direct segment checks exercise movement keys, hotbar, toggles,
wheel input, stale events and failure tails. World ticks and complete frames
remain unfinished. Formatting checks 1,432 files. The
[current scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#gameplay-input-and-controller-ticks)
distinguishes runtime, compile and original-reference evidence.

The preceding picking cohort passes the complete Windows Debug ALL build and
486 selected CTests in 263.68 seconds, with zero failures or skips. There are
532 configured cases, with 46 reference-label profiles excluded and all three
optional constructor cases included. Headless Release and both actual Linux
client ALL builds pass. Formatting checks 1,423 files; strict GCC/Clang checks
pass for all 21 affected C files. Linux sanitizers pass the four new body tests
per compiler. These checks preserve the separate finite and rendering scopes
described below.

Published [`3e05fcf`](https://github.com/frankischilling/minecraft-c/actions/runs/40853180366)
passes all four jobs and all 1,391 tests: Windows 449, GCC 471 and Clang 471,
with zero failures or skips. All checkout trees match the published source;
formatting checks 1,405 files and each native preflight checks 5,684 bindings
across 2,565 files. This includes renderer attachment, image workers and the
corrected bounding-box/Tessellator archive ownership. It precedes picking.

The later picking extension matches 26 prepared original singleplayer cases
on Windows, GCC and Clang and passes eight ownership/failure controls. Its golden
compares target order, result fields and every used pooled vector. One original
PJ-controller case is retained but excluded because that concrete controller
is unimplemented. Windows also invokes the real READY PX after World loading
and checks return452, source publication, pooled-vector use and retirement.
Separate geometry, World-ray and Living-view comparisons cover 942 rows per
source side, 365 rows and 192 rows respectively. These body checks do not
qualify a full frame or playable session. See the
[exact scope](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#picking-body-and-geometry-qualification).

The genuine World-selection loop passes empty, populated, sixteen-save scrollbar
and real double-click Windows profiles:
real SaveFormat metadata and stable sorting, row selection during drawing,
same-parent Cancel, original-receiver trailing input and retained-old-RQ cleanup.
Select constructs the actual controller and enters the retained source World
loader. The existing-save profile completes all 289 samples, renderer/particle
attachment, real Player insertion, view publication and healthy null-screen
focus. Gameplay input now continues through 1073 and the admitted World/frame
segment; whole scheduling and terrain frames remain unfinished. The preceding separate
generated-terrain Release profile also reaches full World-load return and
cleanup under a 300-second process bound.
Version-zero conversion stops at 52.
Empty, populated and bottom-scroll 854 by 480 captures were inspected. Save and resource hashes remain unchanged,
without a new session lock. At that checkpoint Create/Rename remained at `NEW162`/`NEW189`; the current Create World scenario has its separate contract. Delete
stops at preparation 21 without skipping its prefix. The Windows MSVC Debug
ALL build and all 482 selected CTests pass without failures or skips in
209.59 seconds, excluding 46 of 528 configured reference-label profiles.
The separate headless Release ALL build and formatting for 1,405 files also
pass. All 43 affected translation units pass 86 strict GCC/Clang checks.
Thirty Linux sanitizer cases pass across the two compilers: 26 public headless
cases and four private Engine/RR CPU-wrapper cases. Full Linux graphical play
remains unqualified. The [testing record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#renderer-attachment-and-image-worker-qualification)
records the Player stack regression, exact scopes and original pixel observer.
Unrestricted World entry, dynamic rendering and gameplay remain unfinished.

The DateFormat owner matches 2,926 JDK17 vectors on Windows and Linux for
English/en_US, UTC/Eastern and UTC years 1967..2099. Other locales, zones and
ranges fail explicitly. The
[observations](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/tests/reference/platform/date_format/README.md)
record the selected JDKs and exact UTF16 scope. Native runtime requires no JVM.
The [World-selection contract](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/world-selection.md)
and [testing record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#world-selection-in-the-default-runtime)
give the focused checks and remaining dependencies.

The [exact World-selection run at `1334db5`](https://github.com/frankischilling/minecraft-c/actions/runs/40813601193)
is terminal: Windows 440/440 pass in 243.78 seconds, Clang 461/461 pass in
370.74 seconds and GCC 460/461 pass in 193.30 seconds. Formatting passes for
1,356 files, with matching checkout trees and zero skips. The fingerprint
regression passes on all three hosts; `client.startup` passes in both Linux
selections. GCC's sole failure is a real
Display creation refusal in the third later-owner constructor profile. Its
cleanup succeeds, but the captured SDL operation/detail was not printed and
the cause remains undiagnosed. A diagnostic-only follow-up prints those fields
without changing assertions or runtime behavior. Both optional constructor
profiles and the additional inventory callback-ownership case pass separately
on Windows in 0.89 seconds. The complete 468-case run had these optional
profiles disabled, so this is not a complete 471-case rerun.

The later [`d71bd94` run](https://github.com/frankischilling/minecraft-c/actions/runs/40815149868)
passes Windows 440/440 in 278.67 seconds and Clang 461/461 in 372.76 seconds.
GCC passes 460/461 in 348.97 seconds, now failing SDK transport at actual
`SDL_InitSubSystem(SDL_INIT_VIDEO)`. The later-owner case passes. All unique
starts/results match, with zero skips, unchanged test-name sets, matching
checkout trees and restored timing caches. Formatting passes for 1,356 files.
The hosted SDL error string is absent; the SDK test now prints it immediately
on refusal while preserving its checks and cleanup.

A private WSL test links pinned SDL3.4.18 with `SDL_X11_SHARED=OFF` and repeats
real video init, hidden-window creation/destruction and quit on Xvfb. Three of
four default-server runs fail: six child processes report `x11 not available`
and one exits on SIGPIPE. The passing default run is retained. Single-process
window repetition and parallel init/quit without windows pass. Changing only
`-noreset` passes all 2,400 window cycles across three fresh servers and twelve
processes. This establishes a reproduced reset failure pattern, while the
historical hosted error strings remain unavailable.

Linux CI now adds `-noreset`, preserving the default 1280 by 1024 screen,
four workers and complete suite. The actual SDK transport test passes its
37 checks in the private sanitized Linux build; an unsupported-driver refusal
verifies the diagnostic without turning failure into success. The
[detailed evidence](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#sdl-initialization-and-xvfb-lifetime)
includes the controls and X.Org flag contract. The exact
[`9d83665` run](https://github.com/frankischilling/minecraft-c/actions/runs/40819123976)
passes Windows 440/GCC 461/Clang 461: all 1,362 selected tests, with zero skips,
matching trees and unchanged test names. Formatting passes for 1,356 files.
Both preceding Linux refusal cases pass. This hosted checkpoint precedes the
source World-loading extension and does not recover the old SDL error strings.

The preceding default source menu passes four focused Windows MSVC Debug CTests:
GuiIngame, texture uploads, source screen events and the native menu loop.
Its 100-frame/32-tick run completes with cleanup and an inspected 854 by 480 capture.
That result does not qualify complete source run/PX/render/shutdown or gameplay.

The preceding startup/menu-initialization source passes all 460 selected CTests without
failures or skips in 207.15 seconds. The selection excludes configured
reference-label profiles. Nine focused cases also pass, including real normal
Session and GL-error startup through the source startup return, statistics and
source-file deletion, and MouseHelper CPU behavior. MouseHelper methods pass
4,225 CPU checks and 91 real-window checks; four consecutive window runs pass.
Formatting checks 1,325 files. A separate headless Release ALL build passes.
These results do not establish Linux qualification, original visual
correspondence, a running dedicated server or a playable session.

The preceding runtime passes all 463 selected Windows CTests, excluding 45 configured
reference-label profiles. Formatting checks 1,341 files and a separate headless
Release ALL build passes.

The first runtime [hosted run at `fab3769`](https://github.com/frankischilling/minecraft-c/actions/runs/40801330270)
stops both Linux builds on signed diagnostic-site conversion before tests.
The corrected transport preserves native `-1` and unsigned source sites.
Strict GCC/Clang syntax checks under WSL and three rebuilt Windows tests pass.

The later [exact `de4290b` run](https://github.com/frankischilling/minecraft-c/actions/runs/40802203908)
is terminal: Windows 435/435 pass in 329.63 seconds, Clang 454/454 pass in 189.45
seconds and GCC 453/454 pass in 339.00 seconds. Formatting passes for 1,341 files.
Unique Start/result pairs match every native selection, with zero skips; all
four checkout trees match that published head. Both Linux effect-upload and
source-event cases pass.

GCC's sole failure is the prelaunch `client.startup` fingerprint guard, whose
old assertion combines regular-file type and a 128 MiB bound. The log contains
no actual mode or size. A larger linked artifact is inferred from the completed
link and resolved path; the original artifact's size was not measured. The
current fix hashes complete executables in 1 MiB chunks with a separate 1 GiB bound,
retains identity/before-after checks, and reports actual type/size on rejection.
The public regression uses an authored sparse 134,217,985-byte regular file,
checks its full SHA256 including the nonzero tail and bounded memory, and
preserves the 128 MiB resource and 16 MiB PNG limits. It passes on Windows and Linux,
normally and under optimized Python. The fix is included in the current
increment; its later hosted result is recorded above.

Published predecessor `3ec9892` passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40796960416):
434 Windows, 452 GCC and 452 Clang tests, 1,338 total, zero failures or skips.
Formatting checks 1,325 files and all tested checkout trees match that head.
The old Clang Display failure below remains undiagnosed despite passing later.

Published source `8288290` has a [failed hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/40792366222).
GCC passes all 452 cases. Clang passes 451 of 452; `client.source_gl_startup_device`
fails during Display creation, and its log does not establish the underlying
cause. Windows stops during compilation on MSVC C4127 for a constant layout
condition. Formatting passes for 1,319 files. Both Linux jobs have 452 unique
Start/result pairs and zero skips; all four tested checkout trees match the
published source. The current source preserves the layout invariants with
compile-time assertions and adds actual Display error details without changing
the failing check. The later `3ec9892` hosted run verifies those test-source changes.

Earlier hosted baseline `5d61f89` passes
[all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40746811719):
1,264 public/JDK cases, with 410 Windows, 427 GCC and 427 Clang cases. None failed
or skipped. Formatting checks 1,220 files. Native jobs check 4,445 current source
bindings across 2,283 distinct files before configuration and retain their
complete test suites. Audited logs contain matching unique Start/Passed pairs;
all four tested merge checkouts have the same complete tree as the published
head. Supplied-original comparisons keep their separate scopes.

That hosted checkpoint uses four CTest workers. A timing-dependent
owned-child fixture was corrected with a real live-inventory handshake; its
supervisor, validation assertions and timeout stay unchanged. The corrected
run retains every baseline case. Its test steps took 346/355/371 seconds on
Windows/GCC/Clang, compared with the earlier two-worker 432/417/273 seconds. These
separate hosted observations include cloud/build variance and do not establish
a general or causal speedup.

The [testing record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md)
keeps this hosted baseline separate from the newer local results.
[Build instructions](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/building.md)
cover prerequisites, resource import and opt-in window/reference profiles.

CI caches CTest timing estimates by platform/compiler and retains four workers
and complete suites. Both Linux jobs in the `8288290` run had cold timing
caches; the successful GCC job saved its estimates. GCC restores estimates in the `3ec9892` run and starts long cases early. Its
test step takes189.20 seconds versus253.61 seconds in the earlier cold run;
source/cloud differences prevent a causal speedup claim.

## Earlier checkpoints

The preceding resource-startup increment passed 460 selected CTests without
failures or skips, including real startup windows, resource HTTP/XML and source
menu controls. The selection excludes configured reference-label profiles.
Formatting checked 1,319 files. A separate headless Release ALL build passed.
That local result did not establish Linux qualification.

An earlier startup-tail source has focused local coverage of 47 selected
Windows cases. Nine Core output cases retain their earlier Windows source and
test-header binding. Clang 18 and GCC 13 each pass 41 CPU/protocol and twelve
real-device cases, 53 per compiler, with ASan, UBSan and leak detection. Fresh
Windows normal Session and real-GL-error startup profiles pass 103 and 109
checks. At that source, startup reached the second GL diagnostic at 466 and
stopped before `cx` allocation at 470; the last App publication was MouseHelper
`C380`.

That earlier Release headless build completed all 372 build steps and linked the
actual `mc_region_inspect` utility, with `MC_BUILD_CLIENT`,
`MC_BUILD_CLIENT_SOUND`, `MC_BUILD_CLIENT_AUDIO` and `BUILD_TESTING` disabled.
No runtime tests ran in that graph. Utility linkage does not qualify server
behavior. The focused client cases do not establish a complete local suite,
Linux default-directory/Session startup, original-JVM or visual correspondence,
World entry or a playable client.

Earlier hosted checkpoint `671c003` passes [all four jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40639702371):
1,226 public/JDK cases, with 398 Windows and 414 per Linux compiler. Formatting
covers 1,164 files. The Font cleanup correction and preceding failures remain
in the testing record.

Earlier focused native coverage includes nineteen Windows loading-screen drawing
profiles with 888 checks and nine Windows startup profiles with 173,090 checks
across twelve actual Apps. At that source, startup reached EntityRenderer and
RenderManager construction, then stopped before statistics at offset 324. A combined
source snapshot also passes 29 selected CTests on both sanitized Clang and GCC
builds and links the native client. These selected runs do not establish a
playable session. The separate SaveHandler metadata/session cohort passes 27
selected tests per Linux compiler, with native Windows coverage recorded in
the [test record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md).

An earlier statistics/callback/logo/input composition reaches Controllers383
on the genuine Windows Session path (92 checks). Its Windows qualification
retains 26 actual CTests and two direct profiles over separately recorded
source phases. Clang and GCC each build the client and pass 56 selected CPU
plus six real graphics cases; the GCC source includes the later strict-warning
correction. A separate headless encoder scope passes fifteen selected cases
per compiler, including 91 new checks. These are focused native results;
World entry and a connected playable session remain unfinished.

An earlier normal-startup graph builds ALL on MSVC, Clang and GCC. Windows
passes 67 distinct selected CTests; Clang and GCC each pass 74 distinct cases
across 81 executions. None failed or skipped. This focused scope retains
774 constructor and 196,715 array/class checks and is separate from the
preceding hosted matrix. A real Windows startup process exited zero with
166 assertions, but its aggregate window qualification stopped afterward on
capacity and still has a reader grammar gap; six modes remain unrun.
[Client startup](Startup) links the exact scope and remaining work.

The earlier startup/resource cohort retains its separate 48 focused local
checks per compiler. Neither selected matrix establishes a playable session.

The preceding 1,885-file Timer, Minecraft class/worker, rendering and World/Player
cohort passed 1,163 local CTests: 393 Windows MSVC Debug cases and 385 cases on each
sanitized Clang/GCC Debug build with leak detection. Every preceding 389/381/381
case remained enabled, with no skip or failure. All profiles exercised real
OpenGL startup, title and World inspection. Formatting passed for 936 C/header
files; that cohort had 1,643 non-Markdown inputs.
Source and all products remained unchanged; all 283 Windows executables retained
their default 1 MiB stack. Documentation updates preserve pinned inputs.

The [test record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md) separates the complete matrix from
individual operation profiles:

| Operation | Scoped evidence |
| --- | --- |
| Standalone App and array owners | 774 constructor and 196,715 array/class checks per compiler in the focused local scope; public constructor/array controls also run in hosted CI |
| Resource lookup observations | Three native compilers pass six selected CTests plus eleven profiles each; one retained Windows CPU default original attempt matches seven rows after independent read-only admission. The initial refusal remains retained. Hosted `37dc83f` compiles the probes and passes four pure checks per compiler; original ZIP/static/GL and normal startup remain outside these results |
| Ordered Timer | 1,267 constructor checks per compiler, existing arithmetic/clock controls; separate original eight-rate/ten-field qualification |
| Minecraft class and kg worker | 225 native checks and 70 normal/optimized controls per compiler; five original class/worker projections on prepared receivers, no instance-constructor claim |
| RenderEngine | 8,333 CPU/223 device/55 separate trace checks; 19 normal/optimized controls; fresh original 4,096-pixel/ten-glyph comparisons on both hosts and ten original GL rows on Windows |
| Biped construction | 4,381 checks/435 allocation prefixes; 128 normal/optimized driver controls and 838 fresh original records per compiler |
| LocalPlayer NBT and first-Player metadata | 490 NBT, 110 coordinate, nine diagnostic and 169 publication checks per compiler; 33 original cases and 1,302 normal tags. Fresh Windows originals, retained Windows observations for current Linux executables; separate 37-record wake prefix contains 33 tags, with full wake unfinished |
| Lava CPU animation | 132,659 native checks per compiler; fresh Windows/Linux originals match all 348 records across 23 cases and 31 calls |
| Singleplayer controller | 230 normal and 256 allocator checks per compiler; twenty original records per target, with fresh original execution on Windows |
| World Entity/TileEntity updates | 881 native checks and 54 exact original records per compiler |
| Weather method | 473 native checks, unchanged 8,565-check Info regression and 68 exact original records per compiler |
| Player spawn/reset | 270 native checks and 273 allocator checks; Windows compares 42 reset records and 36 position vectors |
| Selected camera | 438 native checks and 1,198 callback checks per profile; declared Windows original matrix comparison |
| Pickup particle and CPU manager | 4,571 native checks; 71 exact original records with 4,592 paired checks |
| Manager ownership | 12,095 native checks |
| Complete-App pickup/lifetime | 82 native checks |
| Active Player/Input/allocation | 678 active, 1,222 Input and 247 allocator checks |
| Active animation arithmetic | 8,676 JDK atan2 results |
| Water animation | 103,098 native checks and the separate exact original array/RGBA comparison |
| Item tick | 1,089 native checks and 70 original records: 37 states, 33 complete calls and four prefixes |

Earlier isolated profiles retain their own coherent products. The genuine
active-App original profile retains its Windows LWJGL scope. These component
comparisons do not establish a connected World gameplay loop or original visual
parity. Native startup and drawing results above keep their separate scopes. See [active Player ticking](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/player-active-tick.md),
[pickup/effects](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/client/particles.md) and [Item ticking](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/entity/item-tick.md).

The preceding published `4a6b805`
[hosted validation](https://github.com/frankischilling/minecraft-c/actions/runs/40464703757)
passed all four jobs and 1,055 public/JDK cases: 345 Windows and 355 per Linux
compiler. All 1,043 preceding cases remained. All four checkout trees matched
the reviewed `c3c7e45cb8b9b94d86078cea1dd8ac41289c0315` tree. Formatting checks
936 C/header files, controller mirrors and 556 positive/2,011 negative lifecycle
controls passed per platform. Its original-archive comparisons retain their local
scope. Current owner and gameplay limits are in
[development status](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/status.md).

At `4a6b805`, CI ran two CTests concurrently and allowed four parallel Windows
build jobs. In that run, both Linux jobs restored 11,318,434 cache bytes and downloaded no
additional package archives from the required 11.4 MB. Dependency installation
took eleven/twelve seconds; each package-index update still fetched 12.6 MB.
All compiler, sanitizer, graphics,
formatting and controller checks remained enabled. These observations do not
establish a controlled whole-run speedup. The earlier
[scheduling comparison](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#continuous-integration-scheduling)
retains its separate measurements.

Build with C17, CMake 3.24+ and Python 3.10+. Client audio also needs a C++20
compiler for OpenAL Soft; project-owned runtime remains C17. Ordinary native
public tests require neither Java nor original archives. Follow
[building](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/building.md) for Windows/Linux tools, offline overrides and
separate build directories.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Optional reference tests require the locally supplied, verified archives and
the dependencies declared by each profile. Missing prerequisites do not count
as parity passes. The [parity matrix](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/parity.md) and
[development status](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/status.md) describe the remaining acceptance work.

<a id="normal-generation-checks"></a>

The [former build page](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/history/wiki-builds.md), including its
[normal-generation checks](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/history/wiki-builds.md#normal-generation-checks),
retains older commands, counts and their original scope. Current reproduction
commands and finite comparison limits are in the [test record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md).

## Lava wake comparison

Two fresh unchanged-original VMs agree on 29 fixed Lava mixing/fizz profiles.
The independent Java-free model checks exact callback/Random prefixes, rounded
sound/particle parameters, Chunk planes, height/light effects and scheduling.
Original-reader corruption tests pass six groups with ordinary Python and
`-O`; native-reader tests pass eight groups, including exact before-state and
duplicate-field checks. Native FP and descendant-scope controls have their own
qualification. Reproduction and regression results are in the
[test record](https://github.com/frankischilling/minecraft-c/blob/feature/normal-population/docs/testing.md#lava-mixing-during-player-wake).

The full Windows MSVC Release suite passes 1,246 tests without skips; focused
Linux Clang ASan/UBSan/leak detection passes 112. Strict GCC compilation passes
the fixture and three changed runtime units. Each host pairs 9,811 selected
original scalars plus 748 from supported controls. The preceding fluid body
fails all 29 Lava regressions in isolation; restoring the candidate passes.
Fresh monitor-2 Bed and Arrow/Pig scenes pass independent save readback, six
inspected captures and complete window cleanup. These results qualify neither
unrestricted play nor a measured FPS gain.
