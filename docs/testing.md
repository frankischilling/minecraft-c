# Test scope and reproduction

## Cold title frames

The single-player checks wait for the original Timer to return real ticks
before entering the World list. A long gap between frames can reset the
Timer. In a Linux Release test, 1.25-second delays before the first five
frames reproduced the startup timeout. The old check saw four frames and
zero ticks in 5.22 seconds. With the longer cold-start budget, the same
client completed the blocked-Door scene and 752 checks. Both runs used the
normal clock and the same imported assets.

## Population fixture validation time

The Windows profile of `tools.population_persistence` recorded about ten
million calls to a generic integer validator while scanning queued bounds.
The queue loop now checks the type and range directly. The JSON comparator
also handles equal integers in a list without recursing for each element.
The corruption tests still check signed 32-bit limits, exact JSON types,
and the location of the first mismatch.

Three alternating local Windows pairs ran all 24 tests with fresh Python
processes. Median elapsed time went from 21.04 to 19.60 seconds, with a
decrease in all three pairs. This timing covers one suite on one machine.

`tools.population_named_data` compares validated class names directly when an
object identity repeats. A conflict still reports the expected and actual class
names through the existing comparator. Two alternating Windows pairs ran all
28 tests in fresh Python 3.14.3 processes. Median wall time fell from 22.77 to
21.57 seconds, with both pairs faster. All 28 tests also passed under `-O`.

Dedicated replay also compares complete state graphs across no-op boundaries.
It now copies only the outer dictionaries before removing their `ordinal`
fields. The comparison still checks every nested value and leaves both inputs
intact. Six alternating Windows pairs timed the copy, field removal and
comparison on the same stored boundary. The median fell from 156.03 to
4.55 ms per pair of graphs. The replay suite still checks the full boundary
sequence and eight corruption cases.

## Native object identity and Tile collections

The [identity contract](reference/object-identity.md) separates native startup,
lazy object/Class hashing, typed Tile Sets and the actual DK collection joins.
Public controls are `core.java_object_identity`, `world.tile_identity_set`,
`client.tile_entity_renderer_identity` and `client.chunk_tile_eligibility`.
The Class consumer/collision control passes 299 checks. The final affected
selections pass six Windows, nine GCC and twelve Clang tests; both Linux
selections enable ASan, UBSan and leak detection.

At `2543f72e`, the full MSVC Release build and all 1,372 Windows CTests pass in 539.74
seconds. Every one of the 1,369 preceding names remains plus the three new
identity controls, with unique complete inventory/log/JUnit and Start/completion
joins and no skips or unrun tests. All 6,544 public files and 684 executables/DLLs
remain unchanged through the sweep. Formatting checks 2,515 files. Subsequent
documentation, LF normalization and admission updates leave runtime and native
C harness bytes unchanged.

Fresh serial monitor-2 Piston, Furnace and dense-Chest runs pass 964, 9,540 and
1,016 checks through ordinary save/reselection and checked window cleanup.
Selected inputs and imported assets remain unchanged. Eight final gameplay
images were visually inspected, separately from automated PNG checks. These
are finite native scenarios; original pixels, sustained play and FPS remain
unqualified. The [Integer workload](performance/integer-sets.md) reports mixed
costs and retains its unresolved dispersed-operation regression.

The subsequent MSVC compatibility guard surrounds only the Tile Set snapshot's
standard flexible-array declaration. A strict local Debug build and Tile Set
controls pass. After removing line markers and diagnostic pragmas, local MSVC's
preprocessed C is unchanged; GCC and Clang output is byte-identical. A separate
authored unused-parameter canary still fails under `/W4 /WX` with C4100/C2220.
The older hosted compiler's original C4200 build failure remains unqualified;
its new exact-head build and tests are checked separately.

## Piston activation and drawing

The [activation contract](world/pistons.md) and
[renderer contract](client/piston-rendering.md) separate native gameplay,
original direct-body comparisons and actual monitor-2 SDK frames. CPU tests
are `world.piston_gameplay`, `world.piston_reference`, `world.piston_mobility`,
`client.piston_blocks` and `client.piston_draw_gates`. The three original packets have independent normal
and optimized Python controls; they require no original JAR or assets in CI.

`world.piston_reference` compares six real native activation sequences with
the two-mode original packet. It hashes raw native array planes independently,
checks callback/list/Tile state, retains differing entropy, and reports raw
Chunk Map orders separately from the keyed-membership comparison.

The direct GL comparison runs all 27 original profiles against native active
vertex words and retained state. Its lighting-buffer NULL control is a
separate authored native failure, not an original observation:

```text
python -B tests/tools/client/test_piston_geometry.py --executable PATH_TO_mc_test_piston_draw_geometry --assets IMPORTED_ASSETS --artifacts NEW_DIRECTORY
```

The ordinary SDK fixture uses only saved stable Blocks before bootstrap:

```text
python -B tests/client/test_piston_sdk.py --profile empty-front --executable PATH_TO_mc_test_piston_sdk --assets IMPORTED_ASSETS --artifacts NEW_DIRECTORY
python -B tests/client/test_piston_sdk.py --profile pushed-stone --executable PATH_TO_mc_test_piston_sdk --assets IMPORTED_ASSETS --artifacts NEW_DIRECTORY
```

Run these processes serially on physical monitor2. Empty-front requires real
transient HY draws, settled extension/retraction, normal save/reselection,
six fresh images including the inherited held-Dirt capture, and closed
windows. Pushed-Stone now also passes through two World-created moving Tiles,
their drawing, settled extension/retraction and ordinary save/reselection.
The earlier failed DK Set-order prefix remains in its historical capture.
The runners retain raw streams and failed attempts, guard source/products/
assets, and never seed the Timer or repair a source outcome to obtain a frame.
The [sanitized capture record](../tests/benchmarks/piston_windows.json) binds
the final 27-case geometry comparison, six-scenario activation replay, 951-check
empty-front SDK pass and separate pushed-Stone failure. All six successful SDK
images were visually inspected; that review remains separate from PNG checks
and supplies no original pixel comparison. The later
[identity integration](reference/object-identity.md) has its own native controls
and monitor-2 result; it does not rewrite that frozen record.

The full MSVC Release build and all 1,369 Windows CTests pass in 462.59 seconds.
The exact seventeen additions retain all 1,352 preceding names, with complete
unique inventory/log/JUnit and Start/completion joins and no skips or unrun
tests. All 6,528 public files and 682 executables/DLLs stay unchanged through
the sweep. GCC 15.2 and Clang 21.1.8 pass nineteen and twenty-two selected
Debug tests in 85.07 and 90.77 seconds with ASan, UBSan and leak detection.
These are selected local Linux results. Formatting checks 2,503 files.
Later validation annotations and current admission fingerprints do not
requalify historical scene captures or change runtime/native harness bytes.

## MobSpawner ticks

The [Spawner contract](world/spawner-tick.md) separates the original direct
Tile tick observations, seeded native World-loop controls and monitor-2 SDK
processes. Each compiler passes 518 Spawner and 277 Living-effect checks.
The original packet has 69 corruption controls; the native transport has
sixteen negative controls, both exercised with ordinary and optimized Python.

At `c1edfca2`, the complete MSVC Release build and all 1,352 Windows tests pass in 448.92
seconds with unique complete inventory/log/JUnit joins and no skipped or
unrun tests. Every preceding name remains plus exactly seven additions.
The eight-test affected selection passes on sanitized GCC and Clang in
9.11 and 9.07 seconds; these are not full local Linux suite results.

Portable native tests are `world.spawner_tick` and
`entity.living_spawn_effect`. The SDK target is `mc_test_spawner_tick_frame`:

```text
python -B tests/client/test_spawner_tick.py --executable PATH_TO_EXE --assets ASSETS --artifacts NEW_DIRECTORY --profile countdown
python -B tests/client/test_spawner_tick.py --executable PATH_TO_EXE --assets ASSETS --artifacts NEW_DIRECTORY --profile success
python -B tests/client/test_spawner_tick.py --executable PATH_TO_EXE --assets ASSETS --artifacts NEW_DIRECTORY --profile failure
```

Run desktop profiles serially on physical monitor2. Success independently
decodes saved regions and matches imported records only in witnessed-loaded
Chunks, preserving the complete disk inventory separately. The failure profile
requires one exact expected diagnostic and checks that App cleanup ends the
retained child without restoring source fields or removing the published Pig.
The [sanitized record](../tests/benchmarks/spawner_tick_windows.json) retains
the finite input, product, image and receipt bindings. It supplies no original
graphics, full-game or performance qualification.

## Native focus capture

The [Windows focus trace](testing/native-focus-trace.md) observes real native
window delivery before and after the current-thread window procedures, plus
actually reached save/title focus operations. It is opt-in and changes no
production focus policy. A fresh compile/archive/link receipt binds the
instrumented fixture and generated SDL correction to the tested executable.
Thirty-five traced and twenty untraced monitor-2 cycles pass without reproducing
the earlier Canvas/native-foreground/SDL-null symptom. Cause remains unresolved.

## Fire reader cost

The [Fire reader measurement](testing/fire-reader-cost.md) isolates repeated
Python byte scanning in synthetic transport preparation. A stdlib regex keeps
all ten tests, 143 subtests and 71 positive transport comparisons. Four paired
Windows CLI comparisons show lower elapsed time in both normal and optimized
Python. The record qualifies that tool workload; native replay and gameplay
performance retain their own measurements.

## Provider cache scopes and owner rebinding

The [scope contract and measurements](performance/provider-cache-scopes.md)
cover source-owned resident GET acceleration, construction-bound cache exports
and scope closure after the Source provider field changes. The public
`world.source_owned_cache` driver now runs sixteen genuine source-World modes.
New cases check nullable and second-provider bindings, actual progress-callback
rebinding, nested live-map publication/compaction/replacement, atomic capacity
refusal, and nonselected corruption surviving until outer validation fails.

A final shared test object runs 32 fresh processes against authentic old and
candidate libraries. All thirteen retained modes have byte-identical old/new
stdout; the three old owner modes fail their expected semantic guards. Every
candidate mode passes. A previous independent owner-null proof retains its
183-check positive and 34-check candidate controls. Captures distinguish these
checked old failures from a timeout, crash or malformed process.

Clang 18 Debug under Linux passes twelve focused tests in 16.92 seconds with
ASan, UBSan and leak detection. They cover source ownership/saving/progress,
provider generation/activation/maintenance, queries, acquisition, lifecycle and
pending state. Three changed C units compile under strict GCC13. The new
benchmark also compiles separately under strict GCC13 with 857 source/helper
inputs unchanged. The isolated Linux build's 855,681,851 bytes are removed
after archiving source/product hashes, test captures and cleanup receipts.

The public benchmark runner's normal and optimized Python controls check
transport completion, semantic flags/checksums and authored-file continuity,
including all 256 sparse Chunk records. A native eight-resident depth-two
smoke passes every runner guard. The larger balanced cohort and four native
monitor-2 intervals retain their separate [fixed-work](../tests/benchmarks/provider_cache_scope_windows.json)
and [frame](../tests/benchmarks/provider_cache_scope_frames_windows.json) records.

```sh
ctest --test-dir build --output-on-failure -R 'source_owned_cache|provider_cache_scope'
```

The [Ore reader fixture change](performance/reference-readers.md#redstone-ore-fixture-construction)
also retains all 67 original-derived transports and all ten corruption-test
methods. Its parser, model and 180-second watchdog remain unchanged. This
increment makes native cache and ownership claims; the earlier original-game
packets retain their own finite comparison scopes.

The complete native Windows MSVC Release build succeeds. All 1,268 tests pass
in 460.51 seconds, with unique JUnit names, no failures or skips, and all 6,232
frozen source inputs unchanged throughout the suite. Both previously timed-out
Ore controls pass in this run, taking 11.78 and 12.21 seconds. Final result
prose and its current documentation bindings are updated after the suite;
runtime, fixture, runner and finite measurement bytes remain unchanged.

## Sapling and Tall Grass during Player wake

Two fresh unchanged-original JDK17 interpreters agree on eight prepared wake
profiles, including support, publication exceptions, a second Seed-producing
seed and no Item. The [packet](../tests/reference/entity/sapling_tall_grass_wake/README.md)
binds 34 original classes and the actual inherited/overridden methods. Its
complete bounded captures retain unchanged inputs, helpers and class bindings.
No original game class or light getter is replaced.

Each native host matches 379 selected original values across all eight cases.
Fifteen direct modes also check scope refusal, missing Math, later removal
exceptions and no-Item continuation without Math. Receipts require actual wake
entry at GS35; normal and optimized readers each refuse 24 malformed inputs.
Running the same fifteen cases with the preceding four production files fails
every case before the retained plant work. Restoring the implementation passes
all nineteen initial native/reader tests. The failed baseline remains retained.

Seven additional real Arrow hits exercise both plant families' normal,
publication-exception and removal-exception routes, plus Tall Grass without an
Item. They check actual sleep entry, virtual drops, independent LCG progress
and complete World/Player/Arrow Random fields. Four interrupted cases preserve
all five native unwind snapshots without replaying callbacks or draws. Their
normal and optimized receipt controls each reject 37 corruptions. These native
Arrow controls are separate from the original packet's selected wake comparison.

The complete Windows MSVC Release client suite passes 1,214 tests in 608.16
seconds. Linux Clang 18.1.8 Debug passes all 1,066 headless tests in 429.83
seconds with ASan, UBSan and leak detection. Both use the same 6,114-file source
snapshot; JUnit names are unique, every status is run, and no tests fail, skip
or remain disabled. Display tests are off in these full cohorts; the loaded
Windows scenes below are separate qualifications.

Those full runs precede a fixture-only GCC correction. The
[preceding hosted GCC build](https://github.com/frankischilling/minecraft-c/actions/runs/43110935722/job/130826446107)
fails before testing because the imported fluid fixture's `child` typedef
collides with an inline acquisition helper local under `-Wshadow -Werror`.
An actual GCC13 sanitizer compilation reproduces that exact error. Renaming
the fixture type to `fluid_chunk`, including both dependent zero initializers,
keeps all warning flags and runtime statements intact. Both failing source
units and the optional random-block benchmark then compile under the same
strict GCC13 sanitizer flags. This is compile evidence, not GCC runtime credit.

After rebuilding all affected native targets, each host passes the same 87
selected tests: Windows in 13.05 seconds and sanitized Linux in 37.63 seconds.
They include all eighty wake/Arrow/reader cases plus fluids, falling, snow,
random Blocks and both plant-lifecycle routes. The only later changes are
documentation and their declared source bindings. The status page now keeps
current work separate from [earlier checkpoints](history/status-checkpoints.md);
all 192 historical relative link targets remain unchanged.

Fresh monitor-2 scenes pass 1,423 Bed and 406 Arrow/Pig checks. Bed completes 105
World ticks from sleep input to dawn; independent saved NBT has Time 24011,
health 20, cleared occupancy, one Bed Item and spawn `(0,64,3)`. Arrow/Pig saves
health 6 and no Arrow after actual SDK pause/save. Both preserve all 2,401
source/product inputs and 413 assets; those exact inputs still match after
the fixture correction. Six images are inspected and native windows are gone.
These are prepared loaded scenes. Graphical sleeping-Player damage,
unrestricted play, broader plant metadata/growth, original audiovisual equality
and measured FPS remain unqualified.

## Flower survival and removal during Player wake

Two fresh unchanged-original interpreters agree on supported Grass, unsupported
Air and the Item-observer exception. The [packet](../tests/reference/entity/flower_wake/README.md)
binds 32 classes and eighteen selected method bodies. The original light query
uses literal zero subtraction; World field `f` remains a separate recorded
input. Bright real sky changes the defining Chunk class's shared sky-seen flag.
No original light or sky getter is replaced.

The first native Windows selection passes seven Flower cases and fifteen
preceding Torch/Ladder cases. The hidden-sky case stops at a real range
notification missing from the fixture observer. Adding the exact callback
checks `(7,64,8)` through `(7,65,8)`, one prior cell notification, one published
Item, sleeping timer 37, and height 65 before its store. The rebuilt selection
then passes all 23 tests in 1.25 seconds. Three native calls match 34 supported,
57 unsupported and 49 publication-exception values with empty stderr and
checked cleanup. Low-light controls remain separate from that bright original
projection.

Seven actual query controls cover cold acquisition with an outstanding
descendant, an actual Source exception and both together; conditional sky
visibility with asymmetric height indices; negative Y before acquisition; and
a separate defining class's shared sky flag. The first Source-only call
returns genuine IO with its outer token restored, but a later continuation
lease probe incorrectly turns the retained FAILED phase into native refusal.
Private diagnostics preserve all 31 linked libraries and identify that exact
first failed predicate. Successful returns now perform the exact token/lease
checks; failed lower calls preserve their already captured raw/native channels
without probing another continuation lease. The unchanged seven-mode fixture
then passes, alongside all 23 direct cases: 26 Windows tests in 2.70 seconds.

A first Linux copy overlaps the reference packet's wording refresh and fails
three closed-envelope checks. Copying the completed frozen packet passes all
26 selected tests without another C change. With the Source-failure correction
and query controls, sanitized Linux passes 31 tests in 7.92 seconds, including
both packet modes and the three support controls. Three further real cold
sky-query cases use negative Y: plant light returns zero before acquisition,
then conditional sky visibility reaches the saved Item and the same failure
combinations. All ten native query modes pass on Windows; normal and optimized
readers reject 24 malformed receipts. MSVC first rejects two signed literal
comparisons in the new fixture; explicit unsigned literals preserve their
values and assertions and compile cleanly.

Three real Arrow cases enter sleep, then exercise normal Flower removal and
both publication and later cell-observer exceptions. They preserve the actual
input light planes, selected Arrow operands, committed cell/Item/Player prefix
and all three full Random states through five native unwind phases. The
normal case finishes wake before four damage. The final focused Windows
selection passes all 47 tests in 5.41 seconds, including all earlier Arrow,
Torch and Ladder cases and both packet modes.

The first full Windows suite passes 1,191 of 1,192 tests in 609.24 seconds.
Minecart storage stops before native entry: its capture guard permits only
direct `.local` children, while the build is nested beneath that directory.
The same driver and executable pass with the admitted parent: 335 native
checks, fourteen source cases and 314 independent disk checks. CMake now routes
only builds nested beneath the source `.local` to that direct parent. The
guard remains unchanged. The first sanitized Linux full suite passes all
1,038 tests in 474.40 seconds; its external build parent already satisfies
the contract. The correction and eight source-binding files are admitted
separately; every game, fixture and original-packet byte remains unchanged.

Both complete suites then pass against the requalified 6,106-file freeze:
Windows MSVC Release passes all 1,192 tests in 531.31 seconds, and Linux
Clang 18.1.8 Debug passes all 1,038 in 519.99 seconds with ASan, UBSan and leak
detection. Each preserves every preceding name and adds exactly sixteen,
without duplicates, skips or unrun cases. Each host matches all 140 selected
original values with empty native stderr and checked cleanup. All 2,382 C
files and fragments pass pinned formatting; all eight changed C units compile
as actual strict GCC 13 sanitizer objects. Wider constructor entropy, Gaussian
caches, Chunk planes and original stacks retain the packet's unpaired limits.

Final compiled monitor-2 scenes pass 2,489 Bed and 452 Arrow/Pig checks. Bed
records 100 completed World ticks from input to dawn. Arrow/Pig preserves the
exact live cohort, observes Pig health six and no Arrow, then performs SDK
pause/save. Full independent save readback and native window cleanup pass.
Each scene retains 2,401 source/product inputs and all 413 assets unchanged;
all six images are inspected. These are separate graphical regressions from
the prepared Flower damage cases. Earlier focus and scene failures remain
recorded; unrestricted play, general focus reliability, graphical damage wake,
original audiovisual equality and measured FPS remain unqualified.

Final publication controls pass 68 tests on Windows in 29.97 seconds and 66
on sanitized Linux in 16.97 seconds, including the actual Minecart storage
driver. Only five result pages and their source table change after full
qualification. Game, fixture and original-packet bytes remain preserved.

## Torch removal during Player wake and loaded-scene fixtures

The first actual Torch wake clears occupancy, then reaches the explicit owned
neighbor refusal. Its checked cleanup preserves the Torch and sleep. The shared
neighbor/survival/can-place/floor join then passes normal wake, supported
attachment, publication exception, later cell-observer exception, independent
scope and missing Math. Separate no-support cases take the early survival
removal, including both exceptions.

Two fresh unchanged-original interpreters agree on the prepared normal and
publication-exception calls. The [packet](../tests/reference/entity/torch_wake/README.md)
binds 31 original classes and all four reached Torch method bodies. Native
comparison selects 54 normal-return and 46 exception values, including actual
west/floor cells, the publication snapshot and callback order. Wider state,
constructor entropy, Gaussian caches and Java stacks remain unpaired. Normal
and optimized Python reject 41 finite mutations, 40 provenance mutations and
four malformed JSON inputs.

Three real Arrow cases enter sleep through the actual method and exercise a
successful hit, publication exception and later cell-observer exception. Each
interrupted case preserves its committed prefix through native unwind without
another callback, Item insertion or Random draw. The first Windows focus passes
29 tests, including the preceding Ladder and Arrow cases and the 193-row legacy
Torch replay. Sanitized Clang passes the same selection plus both packet modes:
31 tests in 10.37 seconds. These focused results precede final qualification.

Cold-support controls also enter nested `vm.a:22`, `vm.i:6`, `vm.b:6` with an
actual saved Item, outstanding descendant and optional real observer exception.
The raw result remains independent of canonical native refusal while support
detail stays unprojected. Reintroducing only the old unconditional nested
projection erases the genuine World cause in both cases. Restoring the exact
correct source passes the four actual Ladder/Torch processes and both parser
modes. This is an executed diagnostic regression, not a synthesized status.

Two private monitor-2 opportunities reproduce the Arrow/Pig scene's sticky
validity failure. Both reject two extra live Entities, with valid focus,
namespace, World and subject identities. The second reads an actual Chicken
and Sheep beyond the authored Chunk border. The first extra-literal Squid
mapping remains an inference. Candidate spawn positions can move by four
cumulative `nextInt(6)-nextInt(6)` differences, extending block coordinates to
`[-148,163]`. The corrected builder supplies all 441 Chunks in `[-10,10]` before
bootstrap and verifies every input plane and saved halo. The runtime predicates
remain unchanged. The first corrected scene passes 457 checks through SDK
pause/save and independent readback; all three images are inspected. Twenty-four
fixture corruptions are rejected in both Python modes, including the old
289-Chunk input and damaged halo records. Other builders retain their default.

A separate Bed diagnostic adds two real delayed rendered frames before its
watch begins. The Player reaches timer 23 before the watch, then correctly
wakes 77 ticks later at timer 100. Only the watch's demand for 90 more ticks
fails; all seventeen other dawn predicates pass. World field `f` is sky
subtraction, not World time. This establishes a measurement-window defect;
it does not identify the earlier opportunity whose failed conjunct was not
captured. The corrected fixture captures completed World ticks immediately
before the SDK sleep input, preserving the threshold and all other checks.
The same two-delay stress then passes with 101 World ticks from that boundary,
complete save/readback and cleanup. Normal and optimized readers reject short,
malformed and old ambiguous receipts.

The final full Windows MSVC Release client suite passes all 1,176 tests in
628.24 seconds. Linux Clang 18.1.8 Debug passes all 1,022 headless tests in
472.53 seconds with ASan, UBSan and leak detection. Both retain every previous
test name and add exactly fourteen, without duplicate, skipped or unrun cases.
Each host matches all 100 selected original values with empty native stderr
and checked cleanup. All 6,093 frozen public inputs remain unchanged during
these runs. Pinned clang-format 18.1.3 accepts all 2,379 C files and fragments.
GCC 13.4 also compiles the five changed non-graphical C units as actual strict
sanitizer objects; hosted results remain a separate qualification.

The final compiled Windows Bed scene passes 2,424 checks on monitor 2. It
records 100 completed World ticks from input to dawn, performs full save and
independent readback, and closes both native windows. All three images are
inspected. A final Arrow/Pig opportunity stops before World load: Remote
Desktop owns the foreground while SDL reports no keyboard focus, and the
existing focus assertion refuses to continue. That failed opportunity remains
separate from the earlier 457-check corrected-halo pass. Source, native
products and all 413 assets retain their recorded hashes in both final
opportunities. General focus reliability, graphical sleeping-Player damage,
unrestricted play, original audiovisual equality and measured FPS remain open.

Final publication controls pass 51 tests on Windows in 30.89 seconds and 49
on sanitized Linux in 13.38 seconds. Only result documentation and its source
table change after full runtime qualification. The earlier corrected Arrow
pass predates the full rebuild and the final Bed/mixed-support fixture
refinements; it retains its own product and input hashes.

## Ladder drop during Player wake

The initial real wake reaches the explicit owned Ladder refusal after head
occupancy clears. Connecting the existing Ladder body passes normal wake,
Item-observer exception, unrelated scope, missing Math, later cell-observer
exception and supported-Ladder controls. The supported case preserves the
Ladder and both Random seeds without publishing an Item.

Two fresh original interpreters agree on normal wake and publication exception.
The [packet](../tests/reference/entity/ladder_wake/README.md) binds 31 original
classes and eleven selected Code bodies, including the 139-byte Ladder method.
Native comparison selects 50 normal-return and 42 exception values. It checks
the actual publication cell snapshot, ordered callbacks, Player state, World
and Player seeds and selected Item fields. Twenty damaged observations and
three malformed JSON transports are rejected in normal and optimized Python.

Three real Arrow cases enter sleep, hit the actual sleeping bounds above the
Bed, then exercise return, Item-observer exception and later cell-observer
exception. All ten Arrow/Player cases pass the focused Windows run. Each failed
case preserves its actual committed prefix through diagnostic capture, hurt
close, cleanup and quiescence, without replaying Source work.

The new cold-support control loads a saved Item while checking a boundary
Ladder. A genuine descendant scope makes checked close fail; a second mode
also returns an actual observer exception. The retained raw return stays
independent of the canonical native refusal. Reintroducing only the old empty
detail projection makes the actual wrapper report raw OK instead of BUSY.
Restoring the native-stop guard passes the same process. All three Windows
support/controller tests pass; eleven malformed receipts are rejected in each
Python mode. This is an executed regression, not a synthesized error record.

The complete Windows MSVC Release client suite passes all 1,162 tests in
560.92 seconds. Linux Clang 18.1.8 Debug passes all 1,008 headless tests in
480.82 seconds with ASan, UBSan and leak detection. Both preserve every preceding
test name and add exactly fourteen, with no skipped or unrun cases. Each host
matches all 92 selected original values with empty native stderr and checked
cleanup. The freeze binds 6,085 public files; all 2,379 C files and fragments
pass clang-format 18.1.3.

The first monitor-2 Bed opportunity reaches sleep, then fails its aggregate
dawn assertion. Its captured state does not isolate which conjunct failed.
A separate diagnostic executable reports every dawn value and passes 1,726
checks. After both host sweeps finish, the unchanged qualified executable
passes 2,407 placement/sleep/dawn/save checks in an isolated repeat. The failed
opportunity stays failed; neither later pass establishes general scene
reliability or identifies its cause.

The rebuilt monitor-2 Arrow/Pig scene passes 423 checks through actual damage,
SDK pause/save, independent NBT readback and window cleanup. All six final
Bed and Arrow images are inspected. Each final scene binds 2,397 unchanged
source/product inputs. These cover ordinary wake and awake-Pig damage, not
graphical sleeping-Player Arrow damage, original audiovisual equality or FPS.

The hosted GCC 13.3 build of `454162f7` stops before tests at two sign-conversion
warnings in the new support fixture's nibble assertions. Local GCC 13.4 reproduces
them while compiling the actual sanitizer object; syntax-only probes do not.
Explicitly widening each unsigned byte before its shift preserves both masks
and assertions. The same strict object compile then passes. Rebuilt Windows
and sanitized Clang each pass all three support/controller tests in 1.39 and
1.66 seconds respectively. These are follow-up fixture checks; the complete
sweeps above retain their earlier checkpoint scope.

After the fixture-only adjustment, another monitor-2 Bed run passes 2,394
checks and all three images are inspected. Its Arrow/Pig repeat fails the
scene-validity assertion before a hit receipt. That failed opportunity remains
separate from the earlier 423-check pass. No gameplay code changes between
these opportunities, and neither repeat establishes general scene reliability.

## Orphan Bed foot drop during Player wake

The first owned foot test stops after both cell changes at the explicit Bed
drop frontier. The shared drop join then passes normal return, actual Item
observer exception, callback scope drift and missing Math ownership. A fresh
pair of unchanged-original JDK17 interpreters agrees on normal return and
publication exception. Native comparison selects 44 values per case, including
raw Player and Item positions, both Random seeds and the ordered cell callbacks.
The [packet](../tests/reference/entity/bed_foot_wake/README.md) declares unpaired
constructor entropy, Gaussian caches and Java stacks explicitly.

The packet reader checks complete selected schemas, callback and exception
stacks, original class/Code bindings, helper identities and process receipts.
Sixteen damaged observations and three malformed JSON transports must be
rejected in both ordinary and optimized Python.

Prepared Arrow cases use real application, statistics, Inventory, normal Chunk
and Player owners. The Player enters the Bed through the real sleep method;
the Arrow ray then crosses its actual sleeping bounds above the Bed collision
box. Success publishes the Bed Item before waking and applying damage. An
actual publication exception retains health and sleep while preserving both
cell changes and Item membership. Each recorded unwind phase must finish
without another callback, insertion or Random read.

A separate native comparison exercises both legacy and owned entries to the
same drop bodies for Bed, double slab, clay and mature crops. It checks the
selected Item fields and World Random consumption across repeated publications.
This control is separate from unchanged-original comparison. Existing graphical
Bed and awake-Pig scenes do not qualify sleeping-Player Arrow damage.

The first complete Windows sweep passes all 1,148 tests in 550.15 seconds.
The first Linux sanitizer sweep passes 993 of 994 in 476.40 seconds. Its only
failure is a leaked Math hold in the new multiple-drop fixture: the fixture
releases its own occurrence without retiring the execution's selected occurrence.
The corrected cleanup retires both and requires exactly one hold before the
final release. These initial runs remain separate from final qualification.

The final complete Windows MSVC Release client build passes all 1,148 tests
in 545.26 seconds. Linux Clang 18.1.8 Debug passes all 994 headless tests in
538.29 seconds with ASan, UBSan and leak detection. Every preceding test name
remains, nine are added per host, and none is skipped or left unrun. Each native
host matches all 88 selected original values and completes checked cleanup with
empty stderr. Both original VMs agree on all 271 recorded values.

The retained drop frame measures 5,544 bytes on both x86-64 hosts. It is allocated
when the owned Block drop is reached and reused across that Block's Items.
The runtime qualification freezes 6,074 public files; all 2,378 C source, header
and fragment files pass clang-format 18.1.3.

Rebuilt monitor-2 scenes pass 1,515 Bed placement/sleep/dawn/save checks and 396
saved Arrow/Pig checks. Save readback, SDK pause/save, window cleanup and all six
inspected images pass. Each scene's 2,395 source/product inputs match
the final qualified candidate. These cover ordinary wake and awake-Pig damage;
graphical sleeping-Player Arrow damage and sustained FPS remain unqualified.

## Recursive Bed notification during Player wake

The [wake contract](entity/player-damage-wake.md#wake-during-an-arrow-hit)
covers actual owned GS35 with a direction-zero Bed and a nearby orphan head.
The initial positive test fails at GS35 before entering wake. No observer
runs and both cells retain their original values. After the join, the
metadata observer sees the occupied head clear first. The recursive ID
observer then sees the orphan already removed.

The [original packet](../tests/reference/entity/player_recursive_wake/README.md)
runs two fresh JDK 17 interpreters. Both execute three calls and agree on 405
selected values. Native execution compares 34 values per case for normal
wake, observer exception, and a callback that clears Player.World before the
exit search. The common fields include raw position and dimension words,
cell changes, observer order, return or exception, and the Player and World
sleep flags. Java stack frames and the wider original state stay in the
reference packet.

Separate native controls leave a foreign scope open from the second
observer, clear the Chunk's World from the first observer, and stop an actual
Arrow hit at the World Player List read after wake has started. These check
the exact retained child and committed prefix. Cleanup must refuse the
foreign scope, preserve the cell changes, and run no new callbacks. The
height cases exercise a rise, a fall, an actual range observer failure,
and scope drift from that range observer.

The first coherent Windows and Linux sanitizer selections pass 56 tests
per host. An earlier Linux copy catches a header and implementation during
different edits and stops at compilation. No tests run in that attempt.
A later Windows selection passes the new height case and the two packet
integrity modes. The five direct wake modes pass again after adding typed
Chunk World null attribution.

The first full Windows sweep passes 1,138 of 1,139 tests in 600.07 seconds;
Linux passes 984 of 985 in 625.48 seconds. Both failures are the same
receipt-limit cleanup control. Owned occupancy retirement incorrectly enters
legacy capture and requests another hold on the already protected callback
producer. The fix leaves that ownership with the execution. The five direct
wake modes then pass on Windows in 0.35 seconds. The final fixture also requires
the saturated receipt count to remain unchanged through successful cleanup.

The final complete Windows MSVC Release client build and all 1,139 tests pass
in 526.20 seconds, without skips or unrun cases. Every preceding test name
remains and nine are added. Its three original-comparison controls pass 102
selected scalar comparisons with empty native stderr and checked cleanup.
The full Linux Clang 18.1.8 Debug headless suite passes all 985 tests in
585.73 seconds with ASan, UBSan and leak detection, without skips or unrun
cases. Its three wake comparisons also match all 102 selected scalars and
complete checked cleanup with empty native stderr.
A fresh pair of unchanged-original Windows JDK17 captures reproduces the
public three-case packet byte for byte. Java's four SecurityManager deprecation
warnings remain in each original capture; they are separate from native stderr.

Two rebuilt-client Windows scenes run on physical monitor 2. Bed placement,
ordinary sleep ticks, dawn wake and independent saved-Player readback pass
1,949 checks. The saved Arrow/Pig encounter passes 463 checks: health ten to
six, Arrow removal, returned terrain/HUD, SDK pause/save, independent NBT and
window cleanup. All six images were inspected. The Bed scene follows the
ordinary World wake route; the Arrow scene hits an awake Pig. Neither is a
graphical sleeping-Player damage or recursive orphan-head comparison.

The runtime qualification freezes 6,064 public inputs. All 2,376 C
source/header/fragment files pass clang-format 18.1.3. Subsequent result documentation and its source-binding
tables have separate final admission checks; they do not change qualified
runtime bytes. Cleanup removes 1,708,534,049 bytes of obsolete Windows build
artifacts and 69,868,082 bytes of Linux build artifacts. Test captures, logs,
configuration, shared dependency inputs and historical Linux products remain.

These CPU cases use prepared Worlds and actual runtime entry points. Natural
nighttime damage, graphical wake from damage, unjoined neighbor hooks, and
the Bed foot drop remain separate. Original audiovisual equality, unrestricted
play and sustained FPS remain unqualified.

## Slime removal and splitting

The [removal contract](entity/slime-removal.md) connects direct effect K and the
Mob removal caller to the same `uw.K()V` body. Size is captured through the
signed watcher getter before the remote-World and exact-zero-health tests.
Each child uses the real constructor and size/pose methods, a fresh parent yaw
draw and ordinary World insertion. The parent dead store follows all four
publications. A separate public `mc_mob_tick` control advances death age through
21 actual ticks, observes all children before that store, and counts twenty
explosion particles afterward.

The [unchanged-original packet](../tests/reference/entity/slime_removal/README.md)
executes 25 direct K calls across 24 profiles. Eleven records per native host
match the declared comparison fields of the latest original capture, executed
with Windows JDK17. The comparison retains signed sizes, skipped splits, getter-before-World faults,
callback mutation, child order/membership, pose/yaw bits and the parent Random
stream. Independent child-constructor entropy is excluded explicitly. Direct
original calls do not provide an original comparison for the delayed Mob tick.

The initial expanded strict MSVC group passes all 29 tests in 4.48 seconds. Linux Clang
18.1.8 Debug ASan/UBSan with leak detection passes all 29 in 12.20 seconds.
Both focused cohorts include the final module's native-error propagation
after final cleanup refusal. Eight modes in the explicit-execution fixture
cover ready success, sticky Math refusal, callback scope drift, native close
refusal, public legacy release refusal, release inside the loop, final release after the dead store and the next
child's allocation limit. The latter requires empty current constructor and
publication views instead of a preceding child's stale frame. A raw-OK stop
must still preserve the actual canonical native or Math failure. Checked
cleanup preserves published children, the unrelated actor, callback counts
and the parent's Random stream.

The initial split and negative-health controls fail at the unimplemented K
boundary in 0.13 and 0.12 seconds. A later actual legacy release failure retains
two published children at PC132 but incorrectly returns Entity OK; its cleanup
still succeeds. Another executed control reaches PC143 and the parent dead
store, then exposes a native cleanup failure missing from the earlier copied
summary. The fixes preserve those Source prefixes and report the actual native
refusals. Failed artifacts, preparing failures and successful reruns remain
separate; source/product fingerprints bind each native phase to its inputs.

The preceding Linux Clang 18 ASan/UBSan run with leak detection passes 23 tests
in 10.09 seconds, before the four release/allocation controls. The expanded
29-test result qualifies those controls separately. A final ownership control
first shows that retiring a rejected call incorrectly consumes the earlier
producer. The fix removes that retirement right from both rejected entries;
the strict MSVC repeat passes all 29 tests in 4.65 seconds.

The 625-Chunk monitor-2 scene observes the live Arrow and size-two Slime at
four health, zero health at World tick 5 and four living size-one children
at tick 26. It passes 863 checks, SDK pause/save, independent committed NBT,
and window cleanup. All three images were inspected. Source and product
fingerprints cover 2,387 files; all 413 imported assets remain unchanged.
The first two scene attempts stay separate. The second reaches zero health,
then detects three naturally created Pigs in Chunk -9 beyond the prepared
289-Chunk area. The wider pre-bootstrap area keeps the actor assertions and
normal World spawning intact.

The first broad Windows run passes 1,118 of 1,124 tests in 506.68 seconds.
Six Arrow fixtures refuse a bundle before native execution. All six pass
with the exact existing bundle schema, alongside six additional JDK17
checks, in 29.20 seconds. The first broad Linux run passes 969 of 976 tests
in 489.53 seconds. Four Arrow fixtures pass after the same bundle correction;
three other tests pass after restoring ordinary executable paths with identical
bytes. These are separate runs and do not claim a single all-pass sweep.

The final complete strict Windows MSVC Release client suite passes all 1,130
tests in 571.08 seconds. The final Linux Clang 18.1.8 Debug headless suite
passes all 976 tests in 592.10 seconds with ASan, UBSan and leak detection.
Both include the JDK17 helper checks. The Linux build uses `-g1` and ordinary
executable files on the mounted Windows volume. Neither run has failures,
skips or unrun tests. Eleven final records on each host match the same
unchanged-original capture.

The final monitor-2 repeat passes 712 checks with the same 625-Chunk setup
and guarded inputs. The first observed zero-health frame is at World tick 7
with death age 2. The split occurs at tick 26. SDK pause/save, independent
committed NBT and window cleanup pass again. The split, pause and title images
were inspected for both successful runs.

The scene has no direct GUI impact/removal invocation receipt. Complete owned
Mob environment and particle continuation, original delayed-tick comparison,
extended play and original audiovisual or FPS equality remain unqualified.

## Arrow victim damage, Player drops and presentation ownership

The [damage contract](entity/damage-execution.md) connects Arrow bytecode 741
to the same Living, Monster, Wolf and Player bodies used by existing entries.
It preserves the current nullable shooter, literal damage four, rejected-hit
reflection, accepted-hit sound `random.drr` and the original flight tail.
Player drop/scatter/fatal death share that execution; complete Player wake
still reaches an explicit dependency at `gs.a(Entity,int):35`.

Executed controls first expose the old unentered Arrow boundary, unrelated
callback death adoption, an older independent Math failure incorrectly attached
to a later death, null-List Source failure misclassification, and presentation
callbacks continuing after scope drift. Fixes retain actual canonical child
results and exact tokens. They add no Source retry, field repair or ambient
context fallback. The Math proof records one actual failed require return;
the WorldAccess fault is captured at the actual null receiver read.

Player controls cover every main/armor scatter slot, the Notch Apple prefix,
two World receivers sharing the defining graph, native false with raw OK and
retained publication.
Arrow controls cover Pig, Wolf, live/fatal Player, reached wake, known and
unknown callback classes, exact allocation limits, native close refusal,
published fatal drops, scope drift and a prior caller's pending death.
Protocol controls run under normal Python and `-O`.

Fixture corrections retain their failed observations. The unchanged original
uses `random.drr`, records raw damage four in the Player statistic and leaves
a reflected Arrow at yaw minus ninety degrees. A selected victim occurrence
survives in Source `World.R`; hold accounting includes that actual list rather
than clearing it. Public Player drop inspection intentionally refuses while
the call is ACTIVE; the fatal callback control observes its actual private
insertion/token state instead. Compile failures and stale-binding setup
refusals provide no native execution credit.

The [Ladder collector](../tests/reference/world/ladder_neighbor/README.md)
compares twenty unchanged-original cached-World calls: all metadata values
zero through fifteen, then four missing matching walls. The native fixture
also checks ordinary drops and failure ordering. The finite original fixture
sets World B and excludes Item construction; notification counts remain
separate because its lighting preparation differs.

The final strict MSVC Release client build passes, followed by all 1,099
configured Windows tests in 475.42 seconds. Linux Clang 18 Debug ASan/UBSan with
leak detection passes all 251 selected tests in 85.93 seconds. Neither run has
failed, skipped or unrun tests. The Linux selection includes both actual
World-to-SDK cleanup modes and their normal/optimized transport controls;
it is not a full Linux-suite qualification.

Both hosts pass current source admission: six maps, 14,641 entries over 6,024
distinct files, five live bundles with 224 source/helper pins and five exact
bundle digests. The complete 6,025-file public inventory stays frozen through
builds, native tests, fresh original comparisons and both final gameplay runs.
Formatting checks pass for all 2,362 C source/header/fragments. Result documents
and current admission maps are updated afterward.

Final staging exposes CRLF in the presentation CMake fragment and Python
controller, which Git would publish as LF. Both inputs are normalized to those
exact staged bytes. Python ASTs, including locations, compare identically;
configuration preserves the exact 1,099-test Windows and 945-test Linux
inventories. All forty affected presentation tests then pass again on Windows
in 5.77 seconds and sanitized Linux in 12.80 seconds. The runtime C sources and
executables retain their qualified bytes. Four current maps record this
line-ending-only successor; the earlier full-suite and gameplay qualifications
remain tied to their original frozen inputs, with no retrospective byte claim.

The old protected sound-pop control fails twice in admitted native runs, first
at its earlier continuation/close-operand assertion, then at its old FREE-slot
expectation. The new per-reload guard legitimately stops before another Source
List read: raw status stays OK, continuation is false and the recorded failed
close retains its exact World slot. The corrected fixture requires refused new
scope admission, unchanged ledgers and first cause, idempotent close and final
empty checked retirement. Successful ally calls retain the free-slot generation
reuse control. Both failed snapshots remain identified in declaration history.
The final thirteen protected compatibility tests pass in 29.21 seconds.

Linux preparation also catches two unsigned Player-PC conversions rejected by
strict Clang. Explicit casts preserve the bounded nonnegative Source offsets;
signed execution/Math sentinels are unchanged. Incorrect target spelling and a
private script's trailing carriage return fail before native execution and
provide no qualification credit.

Fresh unchanged-original Ladder calls compare exactly with twenty Windows
native rows and another twenty Linux rows. Both original captures use Windows
JDK17, with unchanged archive/helper inputs and six altered-comparison refusals.
Each native fixture passes 434 checks. The original remote-World fixture still
excludes Item construction and separate notification counts.

The rebuilt monitor-2 saved Arrow/Pig scene passes 462 checks. Before bootstrap,
independent input parsing proves one Pig at health ten and one nullable-shooter
Arrow. Live observation sees both initial subjects; four ordinary World ticks
leave the Pig alive at six and no Arrow. Returned terrain1013/HUD2101, SDK
Escape/pause/save, complete committed-entity readback and both absent windows
pass. This is causal scene evidence, not a direct bytecode-741 receipt; that
call is covered separately by headless controls.

A fresh Zombie regression passes 466 checks. Its actual GZ61 attack returns true
once, changing Player health from twenty to fifteen and statistic 2021 by five.
Independent NBT/statistics readback matches the paused state. Both scenes keep
all 2,374 guarded source/product inputs and all 413 asset files unchanged.
All six actual captures were inspected. The first hit frames qualify returned
terrain/HUD and state; actors appear in the later paused captures. No individual
actor-draw receipt was retained. At this checkpoint full Player wake, delayed
Slime splitting,
arbitrary cold/foreign graphs, original audiovisual equality, extended play and
FPS remain unqualified.


### Math proof fixture portability

Hosted run [42887881031](https://github.com/frankischilling/minecraft-c/actions/runs/42887881031)
checks `e3cfade5`. Formatting and both full Linux jobs pass: GCC completes 1,170
tests in 480.00 seconds and Clang completes 1,170 in 799.45 seconds, with no
skipped or unrun tests. Windows passes 1,108 of 1,111 and fails the three Math
proof modes. The actual checkout merge tree equals the published head tree.

The modes share a fixture comparison between independently materialized child
labels in `require` and `require_recorded`. It incorrectly requires their string
addresses to match. A local actual-fixture build with `/Od /Ob0 /GF-` reproduces
check two in 0.25 seconds; enabling only `/GF` makes the same fixture pass.
Those labels denote text and a bytecode position, while the requested caller,
actual cause and stored proof snapshots have separate exact-value checks.

The corrected fixture compares independent child labels by text/position and
uses shared actual method/descriptor operands where full pointer-identical
failure values are required. Stored first proofs, copied results, distinct Math
owners and rejected-forward atomicity retain their exact checks. All three
corrected modes pass with pooling disabled; five standard checks pass on Windows
Release in 0.80 seconds and sanitized Linux in 0.91 seconds. Production proof
validation retains its existing behavior.

The failing hosted artifact omitted the new Math directory, and its console
only showed the runner's unconditional PREPARING announcement. Bounded failure
output now includes the real reason, native exit and escaped stderr; complete
captures remain retained. Normal and optimized Python each reject 45 malformed
receipts and pass four diagnostic controls. Both native CI artifact blocks now
include the Math reports and all three raw capture files. Full hosted results
for the follow-up remain a separate qualification.

## Shared execution for damage descendants and World metadata

The [World scalar contract](world/blocks.md), [drop execution contract](entity/drop-execution.md)
and [Bed exit search](world/bed-spawn.md) describe the new caller joins. They
share existing production bodies rather than replaying earlier results.

A real cached-Chunk regression first fails in `world.path_world` at the quiet
metadata setter in 1.72 seconds. The original setter reads the current Chunk
`e` NibbleArray; the old native code instead writes its fixed metadata plane.
The corrected body follows the current object/backing, admits a valid short
selected extent, retains dirty before null/index faults, and preserves the
ordinary Boolean on failure. The source-failure entry retains actual World
70, Chunk 14 and even/odd backing-read 42/70 sites.

Fifteen freshly executed original client calls match the native metadata rows
exactly. They compare Boolean/unreturned-exception outcomes, dirty prefixes,
nullable backing state/length, selected bytes and unchanged fixed/unselected
bytes. Real cached normal Chunks, genuine Blank and out-of-domain inputs also
preserve cache membership, World Random and zero notification events. The
[collector](../tests/reference/world/metadata_set/README.md) pins the unchanged
archive and method Code, retains all six actual failure records, and rejects
seven altered typed comparisons. Constructor entropy remains independent.

Separate controls expose why legacy context-free paths cannot serve an owned
caller: a generic drop proceeds past missing defining Math, a fatal Squid
advances its drop loop, Bed exit continues inside an ARMED callback, and a
notification's producer receipt can retire after the ordinary held occurrence
is released. The respective executed red controls fail in 0.14, 0.12, 0.51 and
0.15 seconds. These are missing-context joins, not a claim that the legacy API
violates its existing externally held graph contract.

The integrated Windows component group passes 48/48 tests in 4.61 seconds.
Its native metadata fixture passes 219 checks and the Bed fixture passes 319.
Other modes cover ten generic-drop cases, nine Mob-death cases, nine World
scalar cases and thirteen notification cases. The Mob matrix includes 36 seeded
profiles and twelve remote receivers, including Creeper's real late record.
Existing Entity drop and animal/Monster death controls also pass separately.

Raw status, ordinary Boolean, native continuation and Math cause remain separate.
A refused activation close retains its actual failed GET/storage status; a
separate real native generation-counter fault exercises actual GET OK/raw OK
with refused completion. Both stop before metadata payload/dirty/output or a
later search step. These explicit native-integrity controls restore only their
native bookkeeping scalars before exact pending/close drain. They perform no
Source field repair or retry. Re-entry retains actual selections and capsules;
cleanup retains published Items and does not repeat constructor/quantity work.

Notification controls prove live List reload after removal/append, distinct
cell/range callback slots even for equal endpoints, unsorted range arguments,
lease transfer before receipt capture and held release, native capture refusal,
and refusal before a later callback after exact scope-token drift. Controller
self-tests also pass under normal Python and `-O`, rejecting 135 malformed scalar
protocols and 195 malformed notification protocols in each mode.

Integration failures remain retained. The new drop runner initially rejects
Windows CRLF footers, and five native assertions incorrectly treat Math's
`selected` diagnostic as successful-use history. Bounded diagnostics show the
actual retained defining owner, READY class/table and correct Source effects;
the checks now use that contract. The Bed failure test initially assumes an
OK lower status for a real activation-close failure; it now retains the actual
non-OK status and covers raw OK in a separate native-integrity case. Compile-only
fixture include/main-macro failures are distinct from the executed reds.

The final strict MSVC Release client build passes, followed by all 942 configured
Windows tests in 445.08 seconds with no skips or unrun tests. Linux Clang 18
Debug ASan/UBSan with leak detection passes all 84 selected tests in 50.68 seconds.
An earlier Linux attempt executes 82 tests successfully but leaves two unrun
because their previously pruned executables were absent. The selection builder
now explicitly builds those two targets before the successful 84-test run. This
is selected Linux qualification, not a full Linux-suite result.

The original metadata collector runs afresh for each host comparison: fifteen
unchanged-original Windows JDK17 records match the Windows native fixture, and
another fifteen match Linux. Both original runs use Windows Java. Formatting
checks pass for all 2,344 C files. The complete 5,982-file source snapshot remains
unchanged throughout the full build, tests and final gameplay run.

A fresh rebuilt-client encounter on monitor 2 passes 478 checks. Natural Zombie
attacks change health from 20 to 15 and statistic 2021 by five, followed by returned
terrain/HUD, SDK pause/save, independent NBT/statistics readback and removal of
both windows. All three final captures were inspected. The run preserves all
2,350 guarded source/product inputs and all 413 guarded asset files, including
the manifest; the imported resource payload still contains 412 files. The final
result documentation and its public resource map are updated after this frozen
runtime qualification.

At this preceding checkpoint full Arrow damage still stops before `sl.w_:741`.
Player wake needs complete
notifying Bed occupancy and its recursive mutation, scheduling and block-hook
descendants; Player drops/scatter and other victim wrappers also remain separate
joins. Delayed Slime splitting, arbitrary cold acquisition graphs, extended play,
original audiovisual equality and FPS results remain unqualified.

## Remaining Living damage and Wolf retaliation

The [hurt contract](entity/remaining-damage.md), [Wolf wrapper](entity/wolf-damage.md)
and [remaining drop contract](entity/remaining-death.md) describe the actual
source scope. The first native Wolf test fails at the old concrete-hurt refusal
in 0.12 seconds. A Slime direct-death test fails at the old animal-only admission
in 0.10 seconds, and the combined hurt fixture fails in 0.11 seconds. Those
regressions precede the dispatcher, sound, wrapper and drop changes.

The native component controls now pass 402 Wolf checks, 1,381 death checks across
30 profiles and 756 combined damage/cleanup checks. A fatal direct-Arrow source
case separately exposed the old inherited callback refusal; its red artifact
remains retained. After exact `SL -> SN` method-resolution verification, that
case completes both literal callbacks, preserves the Arrow argument and amount,
and retains the original Arrow target. It does not substitute the shooter before
the inherited parent. This is separate from the still-unjoined Arrow tick call.

A second fatal-source regression fails at the same whitelist for an actual
Item in 0.12 seconds. Auditing all 39 represented client declarations and their
intermediate parents confirms that only Player overrides these callbacks. The
corrected dispatch admits the inherited Entity bodies while preserving concrete
Player handling and refusing the abstract Player query literal.

The [optional collector](../tests/reference/entity/remaining_damage/README.md)
executes ten fresh unchanged-original calls. The native fixture matches the
typed return, health/timer fields, raw angle/velocity, private Random progress,
nullable sound name, raw volume/pitch and ordered Item publication records
exactly. Its numerical public golden retains no original code or assets.
Constructor and Item entropy remain independent. Wolf's original compared pack
is empty; populated-pack and owner/Arrow branches have separate authored native
controls and static source evidence.

The [String comparison runner](../tests/reference/core/string_case/README.md)
matches case keys for all 1,114,112 code point values and 1,306,160 actual JDK17 String
comparisons, regenerates the table exactly and rejects seven corruptions.
Its 21 Java-free controls include the full case-key fingerprint. General
Java-reference configurations now register the exhaustive comparison, including
the native CI jobs. No JDK or host locale is needed by the game runtime.

An initial hidden-launched Windows saved-Zombie regression passes 519 checks.
The frame and canvas both occupy `(-1387,280,854,480)` inside physical monitor
2's `(-1920,0,1920,1040)` work area. Actual AI changes health 20 to 15 and adds
5 to statistic 2021; World/HUD returns, SDK pause/save and independent Player,
Zombie and statistics readback pass. All three captures were inspected. Source,
native products and all 412 imported resources remain unchanged during execution;
checked cleanup leaves both windows absent. This is a regression of the existing
Zombie scene, not an exercised Player attack on the four newly supported targets.

The first complete Windows build passes; its 895-test run passes 891 and
fails four natural Arrow scene admissions in 428.09 seconds. All four stop
before starting a native child: their current prospective bundle still pins
the old `terminal_inventory.c` bytes. All 5,953 public inputs remain frozen
through that run. The corrected current bundle and early binding checker keep
the old failure reports, historical projections and native assertions intact.
The early check now also covers every live explicit native bundle.

With current declarations, the complete Windows x64 strict MSVC Release client
build passes all 895 configured tests in 439.87 seconds, without skips. Linux
Clang 18 Debug ASan/UBSan with leak detection passes 29 selected checks in
39.73 seconds: the 25 damage/death/ownership/String checks plus four natural
Arrow scenes. This does not qualify a full Linux sanitizer suite.

Ten fresh unchanged-original Windows JVM records compare exactly with each
host's native damage records. The original JVM for both comparisons runs on
Windows; independent constructor and Item entropy remain excluded.

A second monitor-2 encounter against the final rebuilt client passes 481 native
checks. Health 20 to 15, statistic 2021 plus 5, returned World/HUD, SDK pause/save,
independent readback and checked window cleanup all pass. All three final captures
were inspected. Its 2,334 source/product inputs and 412 imported resources remain
unchanged throughout execution.

All 5,953 public inputs remain unchanged throughout the complete Windows rerun.
After execution, only result documents, the wiki combat summary and their
current-public admission map change. Full binding audits and representative
protected native calls run again against those final documents. Runtime source,
products, historical authority and native assertions retain their tested bytes.
Pinned clang-format 18.1.3 checks all 2,331 C source/header/fragment files.

Full Arrow impact composition, delayed Slime splitting, original full frames,
audible output, extended combat and FPS remain unqualified. Native/hosted suite
results below retain their exact source and configuration scope.

## Monster death and Player kill callbacks

The [death contract](entity/monster-death.md) and
[optional original collector](../tests/reference/entity/monster_death/README.md)
describe the finite source scope. The initial native Zombie regression failed
at animal-only death admission in 0.19 seconds. Extending the controls exposed a
second real admission gap in generic Entity drops. Both paths now accept the
four supported concrete Monsters without changing their source drop bodies.
The Player callback regression independently failed at the old achievement
refusal before the callback was implemented.

The fresh Windows component run passes 1,416 Monster death checks and 237 Player
callback/fatal-attack checks. Twenty native non-Player records plus the two
actual Player attack records match all 22 freshly executed original calls.
The comparison verifies typed fields, order, complete row inventory and native
completion; six negative controls reject altered records. Original constructor
and Item entropy remain independent and retained outside the comparison.

Linux Clang 18 Debug with ASan/UBSan and leak detection passes the two new
components plus existing Monster damage and animal death (4/4, 6.80 seconds).
The full sanitizer build first stopped at the 14 GB WSL filesystem limit during
linking. Removing 333 unused executables recovered 5,198,199,680 bytes; original
archives, source worktrees and unrelated projects were preserved. This focused
rerun is not a successful full Linux suite.

The first complete Windows headless run built successfully and executed all 732
configured tests: 654 passed and 78 failed in 273.85 seconds. Its failures exposed
stale current-source declaration pins, three local JDK selections and three old
fatal-frontier expectations. Those failed artifacts remain retained. Subsequent
validation is recorded below after declarations and expectations are updated.

The complete native Windows client build also passes. Its first 890-test run
passes 818 and refuses 72 source-bound admissions in 253.53 seconds. The refusal
identifies a status-document edit made during the run, after its current public
source map was frozen. This is a validation-order error; game code and native
products are unchanged. The final pass freezes documentation and admission maps
before launching tests, with no source edits during execution.

The frozen rerun passes **890/890 configured Windows tests** in **335.22 seconds**,
without skips, after the complete native MSVC Release client build. A separate
Clang 18 Debug ASan/UBSan selection passes **20/20 Linux tests** in **19.42 seconds**
with leak detection. It includes the new death/Player bodies, existing animal
death, Monster/Living/Player damage, Wolf attacks and damage close protocols.
This remains focused Linux coverage, not a successful full sanitizer build.

Fresh unchanged-original Windows Java observations match all 22 records emitted
by each native host. Linux outputs come from the sanitized native processes;
the original JVM for that comparison runs on Windows. Formatting passes all
2,321 C source/header/fragment files with clang-format 18.1.3. The final source
audit preserves all 5,924 tracked/public file hashes throughout the frozen run.
Afterward only result documentation and its current-public admission map change;
native execution sources, products, test inputs and historical authorities stay
unchanged. Publication rechecks the full admission maps and representative
protected native calls against that final documentation.

The collector's two preliminary setup failures and two native-record processing
failures also remain retained. Native JSON is flushed before the next real
Registry constructor, whose direct output can otherwise split a buffered row.
No runtime behavior was changed to normalize comparison output.

These are method/component checks. No new game window, original frame/audio
comparison, delayed removal session, save/reload result or FPS measurement is
claimed. The monitor-2 encounter below belongs to the preceding increment.

## Monster retaliation and Arrow water

Spider, Zombie, Skeleton and Creeper now take nonnull-attacker damage through
the original Living/Monster order. The [retaliation controls](entity/monster-retaliation.md)
cover owning target replacement, stronger hits, both mounts, self damage,
callback mutation/failure and reached native provenance refusal. The new
four-kind fixture passes 166 checks per native host. Existing Zombie, Skeleton,
Creeper, animal and held-Item attack regressions also pass.

Six [Arrow water controls](../tests/reference/entity/arrow_water/README.md)
pass 3,563 native checks per host. They cover wet flight, eight consecutive
ticks, both air/water transitions, a reached native particle failure and an
actual NULL listener. The latter exposed a missing Source null-receiver flag
in the particle adapter; it now follows the existing sound adapter's handling.
The original small-bounds wet/dry sequence remains intact. Normal and optimized
Python each pass twelve transport positives and 276 refusals.

Both complete configured builds pass: Windows x64 strict MSVC Release, and
headless Linux x64 Clang 18 Debug with ASan and UBSan. Windows passes all 890
configured tests in 570.21 seconds. Linux passes the same 43 selected combat, presentation, Arrow
flight/failure and ownership tests in 74.96 seconds, with leak detection and
halt-on-UB enabled. JUnit confirms unique names and no skipped or failed tests.
The Linux run uses an exact 5,914-file source copy on ext4; all original ELF
paths, working directories, selected names, limits and resource locks remain
unchanged. Source and native artifact hashes match before and after. The first
Windows-mounted-source cohort was deliberately interrupted after 29 completed
tests because its source guards took 111 to 141 seconds per case; its partial
results remain separate. This is test transport work, with no gameplay speedup
claim. The full 729-test Linux configuration is not a local full-suite result.

Fresh unchanged-original observations on both hosts match all four declared
[Monster return records](../tests/reference/entity/monster_retaliation/README.md).
Five Arrow scenarios compare thirteen selected snapshots and 79 callbacks:
312 state cells and 994 callback cells match exactly. All 26 state differences
and 270 callback differences remain recorded as independent Random values or
the reached Base splash's stochastic arguments. Deterministic callback fields
and absent-signature placeholders remain exact. A later Windows data-only
audit tightens these allowances by callback signature and refuses four one-bit
deterministic corruptions; Linux also executes the tightened collector afresh.
These finite comparisons do not establish whole-method, heap, audio or pixel
equality. Original captures, assets and binaries stay outside the repository.

A fresh monitor-2 saved-Zombie scene passes 409 native checks through actual
AI damage from health 20 to 15, returned terrain/HUD, SDK pause/save, independent
NBT/statistics readback and checked shutdown. Both windows remain within the
second monitor's `(-1920,0,1920,1040)` work area, and all three returned frame
captures were inspected. The first ordinary terminal launch refused before
world selection because Windows Terminal retained focus. A fresh hidden launch
passes; the refused attempt remains unchanged. This scenario does not exercise
Player attacks on the new Monster targets or sustained original presentation.

Build `mc_test_monster_damage` and `mc_test_arrow_water_flight`, then run the
new asset-independent cases with:

```sh
ctest --test-dir build -R 'arrow_water|^entity[.]monster_damage$' --output-on-failure
```

The optional original collectors have separate reproduction commands above.
Fatal Monster death/drop, full Arrow victim damage, pickup/riders, broader
combat and original audiovisual/FPS parity remain unfinished or unqualified.

## Uninstrumented Arrow World workload

The optional [World tick baseline](performance/arrow-world-tick-baseline.md)
qualifies empty, one-Arrow and eight-Arrow inputs using thirty real loaded air
Chunks and eight actual World calls per interval. The initial three Windows x64
MSVC Release processes pass 4,752 checks and ordinary checked cleanup; all raw clock,
constructor, Random, cache, context and ownership observations remain retained.
The source/path proofs0/8/64 are not observed allocator counts. These single
cold intervals provide no allocation attribution, repeated-cohort or FPS result.
The workload's Linux clock branch remains unqualified by this local run.

The initial eighteen affected Windows regressions pass in 27.81 seconds after
exact current SDK and close-control CMake supplier updates. The first strict
compiler failure and four earlier preflight refusals remain recorded. No assertion, production
body or warning setting is weakened.

The workload also supports final `--cohort` after its existing cell/root-hex/output
operands. The caller prepares 23 fresh `interval-00`..`interval-22` directories
below the decoded parent; each interval constructs its own World and retains the
full schema1 group. Schema2 envelopes identify two warmups and 21 measured
intervals, with 64 separate raw clock pairs before the first fixture. Output is
flushed before another setup, and native borrowed context is detached only after
full checked cleanup. The external cohort uses four independent serial
processes per cell. The interval unit remains eight whole `FD.g` calls.

All twelve Windows x64 i9-10900F/strict MSVC Release processes pass complete,
reaped capture, empty stderr, the full reader, source/product guards and checked
cleanup. The independent retained-data audit covers 276 intervals (24 warmups,
252 measured), 2,208 OK World returns and 437,184 checks. All 828 constructors,
2,484 Gaussian calls, 552 snapshots, 16,560 Chunk records and 768 separate raw
clock pairs remain retained. No cohort opportunity failed or was retried.
The [workload guide](performance/arrow-world-tick-baseline.md) gives the four
process medians and observed ranges for each cell. These establish a local repeated
baseline, with no allocation attribution, bottleneck, optimization or FPS claim.
The three cold qualifications and their earlier failures remain historical.
The same eighteen affected regressions pass the updated source in 26.42 seconds
with no skips; complete JUnit, LastTest and raw captures are retained.

## Arrow early-failure controls

The `mc_test_arrow_tick_failures` fixture exercises six real retained-parent
paths: nullable World, absent defining code, absent Math, failed Math, cold Math,
and admission/unsupported-FP refusal. It uses genuine Arrow construction and
the ordinary begin, inspection and checked-retirement APIs. Each mode checks
typed diagnostic defaults, retained receiver/code/World rights and cleanup;
the FP case restores the actual incoming control word immediately after begin.
Four refusals before frame publication are admission coverage only.

The Python runner supplies a fresh root for each native process and retains
complete bounded stdout, stderr and capture metadata. It validates the mode,
observation and completion protocol. Normal and optimized Python controls
exercise malformed and incomplete transport without launching the game.

Windows x64 strict MSVC Release and Linux Clang 18 Debug with ASan, UBSan and
leak detection each pass the same 32 selected tests, without skips. CTest wall
times are 55.24 and 34.04 seconds. The selection combines eight new cases, six
natural-flight cases and eighteen existing cleanup, ownership and damage
regressions. Each host's six new native modes pass 1,194 checks; each Python
protocol mode passes twelve synthetic positives and 205 refusals. These pure
controls validate the parser and returned-capture gate, not injected failures
through every branch of the runner. Complete JUnit, LastTest, native output and
capture metadata are retained. Production runtime and headers are unchanged.

```sh
cmake --build build --target mc_test_arrow_tick_failures
ctest --test-dir build --output-on-failure -R 'arrow_tick_'
```

These are finite native diagnostic and ownership regressions. Allocation
failure, diagnostic OOM, complete victim damage, original whole-method equality
and application FPS require separate evidence. The measured private allocator
experiment and its rejected result are recorded in the
[workload guide](performance/arrow-world-tick-baseline.md#rejected-frame-initialization-experiment).

## Recorded Living sound and Player ally close

The [Living sound](entity/living-damage.md#recorded-native-close) and
[Player ally](entity/player-ally-alert.md#recorded-native-close) operations retain
the original checked-close operand and exact World token. Native cleanup uses
that record, preserves Source/Math/first-failure observations, and refuses an
unrelated current scope. Positive consumption prevents another pop after slot
reuse. Retained-call retirement remains a separate checked operation.

Windows x64 MSVC Release passes eighteen selected tests in 25.74 seconds;
Linux Clang 18 Debug with ASan, UBSan and leak detection passes the same eighteen
in 19.20 seconds. Both build seven real executables. Each host's four new direct
modes perform 175 checks across four leaf entries and four setup GETs. The two
existing World-to-SDK modes add 390 checks and six World C entries. Six pure
controls and six existing Living, incoming damage, ally and Arrow regressions
complete the selection. There are no failed, skipped or unrun cases.

The first strict Windows build rejects an uninitialized callback string-view
local in the test fixture. An explicit zero initializer corrects that observer
scratch; production bodies, assertions and warning settings stay unchanged.
That failed build remains recorded. Earlier twelve- and six-test cohorts retain
their JUnit and full captures, but their temporary LastTest logs were overwritten.
The later coherent eighteen-test run retains its raw LastTest log immediately;
Linux retains its complete log too.

Current query and SDK bundle bindings preserve old supplier identities while
binding the four changed production files, registration and required helper.
Only bundle digests change in the two existing runners. Complete captures,
current Source, actual products, dependency inputs and applicable ownership
guards pass. The eighteen tests cover these finite paths; canonical ally pop
and capture faults, consumed-nonOK, full victim741, unrestricted gameplay and
FPS remain unqualified.

## Default Arrow flight and SDK cleanup

The [flight guide](entity/arrow-flight.md) records the new real World dispatch and
retained-call controls. Windows x64 MSVC Release and Linux Clang 18 Debug with
ASan, UBSan and leak detection each pass fifteen selected tests: six flight and
protocol tests, four SDK cleanup and protocol tests, and five affected regressions.
Times are 42.31 and 21.32 seconds, with no failures or skips. Each host's six new
native modes perform 1,170 checks across 21 World C entries. The SDK pair is a
headless production-cleanup component, not the full App or frame loop.

Separate unchanged-original and native observations pair seventeen snapshots and
retain all 126 fields. Exactly 1,615 of 1,666 primitive cells match. Differences
in three World clock/entropy fields, Random states, reference representations,
setup data and six unpaired original stages remain explicit in the flight guide.
These observations do not establish whole-method, visible-frame or FPS parity.
Earlier victim-hold and bundle-transport refusals remain recorded.

The Pig hold correction accounts only for the measured World-owned nearby list
occurrences and preserves Source `World.R`. It does not clear the list, weaken
the frame/code/World-binding assertions or repair Source/Random state. Public
SDK JSON and its strict digest use canonical LF for checkout compatibility.

The genuine Linux SDK/audio build first failed in OpenAL Soft 1.25.2's
auxiliary-slot pointer sort with Clang 18 and libstdc++ 15. The build helper now
adds `<functional>` and uses explicit `std::less<EffectSlotBase*>` in the private
configured copy. Original dependency inputs, comparison operators, diagnostics
and sanitizers remain unchanged. The actual failing translation unit reproduces
the error unchanged and compiles with that comparator; the complete SDK and
selected Linux tests then pass.

The Windows SDK cleanup target stages the current OpenAL DLL through an ordered
copy target, including builds that do not relink the executable. A real incremental
build verifies that path and matching built/staged DLL bytes. The private native
observer also refused an unbound Microsoft C17 threads runtime before any native
launch; a separately reviewed continuation uses the exact retained executable
with its two already-sealed runtime DLLs. That refused attempt remains unchanged.

## Constructor recording and owned material lookup

The [Random recorder](core/random-recording.md) captures actual committed
constructor inputs and requires complete consumption for replay. Bootstrap binds
before dependent constructors and reports observation results separately at
profile retirement. The [owned material entry](world/material-execution.md)
shares the ordinary lookup body while preserving lower-query and native
ownership results through checked unwind.

The coherent Windows Release build passes all 820 configured tests: 26 focused
tests in 209.56 seconds and 794 disjoint remaining tests in 546.71 seconds. The
union equals the registered inventory, with no duplicates, skips or unrun cases.
The existing Linux Clang 18 Debug ASan/UBSan graph builds eight targets and
passes the 25 common focused tests in 135 seconds, with leak detection and
halt-on-error. That is targeted Linux coverage, not a full-suite or GCC result.
The genuine client runtime is absent from this local Linux graph, so bootstrap
admission is covered only by the Windows run.

Each host passes 220 constructor-input checks, the unchanged 191 profile checks
and 18 earlier observation checks. The fixed real-thread cohorts make 12,289
successful constructors per host and observe both ample-capacity overlap and
overflow-first overlap. Windows performs 18,283 checks; Linux performs 17,539.
Both printed qualification flags are 1 on each host. These totals depend on
actual recorded rows; exit 0 alone would not qualify overlap. Windows also
passes 14 real no-window bootstrap admission and retirement checks.

Nineteen native query modes pass 1,079 checks per host. The three material modes
add 166 checks: 55 successful lookup, 69 admission and 42 loader-error checks,
with four, ten and one actual material calls respectively. Normal and optimized
Python each reject 1,184 transport corruptions, 380 retained-red payload changes,
86 filename-map corruptions, seven literal changes and four dependency bundles.
The earlier pure runs retained a stale expected count of 70; changing that
inventory literal to 86 preserves every old corruption and all 16 new cases.
Existing recipe, returned-capture, authored-file and source/product guards pass.
Exact clang-format 18.1.3 checks all 2,290 C source/header/fragment files.

A separate earlier monitor-2 frame recording completed with focus and checked
cleanup. Its sole whole-input replay left 227 of 7,628 declared inputs unused
and correctly refused completion. The retained tape is not trimmed, padded or
retried. That result supplies no whole-frame equivalence or FPS improvement.
Nullable material, GET-OK/native-completion refusal, arbitrary foreign graphs
and full Arrow parent execution remain unqualified.

## Activation close continuations

The [callee-published close records](world/activation-close.md) preserve the
actual Entity descendant scope after a checked close refuses, including a child
that made no get. Native retry uses that returned record, restores the exact
parent and completes its actual pending query without source replay. The two
ordinary/NULL-error modes pass 114 new native checks per host. Source IO and first
native capture refusal remain separate, with actual receipt/World rights held
through checked unwind and region-flush-before-readback cleanup.

The common 18-test selection passes 913 native query/close checks in sixteen
fresh processes plus normal/optimized Python controls: Windows in 136.19 seconds,
sanitized Linux in 58.70 seconds. Additional disjoint regressions pass Windows
94/94 in 150.24 seconds and Linux 92/92 in 109.00 seconds. Combined unique Passed
names are 112 Windows and 110 Linux; every preceding name is preserved, with no
skips, unrun tests or duplicate focused cases. Both builds, exact clang-format
18.1.3 over 2,286 files and three actual GCC recipes pass. All C/header/fixture/
recipe/controller/bundle bytes remain unchanged through the final executions.

An initial broader run refused four older kernel controls per host before
native launch because their separate bundle still selected the previous five
implementation/header bytes. Those setup failures remain retained with zero
native credit. An explicit source projection updates only those five pins,
declares the new owner/selection and changes the old runner's exact bundle hash
and approved selection literals. Native fixtures, input recipes, protocols,
assertions and all transport/input/source/product guards stay unchanged. All
four older programs subsequently execute and pass under the fresh bound cohort.

Normal and optimized Python each reject 944 transport corruptions, 320 retained-red
payload changes, seven literal changes, four changed bundles, three real root
loss/replacements and 70 filename corruptions, preserving the first failure.
They also pass 97 collision recipe checks, two close fourth-file refusals and
31 canonical close byte/NBT checks. These pure Python counts are not native
bootstrap or original execution. Tile refused-close, consumed-nonOK, direct retry
wrong-current/matching-child-get and unrecorded descendants remain unqualified;
Arrow parent/result/classifier/full SL and frame/FPS equality remain unfinished.

## Owned collision block values

The [shared collision reader and controls](world/collision/block-values.md)
add seven genuine native modes: cold ID-first and metadata-first/cache reads,
six true domain guards, one-query loader failures with ordinary/NULL diagnostics,
and real current ARMED/HELD admission. Each host passes 375 new checks. The common
16-test selection includes all earlier query modes and passes 799 native checks
in fourteen fresh processes plus normal/optimized Python controls: Windows
121.83 seconds, sanitized Linux 55.71 seconds.

Additional disjoint regressions pass Windows 94/94 in 144.03 seconds and Linux 92/92
in 97.43 seconds. Together the selections preserve every previous test and add the
seven collision cases, for 110 unique Windows Passed names and 108 on Linux.
Neither run contains skips or unrun tests. Both builds, exact clang-format 18.1.3
over 2,285 files and two actual GCC recipes pass. The production C/header, fixture,
input recipe, controller and bundle remain unchanged through both runs.

Every native child retains exact raw streams/typed capture JSON, all authored
input files and full source/product/helper/six-table guards. Only its genuine
eight-byte session.lock addition is allowed. Normal and optimized Python each
reject 798 corrupt transports, 280 altered retained-red payload sets, seven literal
mutations, four changed bundles, three real root loss/replacements and 62 filename/
idcounts corruptions; first failure stays primary. Each also passes 97 pure
byte/NBT recipe checks. Original JVM, visible game, full Arrow/SL and FPS receive
no new qualification. Parent result/classifier/unwind, Blank/foreign-Store and
structural native continuation remain open.

## Owned loader diagnostics and Tile lookup

The [query controls](world/world-acquisition-execution.md#direct-loader-errors-and-cold-tile-lookup)
pass 424 native checks per host in seven fresh processes. Two real malformed
source loads cover caller-error disposal and NULL output while preserving the
selected inline diagnostic. Five real Tile lookup modes cover imported Map/cache
results, lazy Chest construction, current ARMED/HELD refusal and a fresh alias
scope beneath an ARMED callback. World, cache, loader, Map/list, returned holds
and managed receiver/receipt lifetimes are checked through normal teardown.

An initial fixture incorrectly applied constructor capacity 36 to NBT-imported
Chests. Both hosts fail the same cold prefix; those callback branches receive no
execution credit. Original client/server Code, existing native implementation and
the final unchanged input recipes establish the correct imported capacity 27.
Only that fixture expectation and its explicit source pins change; all other
ownership checks remain. At that earlier checkpoint, the production runtime was unchanged.

The final nine-test selection passes Windows in 60.17 seconds and sanitized Linux
in 25.84 seconds. Frozen broader regressions pass **Windows 103/103 in 206.96
seconds** and **Linux 101/101 in 127.93 seconds**, without skips or unrun tests.
Both builds and exact clang-format 18.1.3 over 2,283 files pass. Both new actual
GCC syntax recipes pass; the sole changed lookup fixture passes again. Normal and
optimized Python each reject 350 transport corruptions, 140 altered retained
payloads, seven literal changes, four changed bundles and three actual whole-root
loss/replacements; a separate control preserves the first failure. Every returned
native child retains exact streams/capture JSON, unchanged literal inputs and
source/product/helper/six-table guards. Only its real eight-byte session.lock
addition is allowed.

These are finite native component controls. Foreign World/joint Store, canonical
NULL Chunk.d construction, arbitrary caller/unwind and descendant graph ownership,
complete SL flight, whole frames and FPS remain open. Linux's two unavailable CPU
Arrow drawing cases receive no credit. No new original JVM or visible game run
accompanied this increment.

## Owned World acquisition and TileEntity calls

The [owned query component](world/world-acquisition-execution.md) shares actual
get/acquire, activation and TileEntity bodies. Explicit evaluated-World scopes,
first native ownership errors and fixed pending query outcomes preserve real
failure lifetimes without changing public error layouts or replaying source work.

Both native hosts pass 193 checks in four fresh kernel processes: empty cold/cache,
source callback failure, native callback failure and first-owner refusal/retry.
The source inputs, constructors, import, Tile Map registration and Entity callback
are real. Each final process preserves all three authored files, its complete
capture and source/product/helper/six-table guards. Normal and optimized Python
each reject 168 corrupt protocols, 80 retained payload changes, seven literal
changes, four changed bundles and three actual whole-directory loss/replacements.

Frozen regressions pass **Windows 94/94 in 146.51 seconds** and **sanitized Linux
92/92 in 94.01 seconds**, without skips or unrun tests. Both builds pass. Exact
clang-format 18.1.3 checks 2,281 files; thirteen actual GCC recipes pass syntax
checks, with the sole changed fixture rechecked after its final lifecycle fix.
Initial MSVC and Windows region-readback failures remain retained. Native file
equality runs after existing checked teardown closes its cached region handle;
production sharing and full-file preservation remain unchanged.

These controls enter Tile Map registration, not cold owned Tile lookup/lazy
construction or a malformed source load through the new kernel entry. Unjoined
loader/import/generation/population caller lifetimes, foreign World/joint Store
composition, complete SL flight, returned frames and FPS remain open. Linux's
two unavailable CPU Arrow drawing cases receive no credit. No new original JVM
or visible game run accompanied this increment.

## Nested World ownership and Entity activation

The [execution component](world/world-execution.md) uses stable fixed World and
lease slots, exact generation tokens and an entered Entity activation body
shared with legacy calls. No Entity field or public diagnostic layout grows.
Both hosts pass 181 nested-owner checks, 310 actual activation checks across
twelve cases, 76 real source-loader checks and 47 actual source-load/cache
checks. Normal and optimized Python each reject 173 changed transports, seven
literal input maps and 96 missing or altered retained captures.

Actual controls first fail after genuine cleanup with a held callback or copied
loader still current. An intermediate fix then fails the genuinely reached
malformed-held branch. The final owner passes the same fixture/controller bytes
on both hosts. Initial fixture compiler failures remain retained; strict flags
stay enabled. Native callback and cleanup failures preserve their distinct causes.

Frozen regressions pass **Windows 88/88 in 121.08 seconds** and **sanitized Linux
86/86 in 91.19 seconds**, without skips or unrun tests. Both builds pass. Exact
clang-format 18.1.3 checks 2,274 files; nine actual Linux compilation recipes
pass GCC syntax checks. Linux's two unavailable CPU Arrow drawing cases receive
no credit. Complete kernel/TileEntity caller joins, SL flight, returned frames,
original audiovisual equality and sustained FPS remain unfinished or unqualified.

## Protected World callback ownership

The [ownership component](world/world-access-ownership.md) transfers an actual
active callback right into precharged storage before dispatcher release. The
single evaluated-World owner and real Entity-sound/particle joins preserve
borrowed failures through diagnostics; complete Arrow flight and nested World
acquisition remain unfinished.

Both hosts pass 326 native handoff checks and 148 execution-child checks. The
same reentry fixture fails before the release preflight fix and passes after it.
Normal and optimized Python each reject 34 corrupt transport envelopes. The
frozen regression selection passes Windows 78/78 in 96.77 seconds and sanitized
Linux 76/76 in 84.74 seconds, without skips or NotRun. Linux's minimal client
graph does not register the two CPU Arrow drawing cases and receives no credit
for them. Both builds, formatting of 2,267 files with clang-format 18.1.3 and
six-unit GCC syntax checks pass. Actual RenderGlobal baseline controls pass
342 checks and eight unchanged finite sky-change rows on both hosts.

The Linux client dependency graph and the full Windows Create World graph were
exercised. These controls add no original JVM replay, completed graphics
constructor, returned game frame or sustained FPS measurement.

## Arrow inherited base and lazy Math

The [base component](entity/arrow-base.md) reuses the actual inherited body and
material scanners. A private execution context activates and retains Math only
at a reached IN use. It adds no complete SL flight or World-tick dispatch.

Both hosts pass **136 total Arrow base fixture checks** in five groups and
**32 Math execution ownership checks**. The expanded water control completes
a genuine air base call before entering water, then observes one sound,
eleven bubbles and eleven splashes through a real native WorldAccess adapter.
It checks every callback's raw arguments and Random position, 57 own draws,
unchanged World Random, 22 particle iterations and the final water stores.
Native FP controls separately cover cold FD4 array publication, hot scanner
refusal and the earlier full-base bounds13 refusal with Math still COLD.
Null Registry/World ordering, fire/lava/void, particle limits, null sound,
unused retirement, sticky failure and checked owner release are also covered.

The exact frozen selection passes **Windows 57/57 in 67.50 seconds** and
**Linux 55/55 in 66.32 seconds**, without skips. Linux uses Clang Debug with
ASan/UBSan, leak detection and halt-on-error. Both focused builds and GCC syntax
checks over six changed C units pass. Exact clang-format 18.1.3 checks all 2,261
C source/header/fragment files; after the final declaration fixes, the sole changed C fixture passes
again and the other 2,260 stay byte-identical. The unchanged public diagnostic
size guards compile and execute. All 5,802 declared files, six admission tables
and 20 changed inputs match before and through terminal results. Only later
documentation and its admission records change after execution.

The initial Linux build exposed a missing private Registry definition include.
The expanded fixture's first GCC pass then exposed a signed cursor snapshot
and a shadowed cleanup variable. Both failed attempts remain retained; the
fixes preserve the assertions and are included in the final successful runs.
No new original JVM, visible game, returned frame or FPS measurement ran.
The broader local suites below retain their earlier source scopes.

## Arrow inherited collision boxes

Genuine held READY client Arrows now execute inherited literal-null candidate
and moving collision virtuals at their reached World query calls. The
[source map](reference/collision-boxes.md#arrow-inherited-null-bodies) pins both
complete methods; the [ownership contract](world/collision/boxes.md) describes
the native phase/hold admissions separately from the source bodies.

The new fixture fails against the old callee at its first compound Arrow-query
assertion. That actual process and all 68 captured files remain
retained. The failed process emits assertion diagnostics without sanitizer or
cleanup-refusal diagnostics; it does not emit a separate exact-callsite record.
The same fixture then passes **794 checks** per host with the production patch.
It covers actual duplicate Chunk/R occurrences, null results followed by the
independent moving call, identity exclusion, nullable/different stored Worlds,
a separate client class owner, Minecart/Ghast frontiers, genuine RAW/failed
constructors and restored native counter-fault controls. Held views block
retirement, later calls mutate the same K identity, and the existing terminal
collector completes without invented cleanup stores.

The frozen focused cohort passes **Windows 51/51 in 59.22 seconds** and
**Linux 49/49 in 60.14 seconds**, with exact selected names and no skips.
Linux uses Clang Debug, ASan/UBSan, leak detection and halt-on-error. Both
focused builds pass; all 5,795 declared source files, six admission tables and
11 changed execution inputs match before and through terminal results.
Exact clang-format 18.1.3 checks 2,257 files. GCC 15.2 syntax checks pass both
changed C units using their actual headless compile recipes. This is focused
local coverage; the complete local-suite result below retains its earlier
Skeleton source scope. No new original JVM, game frame or FPS run occurred.

After the earlier complete suite finished, 384 pinned, reproducible Linux ELF
outputs were removed to free 6,701,158,400 allocated bytes. The cleanup preserves
45 products, all selected targets, every object/archive, all subdirectories,
fixtures and raw evidence. Exact hashes, current link recipes and the retained
632-test terminal proof were checked before removal; retained products and
proofs were checked again afterward. The current focused products were then
rebuilt normally from the frozen source.

## Skeleton firing and inherited Arrow predicates

The [complete FR189 parent](entity/skeleton-firing.md) uses the actual Creature
II97 route, genuine Arrow constructors and both headings, separate Skeleton
sound entropy, real World publication and the cooldown/facing tail. The
[original packet](../tests/reference/entity/skeleton_fire/README.md) retains
96 calls across two ordinary and two passive VMs: 60 normal returns and 36
exceptions. Its four-VM common domain agrees on 9,270 scalars; six additional
passive-local profiles agree on 252. Original ordinary rows keep their
unobservable Arrow fields null.

Windows and sanitized Linux each execute 23 native profiles. Twenty-one
complete outcomes, 14 normal returns and seven null-reference exceptions,
match 7,929 scalars. Profiles 15/17 contribute 816 matched native callback
failure-prefix scalars; their authored Java Throwable details remain
source-only. Six passive-local Arrow profiles match another 252 scalars.
The native emitter passes 4,768 checks per host. Eight authored firing groups
pass 704 checks; the earlier 702-check cohort remains retained. Default
constructor entropy stays independent, with each run's actual Gaussian/cache
and heading arithmetic checked. The literal callback reseed is a declared
input, separate from those default streams.

Profile 21 is explicitly unexecuted natively before FR entry. The publication
API admits a different construction World, but the single-World collector
cannot retire the resulting cross-World graph. There is no native prefix or
outcome credit for this profile and no source-field rebinding to force cleanup.
Arrow ticking/collision/pickup, a natural Skeleton encounter, a game frame,
original audio and FPS remain unqualified.

The actual null WorldAccess sound invocation now produces a value-only source
null-reference failure after the Entity-coordinate arguments at FD53. It
retains/releases without inventing a concrete producer. The callee regression
first fails, then passes 313 WorldAccess checks. Item use, lever placement and
scheduled draining also classify this reached failure through the shared
helper; their actual-callee regressions preserve the earlier failures. Genuine
READY held Arrows now execute inherited h_/i_ false virtuals, with current
constructor/predicate controls passing 237 checks. Queries keep their actual
candidates; this does not complete the other collision virtuals.

The first Windows fixture build failed with C4701 for `observer` in
`lever_controls.inc`: a failing CHECK can jump to cleanup before its initializer.
Moving initialization before that path fixed the fixture. The first full Linux
build then rejected the unchanged NBT layout guards: public heading argument
fields enlarged the Arrow call arm from 464 to 496 bytes and the complete NBT
error from 568 to 600. Actual arguments now use an optional private 32-byte
observer at the one entered heading body. Public Arrow errors remain 464
bytes, Mob call details 464 and Entity NBT errors 568. No public budget guard
was relaxed, and both failed opportunities remain retained.

The final frozen Source3 cohort passes both complete builds and both twelve-test
focused selections. Complete configured inventories pass Windows **777/777**
in **1,414.89 seconds** and Linux Clang ASan/UBSan **632/632** in **1,482.27
seconds**, with no skips or missing registered names. Linux enables leak
detection and halt-on-error. All 5,795 declared inputs and the six separately
pinned admission tables match their frozen source on both hosts. Formatting
passes 2,257 files. GCC 15.2 syntax-only checks pass the 16 changed/new headless
C units represented by actual Linux recipes, with empty streams and at most
two compiler processes. The client-only `render_global_access.c` has no recipe
in that restored Linux build and is explicitly uncovered by this syntax check.
No GCC runtime was executed by it. Full-suite elapsed times include concurrent
hosts and the new WSL toolchain; they provide no performance qualification.

The published Skeleton increment `0a191cd1` passes [hosted run 42493606126](https://github.com/frankischilling/minecraft-c/actions/runs/42493606126):
Windows **787/787**, GCC **846/846**, Clang **846/846**, and formatting.
All four actual checkouts used merge `ee5d45f8`, whose tree matches the published
commit. Windows selected its available compiler cache; the hosted download-failure
fallback was not entered. This result qualifies that published tree.

## Arrow persistence, rendering and direct damage

The [Arrow NBT packet](../tests/reference/entity/arrow_nbt/README.md) retains
four unchanged original VMs with 48 calls each: 44 representable profiles and
four source-only Map/setter faults. Its 192 actual calls contain 108 returns
and 84 exceptions. Both passive journals preserve 3,107 ordered events and
38 live Code pins. Windows and sanitized Linux each match 7,659 selected
scalar positions. Independent constructor entropy, raw exclusions, mutable
Java writer destinations and immutable native outputs remain explicit. Eight
native groups pass 166 persistence checks per host, including real legacy
Chunk load/adoption and committed save with independent decoding. The source
Store transport remains a separate qualification boundary.

Direct-Arrow Player damage passes 77 native checks on each host. It performs
separate shooter reads at GS117/127 for the ally-helper local, keeps the
original Arrow for LS158, preserves difficulty-zero/health early returns and
retains owner failures at their reached sites. This is separate from natural
SL tick damage, which passes its stored Living shooter directly.

The [renderer contracts](entity/arrow-rendering.md) use authored textures and
real MC/NW/Display owners. Fifteen fresh Windows processes pass 3,087 checks,
covering six actual source quads, raw Tessellator words, current normals,
matrices, texture work, active receiver replacement and failure prefixes.
The recorded device is NVIDIA RTX 3060, OpenGL 3.3, driver 581.42. Hidden
windows use the requested monitor-2 bounds. The 53-check CPU path passes
Windows and a separate Clang Debug Linux client with ASan/UBSan and leak
checking. Thirty-seven pure receipt/geometry/transport corruptions are refused.
No executed original MC draw, pixel equality, natural encounter or FPS follows
from this authored native coverage.

The initial renderer CPU fixture reached TH494 with a cold Block prerequisite;
the retained typed cause is the Item constructor's null receiver. Setup now
runs the genuine Block initializer outside the observed Arrow body. Its next
native capture returned normally with 53 checks, but the controller expected
the device bootstrap print order. The exact CPU order was corrected, with raw
failure and processing-only receipt retained. Test-only secure temporary-file
and OpenGL link failures are also retained. Four other Arrow wrappers now
reject Boolean/float count and budget receipts; the new controls first fail,
then pass normally and under optimized Python without changing source inputs.

The first frozen execution delta contains 57 files and six separately frozen
admission tables. The complete configured Linux headless suite passes all
626 tests in 299.20 seconds under ASan/UBSan, leak detection and halt-on-error,
without skips. Windows passes 770 of 771 in 331.93 seconds. Its Player
sleep-NBT parent exits1 during case27 preparation at the World entity/player
count assertion, before NBT entry. Complete native streams and receipt identify
that boundary. Seven isolated replays pass. A subsequent fixed twelve-run
instrumented cohort retains two preparation failures and ten passes. Both
failures first contain genuine ItemEntities immediately after World
construction, before explicit Chunk acquisition or Player construction.

The sealed producer calls the 320-byte direct-metadata World constructor
`fd(WT,String,XA,long)`. The fixture instead selected the 427-byte
load-or-create overload `fd(WT,String,long,XA)`, whose new-world spawn search
can generate and populate distant Chunks. The existing native direct-metadata
overload matches the producer. A regression now pairs actual native BEFORE
`FD.s` with unchanged original BEFORE `fd.s`, in addition to every existing
within-call guard. Processing retained successful native output first rejects
the wrong constructor at case0 (`true` versus original `false`). A pure control
also changes that field consistently across before/after/retired snapshots so
within-call preservation alone cannot conceal the wrong bootstrap. The fixture
correction removes all temporary instrumentation and changes only the selected
constructor overload. Fresh complete configured suites then pass Windows
771/771 in 580.30 seconds and Clang Debug Linux headless 626/626 in 578.32
seconds, without registered skips. Both use parallelism 2; Linux retains
ASan/UBSan, leak detection and halt-on-error. The exact 66-file execution delta
and six admission tables stay frozen through both terminal results. Both
complete builds pass; clang-format 18 checks 2,254 files, and strict GCC C17
syntax checks cover 15 units, including the affected Player fixture. The
corrected forty-row parent matches 9,949 source scalars, 58 active sites and
7,600 within-call unselected cells. Normal and optimized Python on both hosts
reject 350 authored corruptions and accept five declared scope controls.

Earlier hosted c0d4589e has no native detail in its retained Clang log and
remains independently unclassified.

## Saved Zombie monitor-2 encounter

After the desktop becomes idle, the saved-Zombie scene reaches a real GZ61
hit, health 20 to 15 and statistic2021 plus 5. Its first native process completes
448 checks, returned terrain/HUD, SDK pause/save/title and checked cleanup on
monitor 2. The controller then rejects the independent NBT readback. Its raw
failure, process output, screenshots and World remain retained.

Two controller assumptions were wrong. Authored empty Inventory input uses
Compound element type 10, but the [original List serializer](reference/nbt.md)
forces empty wire lists to type 1; both the paused snapshot and committed save
correctly contain type 1. A separate final-World assertion counted all saved
Entities when it claimed to require one saved Zombie. That World also contains
a Pig above natural grass in Chunk (8,-9), outside the authored Glowstone ring.
The source's cumulative spawning offsets permit such a boundary crossing;
the successful Pig candidate and Random history were not observed. Initial
one-Zombie input and the native Player-plus-Zombie load assertion remain strict.

Both regressions go red before their corrections. Saved output now requires
exact empty type 1 while authored input still requires 10. The earlier reader
requires one saved Zombie and compares selected paused tags. The later extension
below admits additional Zombies while requiring one complete target match.
Every additional Entity and saved Chunk remains inventoried,
including its raw digest. No population or Random state is suppressed. Pure
fixture tests pass normally and under optimized Python on Windows and Linux.
Processing the unchanged first native capture then passes every NBT, statistic,
unrelated-file and screenshot check; it supplies no new process execution.

One fresh corrected opportunity passes the complete controller and 509 native
checks. Both frame/canvas windows are 854x480 at (-1387,280), inside physical
monitor 2's usable (-1920,0,1920,1040) bounds. Independent NBT confirms time13004,
awake Player health 15, empty Inventory, one surviving Zombie health 20 and
exact paused-to-committed tags. Statistics independently confirm 2021=5. All
385 saved Chunks are inventoried; this opportunity has no additional Entities.
Actual hit, pause and title screenshots pass, and both windows are absent
after checked cleanup. Source, product and imported-resource hashes remain
unchanged throughout. The native product is unchanged from the full-suite
cohort; only the controller and its admission records change afterward.
This is a prepared saved hostile encounter, without natural-spawn, original
whole-frame/audio, unrestricted play or FPS qualification.

A later fresh monitor-2 encounter passes the complete controller and 435 native
checks. Both 854x480 windows are inside physical monitor 2, with genuine native
focus. Actual creature behavior deals 5 damage, Player health falls from 20 to
15, and statistic2021 increases by 5. Terrain/HUD, SDK pause, Save and Quit,
independent saved NBT/statistics, three screenshots and checked window cleanup
pass. All 384 saved Chunks remain inventoried, including the target Zombie and
an additional Creeper in Chunk (4,-9). The 5,890 source files, 413 imported
asset files and native products remain unchanged through this fresh opportunity.

The preceding opportunity completes 430 native checks but fails the Python
readback's demand for exactly one saved Zombie in the entire World. Its retained
save contains the target in Chunk (0,0) and another Zombie in Chunk (6,-9).
The correction selects exactly one complete paused-NBT target record, comparing
all keys, tags, list items and value types; missing, ambiguous or altered targets
fail. Species totals and every additional Entity remain reported. Normal and
optimized Python controls cover these cases, including bool/int confusion.
Processing the unchanged retained capture then passes the corrected readback;
the original controller result remains FAIL. The later 435-check result
comes from a separate fresh scene, with no gameplay, input or Random repair.
This qualifies the prepared encounter, without FPS, unrestricted combat or
original audiovisual qualification.

## Arrow constructors, heading and terminal ownership

The [complete original packet](../tests/reference/entity/arrow_construction/README.md)
executes all three unchanged SL constructors and the entire heading helper in
two ordinary and two passive JDI VMs. Each completes 40 calls: 37 returns and
three actual null-reference exceptions, including two failed constructors and
the heading's null Random receiver. JDI retains the genuine failed constructor
receiver; ordinary Java's inaccessible failed receiver remains explicitly absent.
No original source method, field, return or bytecode is replaced by the observer.

Windows and Clang Debug ASan/UBSan Linux each match 4,396 selected scalar
positions. Default constructor entropy and jitter-derived values remain
independent; within-run checks verify actual Gaussian arithmetic, cache/rejection
consumption and unchanged World/shared Math/shooter state. Seeded standalone
headings compare all three actual Gaussian returns directly, including zero
speed/spread where final motion could otherwise hide a wrong local value.
The 3,256 JDI events provide source-only order evidence. Raw exclusions, separate
row-zero bootstrap scope and the processing-only addition of actual Code
inventories are documented in the packet; no synthesized native event journal
or whole-bootstrap equality is claimed.

Native controls separately pass 215 constructor/heading and 1,067 terminal checks
per host, including source/hold mismatches, replacement/refused retain, failed
owners, active calls, duplicate roots, external ownership, pin ceilings,
cross-World admission and Arrow-to-Mob cycles. The first Windows build exposed
two fixture compile issues; the first Linux build exposed a missing explicit
SIMD header. Test-only fixes preserve every declared case and runtime body.
Fresh four-test runs pass Windows in 3.77 seconds and sanitized Linux in 1.59
seconds, without skips. The earlier failed builds remain retained. Final
configured suites pass Windows 760/760 in 379.36 seconds and sanitized Linux
617/617 in 397.26 seconds, without registered skips. Both complete builds pass;
clang-format 18 checks 2,246 files and strict GCC syntax checks pass all nine
changed C translation units. The 53-file execution delta and six admission
tables retain their prelaunch hashes through both terminal results. No loaded Arrow, natural
Skeleton encounter, Arrow save/load, frame or FPS qualification follows.

## Retained native process failures

Hosted [run 42476294517](https://github.com/frankischilling/minecraft-c/actions/runs/42476294517)
of `9401be4b` passes formatting and 840/840 tests each on GCC and Clang. Windows
passes 779/781. Its real Player sleep-NBT replay passes all forty rows; only
`tools.player_sleep_nbt_parent_diagnostics_normal` and its optimized counterpart
fail, both before their mocked process is invoked. The failure-only artifact
upload now executes successfully and retains complete CTest logs and the native
parent's report, capture and streams, with no copied Worlds, resources or binaries.
The actual tested merge tree matches the published tree. Windows successfully
downloads and selects sccache; the hosted failure-fallback branch remains unexecuted.

The pure diagnostic fixture kept its temporary root's lexical spelling while
the wrapper resolved the reference directory before mocked module dispatch.
A valid alternate path spelling reproduces the same zero-process-call failure
on both hosts. The regression goes red before canonicalizing the fixture root;
all nine controls then pass normally and under optimized Python on Windows and
Linux. Existing completion, diagnostic-output and retained-receipt checks remain.
The wrapper, game runtime, original producers and recorded native outputs are
unchanged. Hosted [run 42478186878](https://github.com/frankischilling/minecraft-c/actions/runs/42478186878)
of repair `3079a3d2` passes all four jobs: formatting, Windows 781/781, GCC
840/840 and Clang 840/840. Complete checkout logs identify merge
`6ce8c96160912d782cc581ee28c63c4aecc7421c`, whose tree
`a7c88ff6eaf87de1ea00ec7b56651351d7105aa5` matches the published commit.
The successful Windows cache download still leaves the hosted failure-fallback
branch unexecuted.

The repaired readiness head `c0d4589e` passes hosted formatting, Windows 761/761
and GCC 819/819. Clang passes 818/819 in
[run 42460583281](https://github.com/frankischilling/minecraft-c/actions/runs/42460583281),
failing `entity.player_sleep_nbt_parent` at the generic native process/stream
inventory guard. Its native exit, stderr and capture receipt were not exposed
in the retained job log, and that workflow retained no capture artifacts.
The native cause is unknown; no timeout, sanitizer or runtime diagnosis follows
from that message alone.

The wrapper now prints bounded failure details and the retained output paths,
copies attached controller receipts into its report, and re-raises the original
error. All successful-body parsing/comparison, completion guards and final
integrity checks remain unchanged. Eight pure controls exercise returned failures,
controller exceptions, missing/large stderr, large receipts and diagnostic-output
failure on Windows and Linux, normally and under optimized Python. The pre-fix
diagnostic-loss cases remain retained. These tests qualify reporting, not the
unknown native cause.

Failed hosted test jobs now retain the complete CTest logs and the sleep-NBT
parent's report, bounded-process receipt and stdout/stderr files for 14 days.
The pinned upload step excludes copied resources, World files and binaries.
Its first hosted upload is recorded above. The first Arrow configured cohort passes
Windows 758/758 in 416.37 seconds and sanitized Linux 615/615 in 395.51 seconds,
with every registered test passing and the exact 49-file/six-table freeze intact.
The additional failure-reporting controls and workflow changes follow that frozen
cohort. Fresh complete suites then pass Windows 760/760 and sanitized Linux
617/617, qualifying their current registration with the separate 53-file freeze.

## Mob benchmark readiness path identity

The hosted `8e2b9b3c` run
[42457904291](https://github.com/frankischilling/minecraft-c/actions/runs/42457904291)
passed formatting and all 819 GCC and 819 Clang tests. Windows passed 759/761;
both Mob diagnostic benchmark parser modes failed at the glob-stamp input lookup.
Dependency keys expanded the Windows short path while the stored script/stamp
names retained its lexical spelling.

The regression uses the existing complete BuildReadiness fixture and calls
`verify_readiness` with the equivalent `build/../build` path. It reproduced the
same KeyError on Windows and Linux before the production fix. The verifier now
uses `native_path` for the glob script and stamp, matching dependency/input keys.
It still checks the exact generated command, input hashes/timestamps, untouched
graph copy, glob output and actual no-work dry-run result.

```text
python -B -m unittest discover -s tests/tools/entity -p test_benchmark_mob_tick_diagnostics.py
python -B -O -m unittest discover -s tests/tools/entity -p test_benchmark_mob_tick_diagnostics.py
```

Both commands pass all 31 pure tests on Windows and Linux. The targeted
regression also verifies canonical script/stamp keys and the byte-identical
retained graph. These synthetic tests mock tool queries; no native build,
benchmark process, original JVM or new timing cohort runs. Earlier benchmark
producers and the lossless report remain unchanged. Hosted qualification of the
repaired head is pending.

## World and Mob diagnostic storage

The World success path writes the same fully initialized output directly,
retaining only its actual value observation. The internal Mob path uses the
World's working cell and an optional fixed environment/action workspace. Public
Mob entries retain independent diagnostics. No Source getter, simulation step,
callback, hold or selected failure is removed to obtain these storage changes.

Production and each of four independently linked algorithm combinations pass
the same six actual owner profiles, 943 native checks each, on Windows and
Clang Debug Linux with ASan/UBSan, leak detection and halt-on-error. Profiles
cover fresh poisoned attempts, native admission, environment/action and parent
failure precedence, actual damage, pending wake cleanup refusal/retry, null
outputs and whole FD.g reserve-bypass state. The bypass models a missing
reservation; it is not an injected malloc-failure opportunity.

An actual action callback rejects same-Mob reentry, enters another Mob and a
nested World update, and retains the outer action bytes. A nested Pig update
with action budget zero reaches its genuine selected failure; the outer action
continues with its original positive budget. A World hit followed by a quiet
Pig verifies that a fresh Mob cell cannot carry prior hurt credit. The earlier
original Monster comparison and genuine World cleanup tests pass on the new
runtime as well. Normal and optimized reader controls cover malformed native
transport, source manifests, configuration freshness, stale products and input
copy corruption.

The [CPU document](performance/mob-tick-diagnostics.md) and its lossless report
retain all sixteen balanced serial processes: 2,352 measured intervals,
224 warmups and 41,216 actual FD.g returns. The build graph binds one identical
workload object, crossed World/dispatch objects and identical ordered common
archives. Actual linker maps reject accidental production-object extraction.
Both dispatch algorithms use the same passive benchmark counter, and workspace
rows require the real nonnull reservation. All 14,557 input guards and 422
retained product/build-metadata identities pass independent verification.

The first native CPU attempt fails before interval zero because its fixture
mistakes serialized HeightMap 64 for nonserialized minimum height 64. A copied
input probe finds actual zero, matching the original constructor/load path.
Only that expectation is corrected; every plane and HeightMap check remains.
The failed attempt and all raw inputs remain retained. Input preparation then
authors one canonical terrain template and copies exact bytes into separate
files for every fresh World, with template/producer/copy checks; no hardlinks
are used. Every completed process compares source semantics with the first
immediately, and all sixteen remain mandatory for an accepted result.

Pooled busy medians and per-round differences remain observational. The
identical empty legacy/workspace-only path exposes process/layout variation;
it is not a universal error bar or correction. No original runtime elapsed,
full Minecraft frame, loaded combat or FPS qualification follows.

The final complete configured suites pass Windows 751/751 in 371.48 seconds
and Clang Debug Linux 608/608 in 374.32 seconds with ASan/UBSan, leak detection
and halt-on-error. Neither suite skips registered tests. Both complete builds
pass; clang-format 18 covers 2,238 source/header/fragment files and strict GCC
syntax checks pass all 14 changed C translation units. The exact 37-file
execution delta and six admission tables retain their prelaunch hashes through
both terminal results. Publication summaries and their admission refresh remain
separate from the frozen execution archive.

The first complete diagnostic cohorts pass Windows 751/751 in 382.29 seconds
and Linux 607/608 in 371.65 seconds. Linux LeakSanitizer finds one 296,600-byte
reservation in the mount fixture's direct internal World scope. That fixture
called the genuine update body and freed the scope/parent ledger, but omitted
the new optional child allocation. Production World runners already free it.
An audit of all scope constructors and active-Mob callers finds no other
allocating direct owner. The fixture now frees its own reservation after the
source calls return. No runtime, source input or benchmark adapter changes.
Focused mount checks then pass Windows and sanitized Linux; the failed cohort
and leak trace remain retained. Fresh complete cohorts qualify the repaired
fixture and its separately refreshed admission tables.

## Monster melee damage

The [32-row original packet](../tests/reference/entity/monster_damage/README.md)
and [source map](reference/monster-damage.md) qualify the entered
`GZ.a(Entity,float)V` parent independently of the loaded AI caller. Four unchanged
original VMs agree on 46,903 selected scalars, 19 normal parent returns and 13
exceptions across 32 calls. Windows and Clang Debug ASan/UBSan Linux each match
46,828 shared positions; 75 original message/stack positions remain unpaired.
The actual parent discards both true and false child results and reaches 65.
Native fixture checks total 10,026; portable normal and optimized readers each
pass 713 stream checks, 2,718 passive events and 1,025 corruption refusals.

The initial Windows comparison failed because the observer's exact-class
Monster predicate omitted inherited damage on genuine Zombies. Its 64 missing
before/after positions and all raw output remain retained. Correcting only the
finite observer predicate and rebuilding produces the passing fresh comparison.
Original producer/data bytes and runtime behavior are unchanged by that fix.

Nine real caller/producer controls cover normal and false returns,
source/native post-health failures, failed-wake ownership, null diagnostic
output, prior-pending rejection and cleanup refusal/retry. With two actual World
controls, the fixture passes 916 checks on both hosts. Those controls load 25
normal terrain Chunks, publish both genuine entities and execute the actual
World Entity tick. Success preserves GZ61/65 health/stat values after the top
diagnostic reset; failed wake preserves its first cause and observations across
native retirement refusal and retry without replay. The initial fixture
retained its external Zombie occurrence during World disposal; the runtime
correctly refused terminal cleanup. Both failures remain retained, including
the Linux capture's two-MiB stderr limit after the consequent leak report.
Releasing the caller occurrence before checked World disposal fixes only the
fixture. Fresh complete controls pass Windows in 2.53 seconds and sanitized
Linux in 1.17 seconds with empty stderr.

The complete configured suites pass Windows 742/742 in 373.84 seconds and
sanitized Linux headless 599/599 in 368.16 seconds, without registered skips.
Both use four workers. Windows builds the Release client with display tests
disabled and CPU benchmarks enabled; Linux uses Clang Debug with client
disabled, ASan/UBSan, leak detection and halt-on-error. Both full builds pass.
Formatting covers 2,228 source/header/fragment files. Strict GCC syntax checks
pass 12 changed headless translation units; client menu-loop and visible-fixture
translation units are covered by the Windows build, not that GCC check.

Before either suite launches, the full 5,678-file Linux source audit, both
source-binding checks and the 54-file execution delta verify successfully.
All six frozen admission tables retain their prelaunch hashes through both
terminal runs. A first PowerShell guard falsely interprets an empty mismatch
collection as failure and correctly stops before tests; the Python audit then
enforces a nonzero exit only for actual mismatches. No full suite starts on a
failed preflight.

The exact executed source and six admission tables remain retained separately
from result-summary publication. After both suites finish, the new native
wrapper alone changes CRLF to LF. Its full AST including source positions and
its compiled code at optimization levels 0/1/2 compare equal. The original
CRLF file remains retained. Both hosts then rerun all 916 controls successfully
with the LF wrapper, Windows in 2.49 seconds and sanitized Linux in 1.46 seconds.
Runtime, CMake and native fixture bytes are unchanged; publication admission is
refreshed separately for the wrapper and these result summaries.

All seven earlier focused
Linux tests pass under ASan/UBSan with leak detection and halt-on-error in
4.34 seconds. The later sections retain the exact scopes of earlier completed
increments.

The separate visible fixture uses `mc_test_client_zombie_damage` and
`tests/tools/client/test_zombie_damage.py`, with imported local assets. Its
normal and optimized input controls independently validate 289 lit stored
Chunks, exactly one canonical saved Zombie and the awake unarmored Player.
The first native opportunity opens both windows within physical monitor 2,
then stops before World selection: the Remote Desktop client owns foreground
focus and SDL reports no keyboard focus. The failed opportunity remains at
`build-windows/zombie-damage-scenes/zombie-damage-jzpnsb_h`; it receives no
loaded-combat, presentation or FPS credit. No focus recovery or source repair
is added to turn that failure into a success.

## Incoming Mob damage and Player ally alerts

The final complete configured cohorts, including the compact Byte diagnostic,
pass Windows 736/736 in 331.75 seconds and sanitized Linux headless 593/593 in
290.07 seconds, without registered skips. Both use four workers. Windows is
Release with client and CPU benchmarks enabled, display tests disabled. Linux
is Clang Debug with client disabled, ASan/UBSan, leak detection and halt-on-error.
All six admission tables retain their prelaunch byte hashes. Their frozen copies
were saved after the Windows launch and verified against the already recorded
prelaunch refresh hashes; Linux relaunched after complete input validation.
Result-summary publication admission is updated separately afterward.

An earlier Linux attempt started despite a failed preflight and was stopped
after twelve completed tests. Its partial log receives no full-cohort credit.
The complete 5,654-file audit found exactly one stale copied file,
`docs/wiki/Home.md`, and no runtime mismatch. Its old bytes remain retained;
repairing that documentation copy permits both the whole declared-source audit
and source-binding checker to pass before the accepted Linux run. Windows source
inputs remained unchanged throughout its accepted run.

The [shared ally-alert body](entity/player-ally-alert.md) now serves incoming
Living damage and outgoing attack. Four unchanged original VMs each complete
40 prepared calls: 32 damage calls and eight direct helper calls. Each retains
19 normal returns, 17 null exceptions and four class-cast exceptions. The
[packet](../tests/reference/entity/player_ally_alert/README.md) preserves the
declared watcher type separately from null or Integer payloads and includes
genuine Ghast construction. No World tick executes in these components.

Fresh Windows and sanitized Linux opportunities each match 57,580 shared
scalars across all 40 outcomes and pass 11,382 native fixture checks. Another
111 original exception-message/stack positions remain unpaired. Independent
constructor entropy is retained; each call's own stream consumption and sound
arithmetic are checked separately. Windows retains
`ally-alert-comparison-p5_i7eny`; Linux retains
`ally-alert-comparison-940r_fxe`. Their complete output hashes differ and are
recorded in the [source notes](reference/player-ally-alert.md). Portable normal
and optimized Python controls each pass 895 stream checks, 4,134 passive events
and 1,201 corruption refusals. The bounded native transport requires exact
constructor/case/footer output, empty stderr, complete pipe capture and checked
cleanup; snapshots have an 8 MiB extent limit.

The first real incoming-Skeleton regression stopped at the missing GS144 body
with health 20. Its implemented route uses the actual full application,
session, World and statistics writer, reaches health 16 and records damage 4.
Native controls retain a failed child without an error output, reject another
damage invocation, refuse damaged native bounds metadata, retry cleanup and
clear a copied error view after another sink consumes the child. BUSY and
cleanup refusals remain native while the original helper exception survives.
The migrated Windows selection passes ten tests in 4.97 seconds. Sanitized
Linux passes eleven, including the original comparison, in 7.72 seconds with
ASan, UBSan, leak detection and halt-on-error.

The first complete configured cohorts retain one failed authored Saddle control
on each host: Windows passes 735/736 in 396.34 seconds and sanitized Linux
592/593 in 385.35 seconds. That control changed only the declared watcher type
to simulate a wrong boxed value. The corrected control supplies an actual
Integer payload while retaining the declared type, and keeps its original
class-cast/source-site expectations. Added metadata-only and null-payload
controls distinguish successful Byte use from null unboxing. The focused
correction passes on both hosts; the earlier complete cohorts remain failed.

The corrected complete cohorts pass Windows 736/736 in 387.87 seconds and
sanitized Linux 593/593 in 392.29 seconds without registered skips, with four
workers each. Their six admission tables remain byte-identical to the saved
pre-cohort copies. These cohorts precede the subsequent compact Byte diagnostic
change; they do not qualify later source changes by inheritance.

That later refactor removes the successful overlay's full effect-tree clear.
One compact entered Byte read reports its exact written scalars and failure
stage; only failure materializes the full diagnostic, without another getter.
Eleven actual Item/Falling watcher controls cover metadata-only changes, null
receivers/Map/record/payload, Integer and unknown payloads, absent keys and
bounded malformed metadata. Focused five-test selections pass Windows in
5.81 seconds and sanitized Linux in 5.59 seconds, including the 57,580-scalar
original comparison. Hidden native GPU hand controls pass 1,547 outer and 194
arm checks, 64 original matrix profiles with maximum error
`1.1920928955078125e-07`, plus the existing arm/pixel observations. These surfaces
request `hidden=true`; physical monitor2 is enumerated and supplies the startup
hint. This is no visible-frame or loaded-encounter qualification.

Separate classification controls pass 277 checks over 19 authored returned-child
envelopes on Windows. Their World/App and 16 WorldAccess receipt invocations are
genuine; the loader/query envelopes are declared component inputs. These cover
current versus stale status/operation pairs, all four callback receipt slots,
capture refusal/repair and retained first causes. They establish no complete
source-loader execution or original-runtime comparison.

The [earlier retirement CPU cohort](performance/player-ally-retire.md) retains all
2,520 measured calls from 12 serial processes on one compiled observer and
identical ordered core archive graph. Distinct/repeated 1,024-entry Lists fall
from median 4,695.9/4,868.65 microseconds to 21.05/9.4 microseconds. Tiny Lists, insufficient-hold
refusal/retry, source fields and Random preservation pass. Forced optional
allocation failure keeps the previous scan and cleanup result. All 1,901
source/product/resource/region guards remain unchanged. This measures checked
native cleanup, with no loaded-frame or FPS qualification.

A fresh final-core cohort after the compact Byte refactor retains another
2,520 measurements and 48 raw artifact hashes. All 1,902 guards remain unchanged.
Distinct/repeated 1,024-entry medians are 4,559.8/4,723.45 microseconds for the
former scan and 16.2/9.3 microseconds for pointer counting. Both cohorts retain
their separate source/product bindings and complete raw values; no cross-cohort
change is attributed to the overlay refactor.

Earlier failed opportunities remain retained: missing fixture declarations,
the ownership wrapper's old two-banner contract, the comparison observer's
buffered marker order, and benchmark compilation/loaded-Chunk cleanup. The
first forty-row process exits 0 with 11,342 checks but receives no scalar credit
because its output order is refused. Checked observer flushes fix that transport
without changing original expectations. A stale executable invoked after a
failed prototype build receives no credit for the new ownership control.

## Nightmare spawning and loaded night

The exact `372230b4` source passes all four jobs in
[hosted run 42438935164](https://github.com/frankischilling/minecraft-c/actions/runs/42438935164).
Windows passes 743/743 in 470.73 seconds, Clang 801/801 in 520.67 seconds and
GCC 801/801 in 691.85 seconds; formatting also passes. The checked-out synthetic
merge `7939cb9a` and development commit have the same tree,
`39f00591797b71ace61b7ef31d1f59e9b1faf62a`. These jobs qualify that exact
nightmare-spawning tree; later working changes retain separate validation.

The final complete configured cohorts pass Windows 729/729 in 485.57 seconds
and Linux headless 586/586 in 450.24 seconds, without registered skips. Both
run with four CTest workers. Windows builds the Release client, disables
registered display tests and enables CPU benchmark controls. Linux builds
Clang Debug with `MC_BUILD_CLIENT=OFF`, ASan/UBSan, leak detection and
halt-on-error. Neither complete cohort opens a game window. Their five current
admission tables remain byte-identical to the pre-cohort snapshot; the checker
accepts 13,240 entries over 5,612 files. Result-summary publication admission is
updated separately after these cohorts.

The first complete attempts were interrupted by the user before completion.
Their partial logs remain retained. Their tool handles were missing and no
OS CTest processes remained before the fresh complete cohorts began. They
receive no whole-suite credit. The first eligibility ownership selection also
retains its failed test assumption that a producer receipt's final hold is0;
the actual base hold is1 until producer retirement. Corrected controls pass.

The later loaded-night opportunity, after the final ownership fixes, passes
2,072 checks. Its [separate receipt](../tests/reference/client/bed_sleep/receipt-current.json)
records 97 subsequent natural ticks, 88 timer transitions, 162 returned overlays,
CQfalse, dawn, copied spawn, source save/readback and checked shutdown. It
preserves the earlier accepted scene and four failed opportunities. The current
runtime also passes the 39,908-scalar original comparison on sanitized Linux.

The [nightmare component](world/nightmare.md) executes the complete reached
`CQ.a(World,List)Z` body: real Mob constructors and spawn predicates, one reusable
direct-World FW, Bed exits, publication, shared postspawn, Player wake and ambient
sound. Four unchanged-original VMs each execute 28 calls, with 23 returns
(13 true and 10 false), five uncaught exceptions, 180 attempts and 77 searches.
The blocked Player completes all 20 searches; both mixed two-player scenes
complete 21 searches on the same finder. The Spider case publishes and mounts
an actual Skeleton jockey.

The [public packet](../tests/reference/world/nightmare/README.md) compares
39,908 selected scalars. Its native scope is 21 whole returns, including 13 true
results, five source-exception outcomes and two caught-printer prefixes.
The original caught reflection exceptions print and immediately return at
CQ366; native printing remains pending at CQ362. Those two cases compare the
selected mutation prefix and receive no native whole-return credit. Independent
constructor entropy stays independent; World/Math streams, Chunk planes,
Player/Mob state, List effects, finder counts/capacities and observer ordering
retain their declared exact comparisons. Normal and optimized Python each pass
410 constructor arithmetic checks and 1,198 corruption refusals.

The first guarded Windows component replay passes all 39,908 comparisons with
1,658 source/product/input guards unchanged. Separate authored nightmare
controls pass 15,517 checks on Windows and sanitized Linux, including complete
20- and 21-search cases. These retained results precede the later eligibility
ownership and copied-scheduler-borrow cleanup fixes; they do not requalify those
subsequent changes. Original producer identities, current postprocessing sources
and each native opportunity retain separate records.

After the later ownership fixes, a fresh Windows original replay again matches
all 39,908 selected scalars, and the focused eligibility-hold controls pass.
Those focused results have their own source/product opportunity; complete-suite
results are recorded separately when their cohorts finish.

One [Windows SDK loaded-night scene](client/bed-sleep.md) passes 2,086 checks on
monitor 2. Ordinary taps place and activate the Bed; 98 subsequent natural ticks
reach the real default-hostile CQfalse branch, dawn, wake, completed HUD fade,
copied Bed spawn, full source save, independent NBT readback and checked cleanup.
The [frozen receipt](../tests/reference/client/bed_sleep/receipt.json) binds
2,214 source files, two products and 413 imported resources. Four preceding
failed opportunities remain failed. This successful scene also precedes the
last ownership fixes and is historical evidence for its exact captured product.
It does not qualify current modified sources, unrestricted night, general focus
reliability, Linux loaded play, original pixels/audio or sustained gameplay FPS.

The exact preceding `61b29420` tree passes
[hosted run 42288383704](https://github.com/frankischilling/minecraft-c/actions/runs/42288383704):
Windows 735/735, GCC 793/793, Clang 793/793 and formatting of 2,197 files.
Those jobs qualify that preceding tree; the new nightmare and loaded-night
changes inherit no hosted qualification from it. Overall FPS remains unqualified.

## Sleeping-Player damage and ambient sampling

The [damage wake component](entity/player-damage-wake.md) connects actual GS35
with flags `(true,true,false)`. Two fresh original VMs each complete 32 calls:
25 returns and seven first null exceptions. Windows MSVC 19.51 Release and
Linux Clang 18 Debug with ASan/UBSan match
4,748 shared scalars, including the completed wake before a later null-App or
null-Inventory failure. Forty-six Java schema/stack-name positions are explicitly
unpaired. Original binaries, resources and raw attempts remain local.

The native authored controls pass 335,423 checks over four directions and
sixteen additional inputs. These cover optional error output, pending-work
admission, first-cause preservation, refused outer/child cleanup and environment,
travel and movement cleanup sinks. The client cleanup fixture passes 241 checks.
Its additional genuine World/Player/environment/fire chain retains the failed
wake before client cleanup and prevents another run from overwriting it.
The other two nested sinks use declared authored cleanup envelopes; they do not
claim complete source parent execution. No game window is opened by these tests.

A later regression first exposes a new BUSY damage refusal inheriting an old
wake exception. Classification now requires the current effect cause and status;
Windows and sanitized Linux pass the new native-admission control.

The original regression first fails at the explicit GS35 frontier. An initial
test-only assumption of three retained coordinate pins fails; the reached
position route has released one local, and the corrected control requires its
two remaining pins. The new original observer's first MSVC compilation also
rejects `fopen` deprecation; its existing fixture convention now declares
`_CRT_SECURE_NO_WARNINGS` before includes. These failures precede the passing
five-case Windows selection and remain in local logs.

```sh
ctest --test-dir build-windows --output-on-failure --no-tests=error -R '^(entity[.]player_damage_wake(_reference)?|tools[.]player_damage_wake_packet_(normal|optimized)|client[.]player_sleep_tick_cleanup)$'
```

The separate [ambient CPU comparison](performance/random-display.md) retains
eight processes, 336 timings, 32 warmups and both complete 114-profile controls.
Its two workloads execute all 1,000 samples and 6,000 World Random draws per
completed call. Median CPU time falls by 40.4481% for air and 22.8162% for stone.
Eight portable audit methods pass normally and under optimized Python, including
25 changed observations and independent replay of retained RNG/work results.
The optional native benchmark controls create a fresh subdirectory on every run.
These measurements do not establish gameplay FPS, GPU time or whole-CI speed.

The complete Windows public selection first finishes at 707/713 in 244.93
seconds. Six cases refuse stale current-source admission tables after the
private Player layout changes; they do not reach their native observations.
All new cases pass. Historical original producers and sealed native captures
remain independent of the current-source admission refresh.

The first Linux selection passes 12/14 in 27.38 seconds. Its original replay
wrapper refuses the sanitized executable's size before launch, while the CPU
wrapper requires a compilation database that this Ninja build has not exported.
Separate build-product streaming leaves the packet's eight-MiB bound intact;
the original replay and two packet modes then pass 3/3 in 6.34 seconds with
leak detection, halt-on-error and UBSan stack traces. The benchmark wrapper now
reads Ninja's actual read-only compilation database when CMake has not exported
one, pinning its rules and build graph. Its native controls and two portable
modes pass 3/3 in 11.86 seconds on the same sanitized build. These follow-ups do not
relabel the failed selection.

The complete Clang Debug headless Linux build also passes. A separate strict
GCC syntax check passes eight changed runtime/test translation units. Pinned
clang-format 18.1.3 checks all 2,197 C/header/fragment files. These are separate
build, diagnostic and formatting results; they do not establish Linux loaded play.

After correcting current admission and native BUSY classification, the complete
configured Windows suite passes 721/721 in 232.24 seconds. This Release client
build has display tests disabled and optional CPU benchmarks enabled. The
complete Clang Debug headless Linux selection passes 578/578 in 329.10 seconds,
with `MC_BUILD_CLIENT=OFF`, ASan/UBSan, leak detection and halt-on-error. Neither
cohort skips a registered case. The Windows selection includes eight cases
without a public label; the Linux selection includes four. Neither launches a
new game window or establishes graphical play.

All five admission tables retained before these cohorts remain byte-identical
afterward. The independent checker again accepts 13,135 entries over 5,576
current files and separately audits the historical Workbench capture. The
following result-summary edits refresh only the publication map. They do not
rebind either completed cohort, original producer or frozen CPU timing product.

## Player sleeping-NBT continuation

The [Player NBT reader](entity/player-nbt.md) now calls the actual wake at
GS93 and continues through fresh Spawn and DC Score reads. Its owning error
retains an interrupted child and the independent entry Registry. The detailed
World loader, client Load and Respawn retire that work before their graph
dependencies. The compact common diagnostic payload remains 544 bytes;
three independent ownership/view cells make the complete error 568 bytes.

The [new original packet](../tests/reference/entity/player_sleep_nbt_parent/README.md)
records forty cases in two fresh VMs: 29 normal parent returns and eleven
first exceptions per VM. Each records 5,393 original calls, 13,062 events
and 61 entered original Code bodies plus the authored worker. Both native
hosts pass all forty rows, 9,909 typed scalars, 58 active source positions and
7,600 native within-call preservation cells. Their actual fixture totals are
670,991 checks on Windows and 670,904 on sanitized Linux; each completion
footer agrees with its common fixture counter. Both native captures exit zero,
have empty stderr, complete drains, unchanged input/resource hashes and no GUI.
The first replay uses the frozen private packet before its exact public
admission; public packet readers independently pass 93 controls per Python
mode. No original archive or private capture is needed for those reader tests.

An optional developer mode checks a caller-supplied native transport without
launching a native process. Normal and optimized Python each pass 349 authored
rejections and five positive scope controls against the first immutable Windows
sample. Every changed payload reaches the full parser and comparator; complete
ordered rejection reasons match between modes. The five positives check only
within-call entropy/history preservation and consistent alias-token renaming.
This mode supplies no new execution qualification and its private sample is
not distributed or registered as a CI dependency:

```sh
python -B tests/tools/entity/test_player_sleep_nbt_parent.py --controls --native-sample PATH_TO_RETAINED_NATIVE_STDOUT
```

The focused six-case selection passes on MSVC Release in 0.95 seconds and
Clang Debug with ASan/UBSan in 16.86 seconds. Both native control fixtures pass
399,899 checks, including genuine RAW and READY Players, all four Bed
directions, late malformed tags, NULL output/World/bounds, four detailed
World-loader scenarios and checked cleanup refusal followed by repair. These
controls execute no Minecraft frame and compare no original rows. All 5,529
guarded public inputs remain unchanged through that runtime cohort.

Initial compile and runtime attempts exposed stale 544-byte total-size guards
and a driver that expected one namespace's console pair instead of the actual
two. The corrected checks require the unchanged 544-byte common payload and
the exact 568-byte total, and the driver requires all seven actual output
lines. The first full builds also fail at the three GUI size guards omitted
from the focused target selection. Those guards now require both sizes, and
the Notice/selection readers require both corresponding receipt fields.
Subsequent complete MSVC Release and sanitized Clang Debug builds pass with
all 5,529 current inputs unchanged. Failed attempts remain separate; no
original data, exception outcome, sanitizer setting or deadline changes.

Two prepared Windows SDK profiles pass on monitor 2. The success profile
passes 1,428 native checks and its complete CTest in 7.65 seconds. Actual
Main Menu/World selection loads Sleeping=true, wakes the Player, reads Spawn
and Score, clears Info.Player and publishes. Escape/Pause Save and Quit,
reselection of the same folder and independent NBT decoding preserve awake
state, timer zero, Score 7 and the saved Bed coordinate. The second epoch
starts from that saved awake input; it does not reconstruct the temporary Bed
coordinate again. The returned second-epoch World/HUD capture was inspected.

That same profile invokes the real Respawn directly with prepared sleeping
metadata and an explicit WorldAccess IO refusal at wake80. It proves the
actual 303/FD14/GS93 parent chain, retained child, native/source classification,
Load lease refusal and checked retirement after repair without callback replay.
The independent late-Score profile passes 625 checks and CTest in 5.08 seconds:
the completed wake/Spawn survive the actual ClassCastException at DC9, the
Info tag stays uncleared and FD publication is unreached. It discharges the
Registry-only work through the actual transition-owned Load's nonconsuming
record cleanup, then proves normal terminal coordinator refusal and explicit
legacy fixture cleanup. This is not normal recovery from a failed Source graph.

The first Score-profile CTest remains failed: the native process exits zero
after all 625 checks, but its wrapper incorrectly requires empty stderr on
the expected FD88 failure. The revised wrapper requires exactly the two
recognized source-failure lines and rejects unknown, missing, duplicated or
misordered text. Normal and optimized Python each pass two positive and ten
rejection checks using copies of that retained output. The fresh profile above
passes; no earlier record is changed. Both SDK profiles preserve all 5,531
guarded public inputs, source/product/resource hashes and the authored payload.
They qualify prepared native loading/save/reselection and direct Respawn
ownership controls. Natural night, the ordinary death button, whole restart,
original frames and gameplay FPS remain outside this evidence.

The first full public selections finish at Windows 778/780 in 504.99 seconds
and sanitized Linux 764/766 in 1,158.03 seconds. Every expected name runs, none
is skipped, all four new cases pass, and all 5,552 inputs remain unchanged.
The only failures are the two older Redstone Torch/Lever GUI-control suites:
their separate current-input declaration still pins the shared startup fixture
before the new gated SDK hooks. The refresh changes its two current startup
hashes and the declaration's reader pin. Frozen plans, predecessor maps,
validator bodies and `NOT_REQUALIFIED` historical-result scope stay unchanged.
The unchanged seven Torch and six Lever cases pass normally and under `-O`
against a private copy of the real eighteen-file input closure; these controls
launch no native process. The failed full cohorts remain recorded separately.

## Accepted sleeping-NBT public cohorts

Complete public selections now pass Windows 780/780 in 577.15 seconds and sanitized Linux 766/766 in 1101.11 seconds, without skips. Every preceding public name remains and exactly four are added per host. All 5,552 guarded public inputs stay unchanged through both accepted cohorts; all 24 placed Windows game windows are on monitor 2.

The earlier full runs with stale scene-admission pins retain their failed status. The correction changes only current input admission; the original plans, historical results, native behavior, comparison fields, sanitizer settings and deadlines remain unchanged.

## Player tick sleep and wake parents

The [parent join and comparison scope](entity/player-sleep-tick.md) use a new
36-profile unchanged-original packet. Two fresh VMs each record 32 actual
unresumed GS111 frames and four first null exceptions. No original parent
returns. Native whole calls compare eight sleep properties for the 32 prefixes
and all 31 selected state properties for the faults, including the declared
App-input difference for native continuations. Windows and sanitized Linux
pass all 36 rows and 1,625 scalar comparisons; 31 successful native continuations
also check counter and private-bN effects without original-tail qualification.

The focused cohort passes 11/11 on Windows in 43.73 seconds and Linux in
59.89 seconds. It retains the five existing Player/World/replay cases and adds
six new cases: normal/optimized packet readers, normal/optimized transport
controls, the native parent comparison and client cleanup. The readers reject
362 changed copies per mode; transport controls reject 2,859. The client fixture
passes 219 ownership checks and executes no Minecraft frame. All 5,522 public
inputs remain unchanged through both builds and runtime cohorts.

The earlier build attempt fails on Windows secure-CRT enforcement and a wrong
fixture App member on both hosts. The corrected build uses the secure temporary
stream entry on MSVC and the actual App.h field. A strict GCC syntax check then
finds bridge identifiers shadowing an imported fixture type. Their rename
passes the corrected ten-unit strict GCC check. Complete Windows and Clang
Linux builds pass, and pinned clang-format 18.1.3 checks all 2,183 C/header/
fragment files. These failures change no original observations, assertions,
sanitizer settings or deadlines.

The subsequent full public cohorts pass Windows 776/776 in 349.20 seconds
and sanitized Linux 762/762 in 994.85 seconds, with no skips. Every
preceding public name remains and exactly six are added per host. All 5,523
guarded public inputs stay unchanged through the complete builds and both
full runtime cohorts. All 24 visible Windows test windows are placed on
monitor 2. Linux storage passes in 124.18 seconds under the unchanged
180-second limit; the earlier failed full run retains its separate scope.

The [sleep comparison diagnostics](performance/reference-readers.md) retain all
4,556 rejection identities and exact error messages while reducing measured
Python reader-control CPU. That measurement supplies no gameplay FPS result.

## Player sleep and wake

The [retained Player bodies](entity/player-sleep.md) have a separate unchanged-original
[76-profile packet](../tests/reference/entity/player_sleep_wake/README.md).
Two fresh VMs agree on 16 successful sleeps, 56 successful wakes and four
actual null failures, with 1,313 selected calls and 3,979 ordered events per
VM. These are prepared World/Player components. They execute no ticks, GUI
or loaded Minecraft App and compare constructor entropy only within a call.

The corrected native replay passes all 76 rows and 9,784 scalar comparisons
on Windows and sanitized Linux in 4.82/26.31 CTest seconds. Native fade and
four-direction Display rotation controls also pass in 2.43/3.98 seconds;
the shared static occupancy controls pass in 0.14/0.30 seconds. Eleven timer
inputs check the HUD fade; four actual sleep entries each feed three real
Display rotations. Native reader controls reject 4,556 altered transports
and selected values in normal and optimized Python; portable original-packet
controls reject 890 corruptions per mode. These controls do not count as
native execution or new original observations. The earlier 48-prefix packet,
13 segregated later completions and all prior failed opportunities stay intact.

The final World caller selections pass all eight authored scenarios on both
hosts, with 15,054 native checks each, in 4.30 Windows CTest seconds and 18.91
Linux seconds. Completed routes return at 198 after 361 genuine Chunk
acquisitions and 28,880 random samples over the declared stored-air inputs.
The other scenarios cover actual GS failures, captured iterator mutations,
retained cleanup causes and the F5 null-Info exception. All range, cell and
Bed-target notification counts are recorded. Range counts are zero in these
receipts, so they establish no positive range-callback coverage. These native
caller controls add no original World-runtime, elapsed-sleep or loaded-night
qualification.

The first Windows focused cohort remains failed at 20/24 in 33.61 seconds,
with all 5,498 public inputs unchanged. Its four failures expose an invalid
native GL_ALPHA_TEST query in the shader-backed alpha assertion, structure
padding in the fixture's preservation memcmp, buffered JSON interleaving,
and a repeated-metadata notification expectation contradicted by the actual
World setter. Test corrections preserve the original observations and every
claimed field. The next four-case cohorts pass 3/4 on both hosts; the remaining
World tick fixture lacks a reached range-observer method and then reaches its
64-Chunk acquisition ceiling. Its complete source footprint needs 361 stored
Chunks. Those failed runs retain their exact partial wake/weather/time effects;
they do not qualify the unreturned tick tail or natural elapsed sleep.

After supplying the declared footprint, the next 24-case cohorts remain failed
at 23/24 on both hosts. The sole failure is an added positive-range assertion:
the actual World tick already returns at 198 with all 361 Chunks and 28,880
samples complete. Stored air need not produce a range callback. Removing that
unsupported assertion retains every source-work check and records the actual
notification counts. The separate final eight-scenario World selections above
pass; the earlier failed cohorts remain failed.

Both complete native builds pass. The current Windows public selection passes
770/770 in 356.59 seconds with no skips. Linux retains 755/756 in 1,039.77
seconds, with only `tools.world_storage_reference` timing out at 180.01
seconds. No selected case is skipped and all 5,498 public inputs remain
unchanged. A later storage correction has separate qualification. These
local results supply no current hosted CI qualification.

### Storage guard metadata checks

The repeated full-run timeout has separate follow-up evidence. A fresh direct
Linux run of the unchanged 76 guards passes in 133.149 seconds. The measured
work-directory hotspot repeats successful existence probes before `samefile`
performs the same metadata reads. The fast path now obtains fresh output and
protected-input metadata for each entry and compares their device/inode
identities. Failed probes execute the complete original existence/identity
sequence, retaining the host Python's error policy. Nothing is cached across
entries or calls. Both paths sample metadata without an atomic filesystem
snapshot during concurrent rebinding.

Thirty-one differential controls pass on each of Linux Python 3.12 and Windows
Python 3.14, with all five real link kinds exercised and no link skips. Complete
ordered catalogs retain all 1,503 current inputs, including the new Bed-state
header. Creation/removal, alias and containment refusal, stable errors and
output replacement between entries remain covered. Eight fixed identity checks
use 32 versus 16 `stat` calls on Linux. Windows removes sixteen native existence
calls while retaining sixteen explicit `stat` calls; these are host-specific
call counts, not a claim about Windows kernel operations.

The changed direct Linux guard passes all 76 in 123.046 seconds under the same
180-second limit. This one sequential before/after observation establishes no
repeated benchmark percentage. The test bytes and ordered case IDs, complete
protected closure, independent source reads, copying, hashing and final
immutability checks remain intact.

Registered follow-up passes 11/11 Windows cases in 26.08 seconds, including
storage in 11.39 seconds, all seven new cases, old sleep/Bed interaction and
HUD drawing. Linux runs storage beside loading draw and Redstone Torch replay
with the same three-job schedule: all three pass in 159.13 seconds, with
storage at 133.74, loading draw at 159.11 and Torch replay at 86.18 seconds.
All 5,498 public inputs remain unchanged across these selections. Linux keeps
sanitizers, leak checks and software GL; watchdogs are unchanged on both hosts.
These follow-ups do not
replace the failed 755/756 full Linux run or establish whole-client FPS.

## Bed placement and daytime interaction

The new [Item355 body](item/bed-use.md), [World Bed paths](world/bed-interaction.md)
and [GS/CW prefix](entity/player-sleep.md) have separate original packets:
72 direct LP calls, 85 World profiles and 48 sleep-prefix profiles. The World
comparison ends at an authored Player/message adapter; the real DC/App/UQ
join has separate client controls. That earlier finite-prefix comparison stops
before resize119; the retained body above continues separately. Nether
activation still stops at explosion256 after its reached removals.

The first thirteen-case selections pass 12/13 on both hosts: Windows takes
50.56 seconds, sanitized Linux 76.78 seconds. Item355, GS/CW, packet readers
and the expanded real Font/chat controls pass. The World failure exposes an
actual production cast bug at VE301: an exact abstract-Player identity check
rejects a genuine concrete DC in the occupied-head Player List. The fix uses
the code Registry's actual Player Class assignability. Authored controls
cover a genuine DC and a true non-Player ClassCastException after its earlier
sleeping predicate. Both hosts rebuild the corrected World target and client.

The failed replay also exposes a driver-output defect: a buffered JSON row
overlaps subsequent genuine achievement/recipe initializer output. The driver
now completes source getters, emits and flushes the entire row, then performs
cleanup and begins the next source call. Original initializer output remains
visible. Neither original rows nor comparison fields change. Corrected World
replay passes in 1.49 Windows CTest seconds and 3.88 seconds on sanitized
Linux: 85 profiles, 2,569 comparisons and 4,834 native checks.

A fresh client-disabled, audio-disabled headless build passes all five selected
cases in 19.46 seconds: Item355, World Bed interaction, GS/CW and both authored
scene-input controls. Dependency inspection finds no SDL, OpenGL, OpenAL,
ALSA, PulseAudio or FreeType library in its four inspected executables.
This is component and dependency evidence, not dedicated-server qualification.

The first visible Windows placement scene remains failed. On monitor 2 it
stops during loading, before placement, at the native focus guard. Remote
Desktop (`msrdc.exe`, `TscShellContainerClass`) holds foreground focus and SDL
has no keyboard focus. Its two pure input-fixture controls pass in 0.30/0.53
seconds; the scene fails in 6.41 seconds, leaving the three-case selection
failed at 2/3 in 6.45 seconds. The process, saves and focus receipts are retained.
No Bed action, loaded notice, save/readback or terminal-cleanup success is
claimed for this opportunity. Computer Use also reports its native pipe
unavailable. No focus forcing, Timer repair or blind retry follows this failure.
All 5,473 public files stay unchanged across these runtime selections.

Public Item and GS replay now read canonical observations and selected journals.
Thirty raw attempt/process files, 2,389,277 bytes, were moved to a new private
archive with exact before/after hashes. The 72 Item rows, all 1,438 selected
events, 48 GS prefixes and 13 separately uncredited later completions remain
unchanged. Thin provenance retains actual historical producer/helper identities
and all 98 JDK/SDK fingerprints under logical relative names. Fixed map digests
reject substitution of revised writer hashes for historical producers. Native
replay needs no private capture directory. Normal and optimized Python pass
Item's nine control groups, GS's 668 corruption controls and its 67 native-reader
controls; ten local reproduction-output guards also pass in both modes.

The [reader CPU comparison](performance/reference-readers.md) keeps all 1,167
World corruption controls and 2,569 projection values. Twelve fresh processes
preserve exact output and input hashes. Normal-reader median CPU is 66.95295%
lower on Windows and 64.83001% lower on WSL. This is test-reader performance;
no native, whole-CI or FPS gain follows from it. A strict local MSVC 14.51 Debug
compile of all nineteen changed C units passes `/Od /RTC1 /MDd /Z7 /W4 /WX
/fp:strict`; the complete native builds and broader suite retain separate scope.

### Broader public suite and storage source catalog

Both complete native builds pass. The Windows public selection passes 763/763
in 353.88 seconds, with no skipped tests and 24 visible windows placed on
monitor 2. Sanitized Linux completes 748/749 in 955.85 seconds, with no skips;
the sole failure is `tools.world_storage_reference` at its unchanged
180.01-second watchdog. All new Bed cases pass. Every preceding registered
name remains: Windows retains 770 and adds fourteen; Linux retains 748 and
adds thirteen. The Windows addition includes the separate local Bed scene.
All 5,474 public files stay unchanged across the full selections. These
results precede the catalog change below; the failed full Linux run remains
failed.

The storage case is 76 Java-free Python guards with native/JVM children mocked.
An isolated diagnostic profile completes all 76 under the same 180-second
limit: 148.15 wall seconds and 24.87 process CPU seconds. It records 63,437
`stat` calls, 77,744 `lstat` calls and 16,758 `scandir` calls. Source-catalog
collection alone takes 31.58 cumulative seconds across 22 invocations.
The earlier byte-map constructor optimization remains in place; this profile
identifies additional filesystem work.

The catalog now scans each recursive root once and collects both C/header
patterns during the same source walk. It retains matching directories, dotfiles,
platform case rules, links and all 1,502 actual catalog entries. Both hosts
also pass constructed link/hardlink, creation/removal and error controls.
Enumeration errors delegate the affected root to the original `rglob`, retaining
the host Python's error policy. Work-directory and alias validation, source
copying, all 76 existing guards and the 180-second watchdog are unchanged.

The final diagnostic profile completes all 76 again: 134.81 wall seconds and
24.37 CPU seconds. `scandir` calls fall to 6,374 and source-catalog cumulative
time to 15.61 seconds; its invocation count remains 22. These instrumented
profiles locate work and establish no whole-suite speedup percentage. Actual
registered acceptance of the changed catalog is recorded separately.

Registered follow-up passes the storage case on Windows in 10.08 CTest
seconds, 10.12 seconds for its one-case selection. Linux runs it beside the
two heavy cases that accompanied the timeout: storage passes in 124.95
seconds, Redstone Torch replay in 76.71 and loading draw in 136.83. The trio
passes 3/3 in 136.85 seconds with the existing leak/sanitizer checks, software
GL and three-job schedule. All 5,474 public inputs remain unchanged. This
corrected selection is separate from the preceding failed full Linux run;
its deadline, source closure, aliases and original 76 assertions are intact.

The current Windows chat fixtures also pass all 81 original rows, 185 CPU
checks and 807 constructed-Font/HUD checks; the returned authored-atlas frame
was inspected. Item355 passes 72 direct profiles and 3,764 actual-owner checks.
These component results do not extend the failed loaded placement opportunity.

### Hosted GCC fixture diagnostics

For exact checkpoint `fd11d600a94b2d56eb7273c917025da8599ac7fe`, hosted
[run 42189248809](https://github.com/frankischilling/minecraft-c/actions/runs/42189248809)
passes Windows 712/712 in 298.12 seconds, Clang 770/770 in 448.33 seconds
and formatting of 2,176 files. Both completed native jobs retain every prior
name, add thirteen and skip none. All four checkouts use merge
`d95b7c858fdbc8f8da67b6e52d45ed6a932504d2`; its tree equals pushed tree
`7bcc7895e34202bc73fcc4ef88f485db02638c6f`.

The run remains failed: GCC rejects two replay-fixture nibble expressions
under `-Wconversion -Werror`. Integer promotion makes the byte operand an
`int` before the unsigned mask. No GCC runtime test executes. The local
GCC 13.3 strict, sanitizer-enabled syntax check reproduces both diagnostics.
Each fixture now explicitly promotes its byte to `unsigned int` before the
shift. Byte values remain 0 to 255 and decoded nibbles remain 0 to 15; production
code, original data and assertions are unchanged. The same strict GCC check
then passes, as do the native Windows and Clang fixture builds. The hosted
failure retains its exact-checkpoint scope; follow-up results are separate.

Both affected replay cases then pass on each host: Windows 2/2 in 1.28
CTest seconds and sanitized Linux 2/2 in 3.82 seconds. All 5,474 guarded
files remain unchanged; the original 72/85-row packets are unchanged.

## Saved-Bed respawn, geometry and HUD messages

The client now validates a saved Bed, copies the original coordinate into the
replacement Player and places that Player at the selected exit. A missing Bed
reaches the actual translated HUD message before ordinary World-spawn fallback.
The [Bed helper](world/bed-spawn.md), [coordinate ownership](entity/player-coordinates.md),
[Bed rendering](client/bed-world.md) and [chat](client/chat.md) guides separate
their original, native and loaded-client evidence.

Two fresh original VMs per packet provide five coordinate rows, 30 Bed helper
profiles with 272 caller-level ordered events, 192 Bed geometry rows and 81
chat rows. Native helper replay makes 2,014 scalar comparisons and passes 1,560
controls; Bed rendering passes 1,066 controls. The native chat fixtures pass
158 CPU checks and 791 constructed-Font/HUD checks. The original chat App and
Font widths are prepared inputs, while native positive drawing uses a real
constructed Font. No original drawing or complete App construction follows
from the chat packet.

Both first 14-case selections pass 13 tests. The sole chat replay failure is an
exact List modification-count difference: startup has already cleared its HUD
once, while the original component begins with a fresh UQ. The fixture now
constructs a separate UQ in the same App/Font namespace, preserves startup's
UQ for drawing and compares all 81 rows unchanged. The corrected Windows case
passes in 2.33 CTest seconds and Linux in 16.82 seconds with Clang 18 Debug,
ASan/UBSan, leak checks and Xvfb/software GL. The failed selections remain
retained; production and the original packet did not change to satisfy them.

A separate fresh Linux headless build disables the client, audio and sound.
Three coordinate/Bed cases pass in 1.38 seconds and the GUI constructor case
passes in 0.04 seconds. Its tested GUI constructor executable has no SDL,
OpenGL, OpenAL, ALSA, PulseAudio or FreeType dynamic dependency. This is a
headless dependency/CPU check, not dedicated-server gameplay qualification.

Two native Windows saved-World profiles pass on monitor 2. The valid Bed case
completes two real SDK Respawn interactions, 1,013 checks and direct World save
in 14.86 CTest seconds. The missing-Bed case completes one interaction,
977 checks and save in 11.00 seconds, including the actual imported translation
at age 9. All 5,408 source inputs and imported resources remain unchanged across
the pair. Independent NBT readback finds health 20 and empty Inventory in both;
valid SpawnX/Y/Z remain 3/64/4, while the missing-Bed save omits them. Before,
death and returned-frame captures are retained; the visible Bed and returned
message were inspected. These saves call the source full-save body directly;
no SDK save-menu, reload or hazard-driven death is claimed by this pair.

The first pair's native flows also returned and cleaned up, with 1,034 and
1,049 checks. Its Python readback failed by expecting an empty Compound list.
The original `sp.a(DataOutput)` at 35..45 writes Byte type 1 for every empty
list. The strict assertion now requires that actual wire value; neither the
serializer nor saved files were changed to satisfy it. Both failed reports
remain retained. The CTest watchdog leaves a cleanup margin beyond the unchanged
240-second native-process deadline.

Two further original VMs read byte-identical copies of those first C-written
files through actual gzip/NBT and prepared Player readers. Both accept the
empty Byte list, recover health 20 and empty main/armor arrays, preserve the
exact saved pose and Randoms, and return the expected saved-coordinate identity
or null. External network/native/write/exec counters stay zero. This is
original component readback, not a running original World restart.

At preceding checkpoint `b379e08f018f2601055b4bd38c06e60e44f38416`, hosted
[run 42153149676](https://github.com/frankischilling/minecraft-c/actions/runs/42153149676)
passes Windows 687/687 in 377.47 CTest seconds, GCC 744/744 in 573.51 seconds
and Clang 744/744 in 561.11 seconds. Formatting checks 2,144 files. All four
checkout jobs use merge `c3863f23`; its tree equals the pushed source tree
`c97bfcee`. The name audit retains every previous test, adds exactly five
death/screen/respawn tests per native job and finds no skipped registered test.
That hosted evidence precedes the saved-Bed code above.

Bed use, sleeping/waking, Nether transitions, the centered ChunkProvider,
Linux loaded Bed play, complete original World restart, original pixels/audio,
extended sessions and frame-time improvements remain unfinished or unqualified.
Earlier focus and drawing failures below retain their own scopes.

### Full suites and follow-up controls

The frozen full Windows Release run passes 769/770 tests in 449.91 seconds;
Linux Clang 18 Debug with ASan/UBSan, leak checks and software GL passes
746/748 in 753.05 seconds. Both execute every registered case without skips,
and all 5,412 guarded files remain unchanged. All new component cases pass on
both hosts. Windows also passes both loaded Bed profiles: valid has 899 native
checks in 21.66 seconds, missing has 926 in 16.42 seconds. These are separate
opportunities from the earlier 1,013/977-check pair, whose reports remain intact.

Both full runs fail the older Chunk compilation fixture's assumption that
Bed dispatch is unavailable. Its replacement preserves the Rail failures and
all sixteen exact Bed bounds checks, supplies a genuine begun CPU Tessellator,
and checks successful return 268, 30 appended vertices, 240 words and finite
position/UV words for every metadata value. The corrected case passes in
2.50 seconds on Windows and 2.70 seconds on sanitized Linux.

Linux's other full-run failure is `tools.world_storage_reference`, which hits
its unchanged 180-second watchdog. Its authored `saved_tree` helper rebuilds
the same 256-byte normalization table for each of 32,768 Block bytes. The
helper now constructs that immutable table once per Chunk. Every oracle
assertion, input case, source-closure check and watchdog remains unchanged.
The complete storage guards then pass in 19.30 seconds on Windows and 143.18
seconds on Linux. Both corrected two-case selections pass, with all 5,412
guarded files unchanged. They do not turn the retained full-run failures into
successful full runs.

A separate fixed-work comparison measures only that authored constructor:
80 Chunks with X -40..39, Z 40..-39, alternating opaque Entities and dimensions
0/-1. Eight fresh Python 3.12.3 processes run in ABBA/ABBA order on WSL2 Ubuntu,
Intel Core i9-10900F, 20 logical CPUs. Input trees remain unchanged and all
eight serialized output hashes agree. The baseline helper is `c65ac7c1ec7b`;
the candidate and applied helper are `de33ed488ff6`.

| Constructor | Four samples, seconds per 80 Chunks | Median seconds |
| --- | --- | --- |
| Rebuild per byte | 6.199298, 6.133606, 6.019501, 5.790012 | 6.076553 |
| Reuse within each Chunk | 0.097430, 0.092530, 0.087266, 0.087469 | 0.090000 |

The median is 98.519% lower for this fixture-construction workload. The two
complete storage test timings above use different suite scheduling and do
not establish the same percentage for CI throughput. Gameplay and FPS are
outside this comparison.

### Committed checkpoint and MSVC Debug

At `148379ff8c101ddbf6a0be213e5871de69eaa909`, the bounded Linux selection
passes 14/14 in 20.38 seconds. Windows passes all fourteen public component
cases and the missing-Bed scene, but its full selection remains failed at
15/16 in 24.52 seconds. The valid-Bed failure receipt has a healthy replacement
Player, completed/returned respawn and all valid/stored/positioned flags.
Pause is open, Remote Desktop (`msrdc.exe`, `TscShellContainerClass`) holds
foreground focus, and SDL has no keyboard focus. All 5,412 source inputs stay
unchanged. This failed opportunity remains separate from the preceding
successful Bed scenes and does not establish general desktop focus reliability.

Hosted [run 42166741097](https://github.com/frankischilling/minecraft-c/actions/runs/42166741097)
passes formatting and current-source binding admission on all three native
hosts, then fails the Windows MSVC 14.44 Debug build at chat `add` string-view
use: C4701 is promoted to an error. A nullable text reaches a width call whose
null result is zero; the compiler cannot use that child fact to establish the
local view before a later long-string branch. Explicit zero initialization of
the native local resolves that diagnostic without changing the source calls,
fields, null handling, reference rows or strict warning flags. A local MSVC
14.51 Debug object compile with `/Od /RTC1 /MDd /Z7 /W4 /WX /fp:strict` passes;
the full client and chat targets rebuild on Windows and sanitized Linux.
The failed hosted build is retained, not counted as a passing runtime test.

After initialization, both chat cases pass on each host: Windows CPU/replay
take 0.93/2.37 seconds, Linux with ASan/UBSan and leak checks takes 14.26/19.92
seconds. The 158 CPU checks, 791 native Font/HUD checks and 81 unchanged original
rows pass. All 5,412 guarded files remain unchanged across this focused pair.

Hosted [run 42167936398](https://github.com/frankischilling/minecraft-c/actions/runs/42167936398)
qualifies exact follow-up `0f706d1bf8543b46cf1216489c983222c84864c5`: Windows
699/699 in 385.35 CTest seconds, GCC 757/757 in 565.98 seconds and Clang
757/757 in 305.51 seconds. Formatting checks 2,162 files. Every preceding
registered name remains, with twelve additions on Windows and thirteen on
each Linux compiler; none is skipped. All four jobs check out merge
`f5ca84f9928e0a0283ceaed233f14b4f35939630`, whose tree equals source tree
`2c5ba121d4e4d5eb2a4486a2827a8acf4b631e5b`. This hosted result applies to
that saved-Bed/chat checkpoint, before the new Item355/daytime work.

## Player death, death screen and respawn

The [implementation and reproduction guide](client/death-respawn.md) separates
original component observations, authored native ownership checks and the
loaded Windows scene. The hurt packet keeps its original 28 calls and now
compares 21,247 scalar values, including the retained empty-Inventory fatal
completion. Its 529 native controls and 64 reader corruption controls remain
separate. Death/scatter controls and World respawn controls pass on Windows and
Linux Clang 18 with ASan/UBSan. The fresh death-screen packet retains 72 rows
from each of two original VMs using a prepared App; it does not capture original
whole-frame drawing.

The first loaded Windows opportunity passes in 14.83 CTest seconds with 1,049
native checks. Its game window is placed on monitor 2. Two direct fatal-body
inputs reach the actual health tick and death screen; real SDK button events
then create fresh Players and inventories in the same World, preserving the
Entity ID and installing new input. A separate native WorldAccess refusal at
Player publication checks the partial replacement and full terminal cleanup.
The death and returned-world PNGs were inspected. This is bounded native
integration evidence; it establishes no original pixel equality, ordinary
hazard encounter, extended session or gameplay performance result.

Initial fixture/build failures remain retained, including missing helper
callbacks, a double release, an incorrect inherited screen-store count and a
Windows unreachable-code diagnostic. None is counted as a passing opportunity.
The final frozen selection passes 14/14 Windows tests in 21.15 seconds and
13/13 Linux Clang Debug tests in 4.33 seconds with ASan/UBSan and leak detection.
It includes 663 death/scatter checks per host, 111 World checks and 369 native
CH checks plus all 72 original rows per host. The strengthened Windows scene
passes 943 checks in 21.11 seconds, including invalidation of the borrowed
display view before terminal dispatcher retirement. Frame-dependent check
counts retain their own exact receipts.

Full builds pass on both hosts. The frozen full runs finish at Windows 750/755
in 519.34 seconds and Linux 731/735 in 735.36 seconds. Every registered test
runs, none is skipped, and all 5,343 source inputs remain unchanged. Both runs
fail the two older Player-removal assertions and the Lever/Redstone Torch
inherited-fixture hash guards. Windows additionally refuses the loaded Lever
scene at that same prelaunch guard, before starting its game window.

The removal fixtures now assert both real Container closes, balanced owners,
twenty later death particles, exact Random progression and retained failure
prefixes. Original comparison rows stay unchanged. Both frozen scene plans,
their input maps and historical readers remain intact. A separately pinned
current-input declaration admits the changed common harness for fresh controls
and SDK runs; it conveys no historical native qualification. Its guards also
cover changed-copy corruption controls and pre/post continuity. Reruns have
their own scope and do not replace the failed full runs.

After correction, Linux passes all 16 selected tests in 3.80 seconds with
ASan/UBSan. Windows passes 17/18 in 20.94 seconds: the two removal fixtures,
both scene-input control suites and a fresh loaded Lever scenario pass. The
Lever scenario completes 1,911 checks in 6.32 CTest seconds on monitor 2;
its original scene plan stays unchanged. Normal and optimized Python also pass
the six Lever and seven Redstone Torch pure control tests. A separate fresh
Redstone Torch SDK run on monitor 2 also passes 1,215 checks through placement,
natural switching off, save and reselection under the current declaration.

The remaining Windows failure is a later combined second-respawn assertion,
after its first cycle returned. A failure-only state/OS receipt was then added,
with no runtime, input, timing or assertion changes. Three predeclared monitor-2
opportunities retain pass/fail/pass: 1,036 checks in 14.71 seconds, failure in
10.15 seconds, and 1,051 checks in 14.32 seconds. All 5,346 source inputs remain
unchanged across that cohort. The failed opportunity has a completed respawn,
fresh Player/Inventory/Input, matching World/ID and health 20, but Pause is open.
Its actual foreground owner is `msrdc.exe` (`TscShellContainerClass`), the game
is unfocused and SDL has no keyboard focus. That receipt qualifies this
instrumented failure only; the earlier combined failure lacks an OS receipt.
The whole cohort remains failed. No general focus-reliability fix is claimed.

Historical broad foreground and Zombie draw failures below remain unresolved
by the death/respawn work.

## Player damage, armor and landing

The [Player damage implementation](entity/player-damage.md) shares the genuine
LivingEntity hurt body with supported Mobs and uses the same Inventory armor
value for damage and HUD drawing. The original packet retains 28 calls across
22 prepared profiles, two unchanged JDK17 VMs, complete selected pre/post fields
and independent constructor-field preservation. The preceding hurt checkpoint
compares 20,872 scalar values through its declared fatal sound frontier. The
death continuation above extends comparison to already retained original fatal
completion fields; throwing callback prefixes keep their cause distinctions.

Run `entity.player_hurt`, `tools.player_hurt_packet`,
`tools.player_hurt_packet_optimized`, `inventory.armor` and
`client.player_statistic_callsites` through CTest. The separate armor controls
cover 128 ownership/arithmetic assertions. Burning-timer and landing controls
use genuine App/World owners with authored inputs. The landing path follows
unchanged `ls.b(F)V` bytecode; its controls do not establish an original runtime
landing comparison or loaded survival play.

A native Windows reload-cycle scenario passes in 29.75 seconds with its game
window placed on the second monitor. That run precedes the landing addition;
it establishes its own world save/reselection scope. Computer Use inspection
became unavailable after its initial window inventory, so no new screenshot
or manual visual qualification is claimed.

The initial full Windows attempt stopped with missing imported assets. The
first Linux full attempt was interrupted after a concurrent source edit tripped
its input guards. Both remain failed/incomplete records. Subsequent source
bindings describe current inputs only and preserve historical captures.

At `359e663ac35304572575c313b2cc094651354a95`, hosted
[run 42135866656](https://github.com/frankischilling/minecraft-c/actions/runs/42135866656)
passes Windows 682/682 in 348.06 CTest seconds, GCC 739/739 in 559.77 seconds
and Clang 739/739 in 563.58 seconds. Formatting checks 2,126 files. All four
checkout trees equal the pushed source tree. Comparison with the preceding
hosted run finds every prior test name, exactly four new Player/armor tests
per native job, and no skipped registered tests.

The frozen local full runs remain incomplete. After the session pause, their
handles and operating-system processes are absent; Linux output ends after
435/528 tests and Windows after 38/749, without terminal summaries. Windows
retains two failures: creature foreground admission and a Zombie returned-draw
assertion. The latter has no established cause. Two later unchanged isolated
Zombie opportunities on monitor 2 produce an earlier row-selection failure in
8.21 seconds, then a pass in 15.17 seconds. They do not replace the original
failure, establish its cause or qualify general input/focus reliability.

## Grass and Leaves query diagnostics

The [qualification](performance/random-block-ticks.md) retains two separate
eight-process CPU cohorts, each with 168 predeclared measured samples. One
compiled workload calls the actual Grass and Leaves bodies through typed
adapters. It checks complete planes, persistent scratch, ordered light and
scheduled records, callbacks, owner identities and Random state. Only an
unreached cave owner's unchanged default-constructor state word is excluded
across processes; all raw values remain retained.

Caller regressions cover successful metadata followed by the first failed Block
read, a missing provider, and a reached cached-Chunk acquisition failure. They
check full nested diagnostics, exact GET counts and retained source prefixes.
Windows passes 16 focused tests in 23.40 CTest seconds; Linux Clang Debug passes
the same 16 in 74.70 seconds with ASan/UBSan and leak checks. Each host retains
3,215 unchanged guards. Full builds pass on both hosts.

The new six-process frame cohort remains unqualified after two baseline focus
failures. All attempts, source work, guards and failures remain recorded, with
no FPS improvement or passing-subset claim. The receipt also preserves the two
rejected strict builds and the initial cave-state control mismatch.

## EW render getter diagnostics

The [Chunk rendering qualification](performance/chunk-rendering.md) preserves
all 950 original-reference EW rows and adds six-getter controls for full errors,
exact outputs, valid lighting effects and untouched success diagnostics.
Windows replay passes 8,470 checks. A deliberately wrong successful-call
contract is rejected while preserving the original rows.

The typed CPU pair shares one compiled workload and retains all eight processes
and 336 samples. Its auditor rejects incomplete work, reordered or duplicate
records, changed outputs/effects, guard failures and incomplete cleanup. Windows
passes 22 focused tests; Linux Clang Debug with ASan/UBSan and Xvfb/software GL
passes 20. The separate uninstrumented six-process frame cohort fails native
focus and World-progress admission in two baseline processes; no FPS comparison
or passing-subset gain is qualified. The qualification links detailed results
and raw CPU observations.

## Saved Lever circuit and Redstone particles

The [saved-scene receipt](../tests/reference/client/lever_placement/README.md)
records a fresh post-fix Windows opportunity: 1,945 native checks, 19 controls
against changed copies of actual evidence, and unchanged selected source,
product and resource inputs. Four real SDL taps exercise placement and both
click paths; independent NBT readback confirms the powered circuit, Item count,
health, 441 Chunks and zero Item Entities after save/reselection. Natural
Redstone particles are observed during completed frames without forcing a
spawn, seed, clock or deadline. The older success and actual missing-allocation
failure remain separate retained evidence.

The [160-row scene packet](../tests/reference/client/lever_scene_geometry/README.md)
covers all 16 skylight-subtraction values, AO off/on and before/off/on geometry.
Native replay compares all eight vertex words. The SDK compares six active
words per vertex, 150 surrounding cells and 18 outline positions per phase.
An untranslated helper capture remains preserved as failed evidence; the
corrected explicit-double call is observed in two fresh original VMs.

The [Redstone particle packet](../tests/reference/entity/redstone_particles/README.md)
uses two further original VMs, each with 37 actual constructors and 30 component
calls. Native replay matches all 30 literal rows, audits 38 independent native
constructors and rejects 53 changed records. Six packet tests pass. Separate
native regressions cover actual WorldAccess publication, eight CPU size
profiles, three failure prefixes and nonempty DN layer-zero display admission.
The unbegun-Tessellator negative fixture was incorrect: original vertex append
does not check begun state. Its failed run remains retained; production did not
change to satisfy it. A second fixture initially expected texture generation
with a NULL Display; the retained native admission is now checked at its actual
boundary. Neither fixture correction changes the exact original component rows.

Windows MSVC Release builds the client and passes all 20 focused tests in 11.29
CTest seconds. Linux Clang 18 Debug builds the graphical client and passes all 20 focused
tests in 39.17 CTest seconds with ASan/UBSan, leak detection and halt-on-error.
All 4,954 guarded non-document inputs stay unchanged through that run. This
is a focused native/CPU qualification, not loaded Linux play. Later Git
attributes preserve three captured CRLF files byte-for-byte; their packet
controls pass after staging normalization is corrected.

The wider display-enabled Windows public run passes 701/704 tests in 481.62
seconds and remains failed. Cow and Ladder continuations record `msrdc.exe`
holding foreground focus, with source Pause active. The load-light case returns
its frame but fails the screen/pause assertion before checking the light queue;
its failure has no contemporaneous focus receipt. Its separately registered
counterpart passes later in the same run. Focus/timing is a supported hypothesis
for that case, not a proven diagnosis. No retry, skip, larger budget or source
focus repair converts this run into a pass. General native focus reliability
remains unqualified; these failures do not replace the separate passing Lever
scene and exact CPU comparisons.

The first hosted successor at `7b84fae3` passes both 733-test Linux jobs but
Windows passes 675/676. Its scene replay reads an uninitialized stack `m` field
after an entered constructor that correctly preserves unstored fields. The
fixture omitted Java's zeroed allocation prestate. Compiling only that exact
fixture entry with MSVC `/Od /RTCs`, against unchanged Release libraries and CRT,
reproduces the same failure twice. Zero initialization makes the same entry
pass all 160 literal rows; three ordinary Release scene tests also pass in
4.10 seconds. This is a fixture correction, not a renderer or oracle change.
The earlier SDK and complete-input receipts remain bound to their captured
`7b84fae3` bytes; the fixture-only successor has separate qualification.

Public checks require no original archive, assets, Java or display:

```sh
ctest --test-dir build --output-on-failure --no-tests=error -R '^(tools[.]lever_(scene_geometry_packet|geometry_controls|gui_controls)|client[.]lever_scene_geometry|tools[.]redstone_particles_packet|entity[.]redstone_particle_reference|client[.]redstone_particle_(factory|draw_cpu))$'
```

The optional Windows SDK uses `MC_ENABLE_CLIENT_LEVER_PLACEMENT_TESTS` together
with the display/imported-resource options recorded in its receipt. This
coverage does not establish original whole-frame pixels/audio, arbitrary
circuits, general focus reliability, Linux loaded play or FPS.

## Lever component checks

The original Lever World packet runs 244 calls in each of two ordinary VMs.
Native replay selects 211 bodies: 209 complete literal effect records and two
floor placements validated against the native process's own Random stream.
All 33 original left-click wrapper rows remain outside this replay. Separate
actual single-player mining-start controls check left-click activation and a
failure after the metadata mutation. The component tests exercise retained
diagnostics and checked retirement, rather than substituting a returned Block
value or bypassing the controller.

The render packet runs 32 complete original calls per VM, covering metadata
0 through 15 and default/override textures. Its native counterpart compares
all 576 appended words per call, final bounds, renderer fields and pooled
Vec3 cursor. Separate native faults check partial pool acquisition and release,
the Cobblestone override and a failed base child. The original application and
settings are declared raw input state; this is not application construction or
a whole-frame image comparison. See [Lever behavior](world/lever.md) and
[render scope](client/lever-world.md).

These checks require no original archive, assets, Java or display at replay
time. Original captures remain separate local commands with verified inputs.

The `eb94d63b` Windows Release build passes all 652 enabled tests in 238.64 seconds.
Its preceding full run passes 650/652 in 234.89 seconds and remains failed.
The two failed Rail/Detector fixtures used a Lever neighbor as an unimplemented
child. Both now use Button 77, preserving every failure-order, lighting,
ownership and queue assertion. Their focused rerun passes before the fresh
652-test suite. No production behavior is reverted to preserve the old fixture.

Linux Clang 18 Debug builds the graphical client and passes all seven selected
Lever, placement and mining tests in 5.85 seconds with ASan/UBSan, leak detection
and halt-on-error. All 4,895 guarded non-document inputs remain unchanged.
The source remains on the Windows mount; build outputs and 9,601 hash-verified
dependency files use Linux storage. Earlier attempts retain an unavailable
headless target and two terminated configuration runs, including the corrected
mixed C/C++ compiler selection. They are not parity passes. This is a focused
Linux qualification, not a full public Linux suite or an interactive scene.

GCC 13.3.0 syntax-checks 12 selected production/test units with the generated
includes, defines and strict warnings, including `-Wshadow -Werror`. All 14
selected source/fragment hashes stay unchanged. The local clang-format 18.1.8
check passes 2,104 files at that checkpoint, but hosted 18.1.3 rejects five
initializer macro layouts. The follow-up restores those five files to their
preceding bytes and pins the formatter to 18.1.3. An actual 18.1.8 invocation
now returns unavailable before traversing files. Initializer values and gameplay
logic do not change. The public source declarations
retain historical capture scopes instead of rebinding their gameplay receipts.

## Native product evidence

Visible World controllers preserve the selected executable, adjacent native
libraries and available candidate SDL build inputs before launch. Eighteen
filesystem/controller checks cover product replacement, partial capture and
failure precedence. The command and runtime behavior stay unchanged.
[Capture scope and limits](testing/native-product-capture.md) explain why
candidate archive bytes require separate link proof and why the earlier
unbound focus failures remain unresolved.

## Redstone Item use and SDK placement

The [54-call replay](item/redstone-use.md) covers 42 actual ItemStack wrappers
and 12 direct support predicates. Four fresh original VMs agree within their
separate cohorts. The sealed packet has 16 admission tests; the native comparator
rejects 106 corruptions. All 17 focused CTests pass on MSVC Release and sanitized
Clang Debug in 24.76 and 30.40 seconds, respectively.

The separate Windows SDK placement/save/reselection run passes 3,051 checks in
8.41 seconds. It verifies count2 to count1, used331, Block55/metadata0, actual
12-vertex XYZ/UV/color output and independently decoded saved data. Placement
compile operands are paired; the reload's initial compile is explicitly
unpaired. Twenty-seven post-capture controls reject altered receipts, operands
and geometry. This adds no loaded-original, general focus or FPS qualification.

## Ordinary Torch placement and support removal

Windows MSVC Release and Linux Clang Debug ASan/UBSan match all 193 original
Torch effect records and independently audit each process's 34 drops. Ten
focused tests pass in 17.66 Windows and 27.77 Linux CTest seconds, including
75 packet and 49 native comparator corruption controls. Linux enables leak
detection and halt-on-error.

Separate final Windows SDK profiles pass 3,242 placement and 5,724
support-removal checks in 6.66 and 7.87 seconds. Each preserves 1,999 inputs
and 413 assets, checks native Torch geometry and normal queued lighting, then
independently decodes saved Region/Player NBT after reselection. The removal
profile uses one relative mouse event and actual mining, with both drops
retained through save/load.

[Detailed behavior and failure history](world/torch-placement.md) explain the
441-Chunk prelaunch coverage, three earlier lighting failures and two native
focus refusals. Runtime lighting, frame budgets and focus handling remain
unchanged. Original pixels/audio, Linux loaded play, general focus reliability
and FPS are outside these finite results.

## Plant placement and Windows save cycles

Two fresh unchanged original VMs agree on all 864 direct Block, face-wrapper
and World-wrapper calls across eight registered plant Blocks. Windows MSVC
Release and Linux Clang Debug ASan/UBSan match every one of the 873 selected
lines. Ten focused tests pass per host, in 16.50 Windows and 28.03 Linux CTest
seconds, with Linux leak detection and halt-on-error enabled.

Separate Windows Sapling and Flower input/save/reload profiles pass 1,617 and
1,627 checks, each in 8.00 CTest seconds. Both preserve 1,992 inputs and 413
assets, draw the placed Block and held Item, and independently verify saved
Region/Player NBT. Earlier preparation failures and the final native-path
comparison failure remain retained. See [exact behavior and scope](world/plant-placement.md)
for source ordering, native geometry, session-token checks and exclusions.

## Item appearance and foliage GUI

Windows MSVC Release and Linux Clang Debug ASan/UBSan match all 4,307 selected
[original appearance lines](../tests/reference/item/appearance/README.md):
202 registered Items, 38 classes, 4,040 appearance profiles and 64 live-texture
profiles. The native Inventory Block fixture passes 19,999 checks per host.
Six parent-renderer regressions also pass, in 5.37 Windows and 8.21 Linux CTest
seconds. Leak detection and halt-on-error remain enabled on Linux.

The optional `MC_ENABLE_CLIENT_FOLIAGE_GUI_TESTS` target runs sixteen genuine
Sapling/Leaves GUI calls with imported assets and passes 350 checks per host.
Windows takes 5.67 CTest seconds; the Linux software-GL outer cohort takes
12.64 seconds. Actual native cleanup observes BUSY-to-OK on both hosts.
Linux requires an explicit isolated actual getpwuid game directory and validates
its live mount-namespace receipt; a HOME override does not provide that proof.
The real host directory and frozen inputs remain unchanged.

See [method behavior and qualification limits](item/appearance.md) for the
retained first transport failure, pre-change UBSan overflow, precise native
pixel scope and separate loaded-play/FPS exclusions. Historical Workbench and
failed focus/frame cohorts keep their original scopes.

## Static Registry selection, cache validation and save progress

The [static CPU receipt](../tests/benchmarks/static_cpu_windows.json) separates
the final Block-name getter pair from all three cache-validator candidate
histories. Four alternating rounds use eight fresh processes. Block getter
median cost is 168.526 to 28.962 ns/get, with 1,011 controls in every process.
The selected cache variant's mixed-key medians fall 96.625%, 97.323% and 93.703%
at 513, 1,024 and 4,096 entries. Its one-bucket medians rise 7.552%, 3.343% and
2.592%; every process passes 780 controls. QPC elapsed time is primary, raw CPU
counters and rejected candidates remain retained. All 32 processes and 440
timed samples stay in their four separate build/cohort scopes. The public
receipt auditor and eight corruption-test methods pass. These tests do not
measure rendering or FPS.

The current Windows Release rebuild completes 811 commands in 74.333 seconds.
Seven focused tests pass in 1.42 seconds: Block Registry construction, Item
Registry construction/runtime, ordered Chunk pending state, provider generation,
Source saving and Source-owned cache. Separate Windows public benchmark smoke
checks pass 1,032 Block controls and 780 cache controls; the extra untimed Block
checks and new POSIX host-clock path receive no historical timing credit.
The registered-target Windows build then passes in 25.61 seconds.
`world.source_stage_progress` passes in 0.55 seconds and its nine parser methods
pass in 1.37 seconds. The static CPU auditor's eight tests pass in 2.95 seconds.
The current Linux Clang 18 Debug ASan/UBSan build passes in 26.656 seconds;
nine focused tests pass in 2.04 seconds, including all six public stage cases,
Source saving/owned cache, provider generation and the new name decoder.
Leak detection and halt-on-error stay enabled. An initial strict Clang compile
failure at an adjacent hex test literal is retained; grouping the literal
preserves the intended bytes without changing flags or runtime behavior.
The preceding repaired Linux build passes in 118.257 seconds. Build durations
are separate receipts, not a controlled speed comparison.

The current Windows client cohort passes all five tests in 55.51 CTest seconds
(55.626 seconds for the outer helper), preserving 1,978 selected sources,
635 products and 413 assets. Its results have distinct scopes:

| Test scope | Checks | Seconds |
| --- | ---: | ---: |
| World-selection loop | Not summarized here | 35.45 |
| Loaded farming | 2,289 | 6.03 |
| Loaded Food | 1,847 | 7.03 |
| Loaded Dye | 2,857 | 6.76 |
| Create World unit controls | 207 | 0.20 |

The 31-sample passive guard has no timestamp changes; the during-run monitor
records one. This is not strict quiet qualification and identifies no human
or input cause. Create World in this cohort is a unit test, not a fresh
World-creation SDK run.

A separate `client.create_world_loop` run passes 2,616 checks in 26.50 CTest
seconds (26.639 outer seconds). Actual SDK name/seed777 input drives the normal
loader through HUD return with initial-save=1. Ordinary Escape, Save and Quit,
independent disk/Player readback and reselection complete two distinct epochs;
the second has initial-save=0. All 1,978 sources, 635 products and 413 assets
stay unchanged, and both passive guard and during-run monitor record zero
changes. Enabling local `MC_ENABLE_CLIENT_CREATE_WORLD_TESTS=ON` adds this test;
runtime and GameSettings remain unchanged. This qualifies the current native
initial Source save, leave and reload join, without original pixels or FPS.

The first frozen full cohorts retain these failed results:

| Host | Passed / selected | CTest seconds | Outer seconds |
| --- | ---: | ---: | ---: |
| Windows MSVC Release | 683 / 684 | 291.08 | 295.948 |
| Linux Clang 18 ASan/UBSan | 672 / 673 | 156.78 | 210.689 |

Both fail only `tools.workbench_open_shutdown_packet`: the previous Dye receipt
requires its exact old runtime source set. The new private progress header and
changed source hashes need a fresh native capture, not an excluded path or
updated old hash. All native graphical, reload and creature tests pass in the
Windows cohort. Both brackets preserve 4,754 selected sources, 635 products and
413 assets. Windows products are 546 executables, 88 libraries and one DLL;
Linux products are 547 ELFs and 88 archives. The Windows passive monitor has
1,147 samples and one timestamp change, establishing neither strict quiet nor
an input cause. The original full-cohort FAIL verdicts remain unchanged.

A separately released fresh Workbench successor passes all four profiles in
30.28 CTest seconds (41.386 outer seconds), with 7,574 native checks. In clean /
Container / Player / World order, checks are 1,722 / 1,741 / 2,045 / 2,066 and
CTest times are 7.55 / 7.56 / 7.45 / 7.70 seconds. Each capture binds the actual
1,450 runtime files, 526 harness/CMake files, two binaries and 413 resources:
1,978 selected inputs. All remain unchanged. Its guard records zero changes;
the monitor records one, with no strict quiet or cause qualification. All 57
public corruption controls and current/private/history/cohort-log audits pass.
The published packet derives its numeric parameters from these new captures;
the complete prior Dye receipt, validators, binaries, captures and failures
remain immutable history. This terminal-flow qualification supplies no FPS,
Source-save or Dye-growth comparison and does not replace either full suite.

After those frozen suites, the default `world.cache_validation_controls` target
is added without requiring optional benchmarks. All 780 checks pass on Windows
(0.15 native / 0.21 total seconds) and Linux (2.16 / 2.18 seconds). These focused
passes do not retroactively change the full-suite inventory or results.
GCC 13.3 syntax-checks 19 selected translation units with the actual configured
strict C17, FP and sanitizer options; all 4,754 inputs remain unchanged. This
compiler substitution provides no GCC-configured full-build or runtime credit.
The actual clang-format 18 check passes all 2,050 C/header/handwritten fragments.

Source-binding preflight now invokes the Workbench packet's existing strict
`audit_public` after the six declaration groups. It catches the observed stale
runtime set before a long build/suite and prints the runtime/harness counts.
It never refreshes a receipt or bypasses its source checks.

The final full cohorts have completed continuity checks:

| Host | Result | Passed / selected | CTest seconds | Outer seconds |
| --- | --- | ---: | ---: | ---: |
| Windows MSVC Release | FAIL | 684 / 685 | 269.09 | 274.0573 |
| Linux Clang 18 ASan/UBSan | PASS | 674 / 674 | 151.85 | 205.075398 |

Both preserve all 4,754 selected sources, 636 products and 413 assets. The
Workbench packet passes on both hosts. Windows fails only
`client.world_selection_animals` at the Pig draw-prefix gate. The retained
capture has eight frames over a ten-second observation within the sixty-second
scenario deadline: delayed=1, undrawn=7, entityframes=0 and actor bt=0, with
paused=0 and screen=NULL. Every returned-frame guard succeeds. Seven PC569
passes reach distance/frustum selection but no presence check or model draw;
read-only review establishes Pig frustum=false and an unreached model callback.
The reason for that state remains unresolved. No Timer, focus, input, FPS or
production-defect cause follows from these operands. The final Windows monitor
records one timestamp change, with no human or cause attribution. The same
native animal scenario passed in the first frozen cohort. Its final failure
is distinct from the older focus failures and is neither waived nor rerun.

Hosted exact-revision checks remain pending; the
[current change](https://github.com/frankischilling/minecraft-c/pull/52)
tracks their later result. Earlier full-suite, SDK and hosted receipts below
retain their historical checkpoints, including both first packet-binding failures.

Six frozen Windows GAME save-stage profiles pass 378 native checks. The first
actual successful full save returns 63 checks, but the original coordinator
rejects its empty Entity list subtype. That failure is preserved. A pure audit
of the same retained process and actual timestamp bounds requires exact
authored Compound10 empty lists before writing and canonical Byte1 empty
Entities/TileEntities afterwards. All nine other fields and every unwritten
record's tree, header, timestamp and allocated bytes remain exact. It launches
no native process. The remaining five profiles pass 61/63/60/65/66 checks for
LEVEL failure, CHUNKS failure after metadata, NULL override, nested restoration
and an actual permanent raw export. The new public projection separately
passes on Windows and in the current Linux focused cohort above; it has its
own execution rather than receiving a historical receipt by rebinding.

The public target is `mc_test_source_stage_progress`; CTest registers
`world.source_stage_progress` and `tools.source_stage_progress_controller`.
Build the target, then select those two tests:

```sh
ctest --test-dir BUILD -R "^(world.source_stage_progress|tools.source_stage_progress_controller)$" --output-on-failure
```

These names reproduce the separately qualified public projection.

The private Linux phase observation reaches a 36.165-second random-Chunk body,
including 33.716 seconds in 32 actual population callbacks. All 1,235,464 GETs
are generic. Its inherited Food observer unconditionally exports the provider
before admission; snapshots show raw_exports=1, owned=false and cache counts
310 to 362, with a whole-capture maximum of 382. This establishes that observer
escape, not that the generic validator accounts for all population time. The
larger-map optimization is not exercised. The [performance notes](performance/world-queries.md#retained-linux-phase-diagnosis)
keep overlapping intervals and the separate Source-progress exposure explicit.
The failed Linux Food interaction/admission scopes remain unqualified.

Current eligibility-only fixture observations no longer borrow an unused raw
descriptor. The scalar route follows the retained World's current provider and
validates cache metadata. These fixed profiles author no provider replacement;
captured-provider equivalence under rebinding is not claimed. Intentional
raw-alias and malformed-cache tests remain explicit. Recovery inputs, frames,
clocks, Source work and gameplay predicates remain in their original order.

## Bone meal Block use, Dye icons and loaded Crop

The [Dye Block-use comparison](item/dye-use.md) uses a separately captured
39-wrapper original cohort. Two fresh original VMs agree on that ordered
single-World/four-Chunk history; the earlier 78 interleaved direct/wrapper
observations remain supporting history. Windows and Linux Clang 18 ASan/UBSan
compare all selected fields: 36 exact outcomes, including six NULL prefixes,
and three declared callback effect prefixes. Their native LIMIT causes remain
separate from original IllegalStateException. The comparison covers both actual
Random owners, live GM.b aliasing, callback/count order, all five Chunk-array
diffs, the final Block/metadata map and real used statistics. It runs 23
corruption controls and ten malformed-output fixtures.

The first Windows native replay completes but its parser rejects the two
existing achievements/recipes bootstrap lines. That failed receipt remains
retained. The corrected parser requires the exact two-line prelude followed
by all 79 records; it accepts no arbitrary diagnostic filtering. The new replay
passes without changing a gameplay predicate. The pre-icon Linux focused
selection passes all 13 tests in 22.53 seconds, with 4,721 source inputs and
543 executables unchanged. That result does not qualify later icon or SDK edits.

The [Dye icon packet](../tests/reference/item/dye_icon/README.md) records 33
scalar profiles in two fresh original VMs. Windows native direct/ItemStack
icons and inherited leaves match; all four focused icon/render tests pass.
The first cold-owner native fixture wrongly expects the Java-new allocation
facade to produce a cold RAW Item and remains failed evidence. Registry-owned
RAW metadata now exercises the entered pure icon body without changing that
facade's class-initialization behavior. The first original GM-first initializer
failure is also retained. Its declared path/newline diagnostic projection has
an LF-only correction, with raw captures and successful original stdout intact.

The Windows `client.dye_loop` scenario passes 3,136 checks in 7.96 seconds,
preserving all 1,994 selected inputs/products and 413 assets. One ordinary
right-click changes the loaded Crop from stage 0 to 7, consumes one of two
bone meal in the same Stack and adds exactly one real used statistic. It
returns World/HUD/held draws with icon 191 and health 5. The replaced section
matches all 48 executed-original position/UV records at both stages; colors
match the separate source-lighting checks. Escape, Save and Quit, independent
Region/Player NBT decoding and reselection preserve Crop 59/stage 7 at
(3,65,3), Farmland 60, health 5 and slot 0 Dye 351/count 1/damage 15. Distinct
World/Player owners reload and cleanup leaves no windows.

The first SDK process emits its completed input receipt, then fails a compound
post-use Inventory/statistic/Crop/draw/geometry/NBT assertion. The exact failed
term remains unresolved. Its source snapshot and failed capture stay separate
from the later pass. An earlier idle guard refuses launch. The passing guard
and cohort record no last-input timestamp changes; they do not establish
unrestricted focus or input stability. No runtime camera, clock, Random,
World or input-queue repair occurs in this scenario.

Four fresh Workbench successor processes pass 8,259 checks in 61.63 seconds.
Clean/Container/Player/World checks are 1,820/1,969/2,280/2,190, with measured
times 15.01/15.09/15.96/15.53 seconds. All 1,449 runtime files, 526 harness
files, two binaries and 413 assets remain unchanged: 1,977 selected inputs.
The first attempt remains NOT_RUN after the passive guard returns 2, without
a native capture. The passing attempt's three-second guard has no timestamp
changes; the passive cohort monitor has one. A timestamp change identifies
neither a human nor a cause and does not invalidate the unchanged input/resource
receipts or passing checks. All 57 public controls and public/private/history/
cohort-log audits pass. The earlier 8,499-check/63.31-second Food/Registry
receipt and all its history remain immutable evidence. These are ownership
qualifications, not Dye-growth or performance comparisons.

The final Linux Clang 18 Debug ASan/UBSan public suite passes 670/670 tests in
164.89 seconds under Xvfb/software GL, including the 33-profile icon replay.
The enclosing helper takes 221.574 seconds. The final Linux build also passes;
GCC 13 syntax-only checks of seven units supply no full GCC runtime credit.

The first Windows MSVC Release public cohort passes 679/681 tests in 350.24
seconds. `client.world_selection_animals` fails its chicken focus check and
`client.world_selection_wolf` fails its Wolf focus check. A separately retained
quiet-guard repeat passes 679/681 in 317.34 seconds: Wolf passes, while the Cow
process fails `initial-loaded-focus` with Pause, Source focus 0 and Display
query 0; `client.world_reload_cycle` fails its final reopen-invariance decoder.
Neither cohort is a full Windows pass. All four Dye packet/native tests pass
in both Windows cohorts and Linux. Each of the three brackets preserves its
4,742 source files, 544 products and 413 assets byte-for-byte. The Windows
products are 543 executables and one DLL; Linux has 544 ELFs.

The quiet repeat's three-second guard has 31 samples and no last-input
timestamp changes; its passive cohort monitor records nine changes. These
observations identify neither a human nor a cause. A resource-lock review
finds all 17 public visible foreground tests sharing `mc_desktop_focus`, with
no overlap gap found; it does not explain either failure.

The retained reload capture `reload-cycle-rlpznjux` completes ten native epochs,
cleanup and 5,931 checks with exit 0. All ten individual save-stage decoders
pass. The later guard at `test_world_selection_loop.py:439` rejects only the
`after-3` to `before-4` boundary when reopening `alpha`: `level.dat` changes
only `Data.LastPlayed`, from 1793777281398 to 1793777291674. Time stays 23;
Player and every other tag match. `level.dat_old` becomes byte-identical to
the preceding `level.dat`; no region file changes. The selected eight-byte
`session.lock` replacement is permitted by the guard.

That observer interval includes a completed loaded frame before `before-4`
is copied. Source Pause rendering at pass 0 can save metadata, and epoch 4
later records one recovered Pause, but the exact writer and Pause creation
time remain unresolved. No focus cause or production defect follows from
these artifacts alone. The failure remains intact.

A later private writer observer copies each constructor-complete boundary
before ordinary ticking/rendering. Its quiet run passes ten boundaries and
7,526 native checks: only the selected session.lock changes at construction,
and no metadata writer or disk change occurs before the older frame-boundary
copy. This does not reproduce or explain the historical failure. A distinct
controlled scenario adds one ordinary Escape press/release after epoch 4 load.
It completes 6,914 native checks and records the actual Pause pass-0, metadata
and Source-info writer chain; the unchanged original decoder still fails its
disk guard. Time changes 15 to 21, rain/thunder timers and regions also change,
so this is not the historical metadata-only outcome. Its passive monitor has
one timestamp change, leaving the strict control witness NOT_ESTABLISHED.
No human/cause attribution, historical failure waiver or Source repair follows.

Loaded Grass/tree growth, Sheep coloring, original pixels/audio, server
behavior and frame rate remain outside these Dye results.

## Food use and Registry random ticks

The full frozen Food/Registry cohort passes 677/677 Windows MSVC Release tests
in 409.25 seconds and 666/666 Linux Clang 18 Debug ASan/UBSan tests in 179.82
seconds. Linux uses Xvfb/software GL, leak detection and halt-on-error. Both
cohorts preserve all 4,680 selected source files, including all 1,448 runtime
files. Windows preserves 541 executables and 413 imported assets; Linux
preserves 542 executables. The complete test/post-hash intervals are 414.63
and 239.63 seconds. These qualification times are not a speed comparison.
The earlier three Windows scene failures remain historical failures; their
checks pass in this cohort without a source focus/input repair. This does not
establish their original cause or unrestricted foreground stability.

clang-format 18 checks all 2,039 C/header/handwritten-fragment files. The final
staged-byte audit preserves the original food stdout bytes; a path-specific
Git whitespace attribute recognizes their captured CRLF without changing a
sample, parser or pin. Later documentation/current-binding-only edits retain
separate validation from the frozen broad cohorts.

The [food packet](../tests/reference/item/food_use/README.md) records 28 original
Stack/controller calls across four fresh ordinary VMs. Windows and sanitized Linux comparison
matches all rows, including six NULL-Player effect prefixes, actual selected-slot
replacement/clearing and zero used-statistic deltas. Thirteen negative comparator
controls pass. Original Java arithmetic and source order also have separate
actual-owner controls. Loaded input, HUD/held presentation and persistence are
not established by those method comparisons.

The separate Windows Food scenario passes 1,806 checks in 8.46 seconds, with
1,976 selected inputs/products and 413 assets unchanged. Actual clicks and
hotbar selection heal 5/9/19 and replace Soup with a fresh Bowl. HUD/held draws,
ordinary save/title/reselection and independent NBT/Region decoding pass. An
initial observer incorrectly dereferenced identity through a retired hand
receipt; passive diagnostics prove its cleared pointer and the correct live
renderer alias. The corrected observer checks both facts and all prior scalar
predicates. It modifies no runtime, input, camera or clock behavior. The two
failed captures and idle-guard refusals remain retained. The passing attempt
records zero input-timestamp changes during its guard and cohort.

Four fresh Food/Registry-source Workbench profiles pass 8,499 checks in 63.31 seconds,
with all 1,971 selected inputs (1,448 runtime files, 521 harness files and two
binaries) and 413 resources unchanged. The first new idle guard refuses launch;
the later passing guard/cohort record no timestamp changes. Publication passes
the preserved 57 corruption controls and historical/public/private/cohort-log
audits, keeping the preceding 66.08-second/8,515-check packet separate. These
are distinct ownership qualifications, not a performance comparison.

The [Registry CPU record](performance/registry-random-ticks.md) retains a warned
preliminary pair and a corrected clean pair, each with independent three- and
six-round cohorts. The first command tokenizer turned an empty argument string
into the Python executable path; MSVC reported D9024/D9027 and ignored it. Clean
recompilation removes that argument and collects fresh cohorts. Only the clean
pair supplies the primary speed claim. All 72 processes, 1,152 rows and 1,008
timings remain published, including warmups, order strata and unfavorable maxima.
The receipt audit checks complete native observations and 79 output hashes
across eight controls, including 75 binary byte counts. All fourteen receipt
tests pass. These are native CPU comparisons, not new original or FPS
qualification.

The preceding [hosted farming run](https://github.com/frankischilling/minecraft-c/actions/runs/41768032576)
passes all four jobs for `31c803e2`: Windows 623/623 tests in 250.22 seconds,
Clang 680/680 in 514.63 seconds, GCC 680/680 in 382.61 seconds, and formatting
for 2,036 files. Every checkout log identifies `a2fcf4c7`, whose Git tree exactly
matches the pushed head. The joined configuration/cleanup step completes in
57 seconds on Clang and 104 seconds on GCC. This proves both operations finish
before build on those runners; it does not establish a controlled whole-job
speedup. These hosted results apply to that farming commit, separately from
the later Food/Registry source and the imported-resource Windows scene failures.

## Hoe and Seeds use

The full current public cohort passes 663/663 Linux tests in 167.66 seconds
with Clang 18 Debug ASan/UBSan, leak detection, halt-on-error and Xvfb/software
OpenGL. Windows MSVC Release passes 671/674 in 375.46 seconds. Ladder fails its
saved-camera yaw assertion; Water and Lava fail their later saved-camera/picking
assertion. Their initial scene poses return correctly. These failures remain
unresolved; the run is not a full Windows pass. Two subsequent three-second
passive guards record one and two last-input timestamp changes and refuse to
launch the focused replay. Those observations do not identify the input actor
or establish the cause of the earlier failures. No input is filtered and no
camera or assertion is repaired.

Both complete cohorts preserve all 4,651 selected source inputs, including all
1,448 runtime files. Windows preserves 539 executables and 413 imported assets;
Linux preserves 540 executables. Test/post-hash intervals are 378.91 and 220.87
seconds respectively; these qualification times are not performance comparisons.
The later CI orchestration and documentation/current-binding edits pass 37-test
selections on Windows and sanitized Linux in 48.88 and 44.35 seconds, with the
broad failures retained. They change no runtime or compiled product. The index
audit then catches LF normalization of the byte-pinned farming event journal:
the staged packet fails its actual product pin. A targeted Git attribute now
preserves the captured bytes; no observation or pin is rewritten. Final staged
packet validation is separate from those preceding cohorts.

The original [farming Item-use packet](../tests/reference/item/farming_use/README.md)
records 118 calls: 61 direct bodies and 57 independently prepared Stack wrappers.
Two fresh ordinary VMs and a read-only JDI target produce byte-identical complete
stdout. The journal retains 4,246 events, 21 live method fingerprints and 16
actual exceptions. All 24 packet corruption controls pass. Failed preparation
attempts and the removed, unexecuted final-static mutation profiles retain their
explicit scope in the packet.

`item.farming_reference` compares all 57 native wrapper effect rows on Windows
MSVC Release and Linux Clang 18 Debug ASan/UBSan. Fifty-four selected outcomes
match completely. Three declared original observer exceptions have native status
refusals: callback, Stack, World-array and statistic effects match, while Java
exception-class equivalence remains unqualified. The 61 direct Item rows are
original-only. Nine negative comparator controls reject changed observations.
Executable, profile, producer, packet and authored-resource hashes remain frozen
through each native run. The first MSVC build rejected deprecated `strtok`; the
portable cursor parser passes with warnings enabled. The first native replay
then exposed a bridge field error: texture index `bh` was read as durability.
Reading the actual inherited `GM.f` field `a` fixes that input mismatch; runtime
durability already used the correct field. Both failed receipts remain retained.

The separate `client.placement_item` actual-owner suite passes 519 checks on
Windows and sanitized Linux, including 32 new farming calls and eight Seeds
early-face cases. Before implementation, the non-UP Seeds case fails at the
unsupported IZ14/RK0 frontier instead of returning false. The new body passes
that unchanged condition. Authored WorldAccess controls check sound before
mutation, the late remote flag, ignored false setters, count/damage wrapping,
post-effect statistic failures and exact Player holds through retirement.
Those controls explicitly restore nullable statistic projections; they are
separate from the input-equivalent original replay with genuine App/statistics
owners. These component results do not establish loaded gameplay, save round
trips, audio-device playback, server behavior or FPS.

GCC 13.3 compiles the current Item-use runtime, component fixture and original
comparison bridge using all three actual configured Ninja option sets. C17,
warning, floating-point and sanitizer flags remain enabled; stderr is empty.
All 2,134 source/dependency/tool/configuration guards remain unchanged and the
three source files match the Windows copies. This explicitly substitutes GCC
for the Clang-configured compiler and redirects private object/dependency
outputs. It is compile-only evidence, separate from a GCC-configured full build
or native execution.

A genuine sealed LocalPlayer/Workbench inventory control then exposed a native
status error: reached Player retention returned BUSY but Item use reported LIMIT.
The test constructs the real Screen/container handoff, checks the completed Hoe
sound/Farmland prefix and unchanged Stack/holds, then cleans the sealed graph
before checking the result. The initial run reports LIMIT4 instead of BUSY2.
The classifier now preserves BUSY; the 519-check suite and unchanged 57-row
comparison pass on Windows and sanitized Linux. Earlier 505-check, 6.84-second
loaded and 62.85-second Workbench receipts retain their original source scopes.
The rebuilt loaded scenario separately passes 2,640 checks in 9.76 seconds,
with the same exact Region/Inventory readback and source hotbar reset.

The optional Windows `client.farming_loop` passes 2,343 checks in 6.84 seconds.
Its independent saved input starts with Dirt/Air and a wooden Hoe plus two
Seeds. One ordinary right-button click tills Farmland and adds one Hoe damage;
the actual hotbar-2 key and another click plant stage-zero Crops and leave one
Seed. Both actual used statistics increment once. The CK-only placement
predicate counters stay unchanged. Both target section definitions are replaced;
all 48 original stage-zero position/UV records and all 48 observed colors match.

The source Escape/Pause Save and Quit path uses one passive, separately owned
pre-frame Player NBT sample. Independent decoding finds Farmland60/meta0,
Crops59/meta0 and Inventory `(slot0,290,count1,damage1)` /
`(slot1,295,count1,damage0)`. Reselection constructs distinct World/Player/input
owners and preserves those values. It resets the selected hotbar slot to zero;
the original save schema does not store that selection. Cleanup removes both
source windows. All 1,984 selected inputs and 413 imported resources remain
unchanged. The native screenshot was inspected; no original-pixel comparison is
claimed. This finite interaction/save/readback is separate from the original
method packet, natural growth, harvesting, Linux loaded gameplay and FPS.

The first passive three-second launch guard recorded 18 input-timestamp changes
and refused to launch. After a coordinated idle interval, the next guard saw no
change and the scenario above passed. Neither guard modifies input or identifies
its actor. The refused attempt remains retained and supplies no gameplay result.

Four fresh Workbench shutdown profiles qualify the final BUSY-fix runtime in
66.08 seconds, with 8,515 checks. All 57 packet corruption controls and
public/private, historical-failure and exact-cohort-log audits pass. The four
actual captures preserve 1,448 runtime files, 517 selected harness files, two
binaries and 413 resources. The immediate idle guard and passive cohort monitor
record no input-timestamp changes; this does not identify an actor or establish
unrestricted focus stability. The preceding 62.85-second/8,567-check snapshot
remains preserved with its own exact source and binaries. These are distinct
qualification scopes, not a performance comparison.

## Crops rendering and raw Chunk diagnostics

`client.crops_world` matches 88 input/observation rows from 44 unchanged-original
calls, covering all World metadata nibbles, direct metadata extremes, texture
wrapping/override, lighting, retained bounds and failure prefixes. Three fresh
original VMs agree. Windows MSVC Release passes 3,512 native checks, including
four actual dispatcher controls, two floating-point admission controls and
92,258,944 own-prior inactive words. All 20 packet corruption controls pass.
The earlier JDI observer deadline retains its exact partial-trace scope; the
completed cohort changes only the observation deadline.

Four Crops metadata stages extend the real DK fixture to sixteen profiles:
eight fluid, four Ladder and four Crops. Compile, immutable reuse and actual
WorldAccess light-notification recompile compare every active word. The saved
Windows `client.world_selection_crops` scene passes 2,624 checks in 9.39 seconds.
It independently decodes the pre-bootstrap saved Player, Farmland and Crops,
then checks actual picking/outline, the 108-vertex section and all 48 original
Crops position/UV records. All 48 observed colors also match in this run.
Four captured frames include two reuse frames and one dirty recompile; cleanup
and protected-save/resource checks pass.

The first combined focused run passes seven of nine tests. Its Crops scene loses
foreground to Remote Desktop; Ladder fails the saved-pose/picking compound.
Both failed receipts remain retained. Passive first-failed-operand telemetry
now preserves the same 46 once-evaluated Ladder/Crops assertions and their
short-circuit order. The separate Crops pass above follows that observer change.
Existing Ladder and Lava regressions then pass in 8.72 and 9.60 seconds. Water
fails the later save/title SDL keyboard-focus check despite native Frame/Canvas
focus. Those failures do not establish one common input cause.

The optional [raw Chunk benchmark](../tests/benchmarks/world_random_tick.md)
retains 504 timed samples across its separate initial and confirmation cohorts.
The independent confirmation has 84 samples per variant/workload; median CPU
times fall 14.92% for air and 9.60% for stone. Frozen-original/public controls
check 15 actual World profiles, 89,842 checks per variant and 76 identical
outputs. Admission counts, complete error/cursor state, live array rebinding,
owners, Random state and all 361-by-80 samples remain checked. Full World tick,
mixed-Block performance, pixels, unrestricted play and FPS remain outside this
measurement.

The promoted optional benchmark target also builds under Linux Clang 18 Debug
ASan/UBSan and passes all 89,842 genuine-World controls. This is a separate
untimed portability result; the published timing cohorts remain Windows-only.

A real registry Crops texture regression first triggers signed-overflow UBSan
at `INT32_MAX + 7`. The implementation now uses the existing Java signed-add
helper. The same sanitized replay passes; 72 explicit texture/metadata/side
checks retain the original negative-metadata fallback and unbounded addition.

GCC 13.3 also compiles all eleven changed/new C translation units across six
actual configured Ninja option sets, including the optional benchmark. Every
warning, C17, strict floating-point and sanitizer flag remains; all stderr files
are empty and 2,208 input files remain unchanged. These are explicit GCC replays
of the Clang-configured commands with private object/dependency destinations,
not a GCC-configured CMake build or runtime execution.

Four fresh Windows Workbench shutdown SDK profiles pass 8,115 checks in 60.86
seconds. Each actual capture preserves 1,448 runtime files, 514 selected harness
files, two binaries and 413 imported resources. These qualify the current Crops
and raw Chunk runtime through the existing terminal ownership flow.
All 57 packet controls and public/private, exact-cohort-log and historical-failure
audits pass. clang-format 18 checks all 2,033 C/header/handwritten-fragment files.

The first Workbench cohort passes one of four profiles in 83.67 seconds. Clean
fails the actual Table ray hit with a changed camera while focus remains present;
Container records Windows Terminal foreground; Player reports native Canvas
focus with SDL keyboard focus missing. All three fail before terminal preparation.
A passive three-second retry guard observes six input-timestamp changes and
refuses launch. After an idle interval is coordinated, the next guard passes and
the complete cohort above passes with unchanged source. Passive timestamps do
not identify an actor or distinguish synthetic input. No focus correction or
assertion change separates the failed and passing cohorts.

The full public cohort passes 661/661 tests on Linux Clang 18 Debug ASan/UBSan
in 181.82 seconds under Xvfb/software OpenGL, with leak detection and
halt-on-error. Windows MSVC Release passes 669/672 in 352.94 seconds. Crops
native replay passes on both hosts; the saved Windows Crops scene also passes
within this cohort in 10.63 seconds. Its initial 9.39-second receipt above
retains its own exact frame and color observations.

The three Windows failures remain retained. Creatures record Remote Desktop
foreground and the source Pause screen. Zombie fails its initial loaded
display-active gate with no failed source child; that receipt does not identify
a foreground owner. Water times out on SDL keyboard focus while native Frame
foreground and Canvas focus are present. No full Windows pass or common input
cause is claimed.

Both complete cohorts preserve all 4,631 source inputs, including 1,448 runtime
files, and every source byte matches across hosts. Windows preserves 537
executables and 413 imported resources; Linux preserves 538 executables. Guarded
test/post-hash intervals are 358.02 seconds on Windows and 238.67 on Linux;
the shorter numbers above are actual CTest times. These are concurrent-host
qualification runs, not a performance comparison. Current source-binding checks
cover 11,227 entries across 4,630 distinct paths.

## Ladder rendering and ChunkCache diagnostics

`client.ladder_world` matches all 70 selected rows from 35 original calls and
960 appended words. Three fresh original VMs agree. Native replay passes 1,820
checks, including four dispatcher calls, strict floating-point admission and
73,399,360 own-prior inactive words. All sixteen packet corruption controls
pass. Four original orientation profiles join the existing eight fluid profiles
in real DK compilation, immutable mesh reuse and light-notification recompile.

The Windows `client.world_selection_ladder` scene passes 1,454 checks in 8.35
seconds. It independently decodes the saved Player and mounted Ladder, then
checks the loaded camera, actual pick/outline and all six Ladder position/UV
words against the original loaded-coordinate profile. Four returned World/HUD
frames include two reuse attempts and one dirty recompile. Protected resources
and save files remain unchanged except for the ordinary session lock.
See [Ladder rendering](client/ladder-world.md) for its exact lighting scope.

The optional [ChunkCache CPU benchmark](../tests/benchmarks/chunk_cache.md)
retains an initial 42-sample cohort and independent 84-sample confirmation.
The confirmation median falls from 8.39885 to 0.74005 ms per 65,536 real reads.
Complete owner/Chunk state, values, allocation/hold state, Random state and
754 declared diagnostic leaves are checked outside timing. The promoted public
and failure-only targets also pass separate untimed controls. These finite
results establish neither unrestricted play nor an FPS improvement.

The initial Windows SDK Workbench shutdown profiles pass in 62.43 seconds,
with 8,169 checks. Their regenerated packet passes all 57 controls and the
public/private, exact-cohort-log and historical-failure audits. Each actual
capture retains 1,446 runtime files, 512 harness/CMake files, two binaries and
413 resources unchanged. The previous 57.11-second packet and its exact
validators/products retain their earlier scope. Formatting passes all 2,029
C/header/handwritten-fragment files with clang-format 18.

The full final-runtime public cohort passes 658/658 on Linux Clang 18 Debug
ASan/UBSan in 162.30 seconds under Xvfb/software OpenGL, with leak detection
and halt-on-error. Windows MSVC Release passes 658/668 in 270.92 seconds.
Both cohorts preserve all 4,607 source inputs; Windows also preserves 535
executables and 413 resources, Linux 536 executables. Every source byte matches
across hosts, including all 1,446 runtime files. These are CTest times; guarded
process/post-hash intervals are 275.58 seconds on Windows and 215.69 on Linux.

The ten Windows failures remain recorded: animals, creatures and Wolf lose
foreground to Chrome; reload, Cactus and Save and Quit time out waiting for
SDL keyboard focus; Torch, Water, Lava and Ladder fail saved-camera/picking
assertions. The latter groups do not independently establish an input origin.
The earlier focused Ladder and fresh Workbench passes remain separate results.
A single guarded Ladder control refuses launch after its three-second idle
check observes changed host input. No replacement scene pass or full Windows
pass is claimed. Native focus recovery, those pose failures and unrestricted
input stability remain unresolved.

The [hosted GCC build at `c478df81`](https://github.com/frankischilling/minecraft-c/actions/runs/41741440471/job/126283655414)
rejects an implicit nested-array qualifier conversion in the Ladder test
helper under C17. The helper parameter now accepts the existing matrix
directly. Every assertion and all 1,446 runtime files remain unchanged. The
actual configured command reproduces the error with GCC 13, then passes with
the same C17, warning, floating-point and sanitizer flags. Windows replay
passes 1,820 checks and all 70 rows in 0.77 seconds; sanitized Clang replay
passes in 1.10 seconds.

The qualifier successor has four fresh SDK Workbench captures: 8,340 checks
in 60.01 seconds, with all 57 packet controls and public/private, exact-log and
historical-failure audits passing. Each capture preserves 1,960 selected inputs
and 413 resources. Its runtime and SDK binaries match the previous 62.43-second
cohort; only the selected Ladder fixture source changes. The previous packet,
validators and actual captures remain retained. The broad runtime results
above keep their original source/product identities.

## Fluid rendering and provider-binding qualification

The current fluid comparison matches 104 original calls and 416 native
input/cell/geometry/pool rows, including 9,504 appended words. Original capture
uses nine fresh VMs with unchanged producer/helper bytes. All 31 packet controls
pass. Eight real section profiles and loaded Windows Water/Lava scenes verify
original position/UV words, immutable mesh reuse, WorldAccess dirty recompilation
and checked cleanup. Loaded colors retain their separate evolving-light scope.
See [fluid rendering](client/fluid-world.md).

Windows MSVC Release builds all targets in 453 actions. Its public cohort passes
664 of 665 tests in 381.66 seconds; Linux Clang 18 Debug ASan/UBSan builds in 457
actions and passes 655 of 656 tests in 165.15 seconds under Xvfb/software GL.
Both reject only the Workbench packet's obsolete current-source fingerprints.
All 4,579 source inputs remain unchanged within each cohort and match across
hosts. Windows preserves 532 executables and 413 imported assets; Linux preserves
533 executables. These counts and CTest times describe those complete cohorts,
including their recorded rejection. Guarded process intervals are longer.

The fresh four-profile Windows Workbench qualification passes 8,356 checks in
57.11 seconds. The packet is regenerated from the actual current captures;
all 57 packet controls and private/cohort/history audits pass. Earlier captures
retain their own source/product identities. The fixed-work
[provider-binding CPU comparison](../tests/benchmarks/light_drain.md) retains
its separate 84-sample result and unchanged work/state receipts. Neither these
tests nor the instrumented [frame profiles](../tests/benchmarks/client_frames.md)
establish unrestricted play, original whole-frame pixels or a general FPS gain.

## Torch checkpoint

`client.torch_world` passes 132 exact input/observation rows covering 66 original
calls and 14,640 appended words. Its native own-backing, FP admission and cleanup
receipts stay separate from original provenance. The original packet retains
twelve agreeing complete stdout streams, two observer-deadline failures with
exact trace prefixes, and a fresh public two-ordinary/one-JDI cohort. Completed
JDI evidence includes 286 EW queries,235 static reads,13 live Code pins and all
raw selected NW words. See [Torch World rendering](client/torch-world.md).

The Windows 167-action rebuild passes after the factory and draw corrections.
The focused ten-test cohort passes in 5.18 seconds, including Torch World, both
Torch packets, Smoke/Flame constructor/ticks and exact native draw, the existing
Explosion packet/constructor/draw, EffectRenderer draw and DK. Native draw
matches 18 rows, all 48 words per successful sprite and 25,165,440 own-inactive
words, with XN61/QU46/SN118/QU32 failure prefixes. The later full build after
the scene-helper change passes 33 actions. Formatting still covers 2,021
C/header/fragment files with clang-format 18.

The final Windows `client.world_selection_torch` scene passes 1,624 checks in
13.87 seconds (13.91 seconds CTest total). Its separately labelled entered
World draw uses actual Timer partial, performance setting 1 and independently
derived live PX.I/deadline operands. DN visits all four entries and both
recorded Smoke/Flame identities exactly once. The World call returns and
retires with full Timer bytes, loop frame/tick counts and loop clocks unchanged.
The caller then advances ordinary source execution: five returned World/HUD
frames include two reuse frames and one dirty recompile. The section retains
60 vertices,30 from Torch, source bounds and protected save bytes; `cleanup=1`
returns. This does not claim both recorded new identities are drawn in a later
full run-loop frame. Timer catch-up can legitimately expire Smoke first.

Earlier 13.15-second/1,454-check and 13.50-second scene passes, stronger ordinary-
frame identity failures, the missing-factory failure and deterministic native
fixture failures remain retained under their original premises. The entered
World proof and ordinary frame continuation have distinct scopes.

The [original particle packet](../tests/reference/entity/torch_particles/README.md)
records 37 constructor roots with genuine independent entropy and 30 deterministic
components across three VMs: 12 ticks, 8 successful draws, 4 draw failures and 6
Flame brightness calls. Original ticks declare no-clip=true. Real World owners
in the native fixture do not turn that cohort into a collision comparison.
Original pixels and general FPS remain unqualified.

The final full public cohorts pass 660/660 on Windows MSVC Release and 653/653
on Linux Clang 18 Debug ASan/UBSan. CTest wall times are 338.89 and 162.88 seconds,
respectively. Both retain 4,548 unchanged source inputs and 532 unchanged products;
Windows also retains 823 assets. Linux uses Xvfb/software GL with leak detection
and halt-on-error. All 1,445 runtime files match the current Windows copy.
The separate guarded intervals are 342.931 seconds on Windows and 221.573 seconds
on Linux; the latter includes post-run hashing. These intervals are not CTest
or FPS measurements. The runtime/C fixture bytes remain qualified while later
documentation and source-binding updates receive separate checks.

The four fresh Workbench shutdown profiles pass 8,137 native checks in 59.92
seconds: clean 1,826, Container 1,899, Player 2,254 and World 2,158. They retain 1,955
selected inputs (1,445 runtime, 508 harness and 2 products), 413 resources and
unchanged stopped/closed saves. All 57 packet controls pass in 1.679 seconds;
public/current/private/history and cohort-log audits pass. The preceding
8,337-check/61.47-second Cactus receipt remains historical.

Leaf, Sand and TallGrass scenes pass together in 33.02 seconds: 8.05, 12.57 and
12.36 seconds individually. Each retains 1,956 selected inputs and 413 resources.
Their final checks are 527, 580 and 2,073; stopped/closed saves remain identical
across 12, 13 and 13 files respectively, with `cleanup=1` and windows absent.

Strict GCC 13.3 syntax checks pass all 27 changed translation units across 28
actual configured option sets, with no failed or unconfigured units. All 2,203
C/header/CMake inputs stay unchanged on both hosts. clang-format 18 checks 2,021
C/header/fragment files. The source-binding audit before this documentation
follow-up covers 11,051 entries in 4,547 files; binding refresh has its own check.

The preceding [Cactus hosted run at `193192e1`](https://github.com/frankischilling/minecraft-c/actions/runs/41678998367)
passes all four jobs:608 Windows tests in 335.75 seconds, 665 GCC tests in 498.34
seconds, 665 Clang tests in 499.58 seconds, and formatting for 2,015 files.
Controller mirrors and lifecycle checks pass on all three native hosts. This
hosted result has its own commit scope and does not qualify the new Torch work.

`client.cactus_world` matches all 25 original Cactus wrapper/body observations
and their declared texture inputs, including 5,232 appended words, reached
nullable failures and unchanged fields. `tools.cactus_world_packet` runs 19
controls over three agreeing original VMs, 669 source EW query entries, 444
ordered translation stores and live Code pins. Native outer-row equality is
separate from an unimplemented native per-query trace comparison.

The Cactus checkpoint's `client.chunk_compile` checks an actual Sand/Cactus
section's 66 vertices, list reuse, dirty recompile and its then-unsupported Torch
prefix. The optional Windows `client.world_selection_cactus` authors a saved Player pose
and real saved Block data, then checks picking, selection outline, visible
60-vertex section, returned frames/HUD, reuse and actual WorldAccess recompile.
Its isolated 1,484-check scene passes in 11.53 seconds with protected files and
cleanup checked. The preceding failure records Remote Desktop foreground,
lost focus and the source Pause screen while all draw children returned.
No source guard or failure assertion is relaxed. See the
[component evidence](client/cactus-world.md) for exact limits.

The final Cactus runtime passes all 654 Windows MSVC Release public tests in
344.06 seconds and all 648 Linux Clang 18 Debug ASan/UBSan public tests in
150.29 seconds. The Windows Cactus loaded scene passes in 13.37 seconds.
Both full runs retain 4,507 unchanged source inputs and 529 unchanged products;
Windows also retains 823 assets. All 1,442 runtime files match across hosts.
Linux uses Xvfb/software GL, leak detection and halt-on-error. All seven changed
C translation units pass strict GCC 13 syntax checks; formatting covers 2,015
C/header/fragment files. Final documentation/binding edits are checked separately
and preserve all tested runtime and C fixture bytes. Earlier focus failures
remain recorded; this successful cohort does not establish desktop stability.

`client.inventory_geometry` runs the full production CV body in fresh immediate
and GL_COMPILE processes. Submitted geometry matches 216 original face batches
and all 7,596 active words; 2,772 inactive words retain each process's own prior
backing. Seventeen whole-call inputs/returns and a separate native source-alias
admission process retain their actual fields, bounds, known-color and ownership
checks. The three authored direct AO profiles keep the existing backend's
unknown current-color state rather than substituting a guessed value.

`client.nw_translation` matches 106 original calls; `client.piston_inventory_texture`
matches 34,612 original rows. Their separate packet corruption tests preserve
the original source, captures and failure scopes. `tools.inventory_geometry_packet`
runs 19 controls across both source modes. Its bounded per-batch mutations
cover all packed-vertex positions and active word roles; the earlier exhaustive
negative loop was stopped after 243.92 seconds and retained privately. The
bounded primary controls pass in 3.732 seconds, with the three supplemental
mode controls in 0.083 seconds. Positive native geometry still compares every
active word; this test-runtime change does not supply an FPS measurement.
The separate `tools.inventory_side_chains_packet` runs 16 controls over 30
original nested-getter outcomes, 80 entries and both SS5 failure frames.

Initial native integration exposed two fixture defects: reused CV storage
omitted the new object's default-zero fields, and buffered C result rows
interleaved with a second Registry's genuine PrintStream output. Fresh logical
CV storage and an explicit transport flush correct those producers. A separate
real getter mismatch corrected the Piston predicate to preserve Java's NaN
fallthrough. Original oracles and strict expected comparisons remain unchanged;
all earlier failures and raw captures stay retained.

The first complete Linux public cohort passes 645/646 in 145.49 seconds. Its
new geometry fixture misses the original observer's current-color query and
therefore sees the initial white ledger before Mesa commits an authored Color
call. The fixture now reaches that same real query before input inspection;
Windows and sanitized Linux geometry rechecks pass with unchanged expected
values. Post-AO inspection remains passive and unknown color stays unknown.

The preceding Item geometry runtime passes 646/646 Linux Clang 18 Debug ASan/UBSan
public tests in 148.54 seconds. Windows MSVC Release passes 650/651 in 290.25
seconds. Its World-selection scene records Remote Desktop holding foreground,
lost SDL focus and the ordinary source Pause screen. The unchanged isolated
recheck passes in 38.44 seconds. The preceding Windows cohort passes 650/651 in
258.65 seconds with the same foreground-loss condition during the animal scene;
its unchanged isolated recheck passes in 42.00 seconds. These remain separate
failed observations, not an aggregate all-pass Windows cohort.

Both final broad runs retain 4,488 unchanged source inputs and 528 unchanged
products; Windows also retains 823 assets. All 1,441 runtime files match across
hosts. Linux uses Xvfb/software GL, leak detection and halt-on-error. Subsequent
documentation/source-binding changes are checked separately and do not change
the tested runtime or C test sources. All eight changed C translation units
pass strict GCC 13 syntax checks; formatting covers 2,013 C/header/fragments.

The preceding Cactus Windows Workbench cohort passes all four shutdown scenes
and 8,337 native checks in 61.47 seconds, retaining 1,948 selected inputs and
413 resources. All 57 packet controls and the private/cohort-log audits pass. Leaf, Sand and Tall Grass source-input scenes pass in 29.48
seconds total, retaining 1,949 selected inputs, 413 assets and unchanged
stopped/closed save bytes in each scene. Earlier Sand foreground-loss failures
remain separate. A preceding Workbench setup failure records native game
foreground with no SDL keyboard focus; its cause remains unconfirmed. The
unchanged succeeding four-profile cohort passes without changing the focus
guard. These observations do not establish general desktop stability.

The Block inventory comparison runs as `client.inventory_block` and retains
13,098 original behavior rows, 17 Leaf rows and native admission/ownership
controls. `client.tall_grass_tint` compares 28 direct World/particle rows;
`client.tall_grass_harvest_controller` compares 192 rows from 68 complete
original controller profiles. Their separate packet tests reject changed
observations and incomplete reference bindings.

The opt-in Windows `client.sand_harvest` and `client.tall_grass_harvest` scenes
use real source input for mining, dropped-Item drawing, pickup, held rendering
and Inventory. They independently decode typed NBT and check stopped save
bytes through native cleanup. See [inventory rendering](client/block-inventory.md)
and [TallGrass harvesting](client/tall-grass-harvest.md) for the exact scene
requirements and retained failure history. These scenes require imported assets
and a desktop; public CPU comparisons do not replace them.

The optional `mc_benchmark_light_drain` target and
[runner](../tests/benchmarks/light_drain.md) measure complete public drains
with matching work/state receipts outside timing. The retained Windows A/B
record has 21 samples per variant and a 6.76% median CPU reduction. It supplies
no gameplay FPS claim or timing threshold in CTest.

Initial integration runs pass 643/644 Windows public tests in 279.25 seconds
and 638/639 Linux Clang ASan/UBSan tests in 156.44 seconds, with unchanged
sources/products and matching runtime files. Both fail the same HUD cleanup
fixture: it expects Grass inventory color to remain unimplemented. A targeted
observation instead returns a complete HUD with both cube Items and 12 faces.
The corrected test asserted that success, then used the then-unsupported Cactus
geometry to exercise actual failed-child cleanup and repeated Font refusal.
All detailed failure/ownership assertions remain; the retained CV failure PC
is 324. Separate Windows and sanitized Linux HUD rechecks pass.

Fresh current-source Windows scenes pass 496 Leaf checks, 1,486 TallGrass checks
and 853 Sand checks. Each retains 1,939 selected inputs and 413 assets, with
independent typed NBT and equal stopped/closed save copies. The current TallGrass
run punches three plants, publishes 192 destruction particles and reaches one
Seed, three held frames and three Inventory frames. Four Workbench shutdown
profiles pass 8,328 checks in 58.53 seconds; all 57 public packet controls and
private/cohort-log audits pass. One mixed-cohort Sand run fails its SDL-focus
gate during pickup and still completes checked cleanup. Its unchanged isolated
recheck passes in 9.76 seconds. The focus-loss cause remains unproven; these
finite passes do not establish uniform desktop stability or original pixels.

The preceding runtime passes all 634 Linux Clang 18 Debug ASan/UBSan public tests
in 169.24 seconds, with leak detection and halt-on-error under Xvfb/software GL.
All 4,374 copied files and 522 executables remain unchanged; all 1,438 runtime
files match Windows. Windows Release passes 638/639 public tests in 215.48 seconds,
preserving 4,374 sources, 522 products and 823 assets. The Creature/Slime case
records external Remote Desktop foreground ownership, SDL focus loss and the
source Pause screen. This does not identify the cause of prior zero-draw failures.
An unchanged Creature recheck passes Slime and then records the same external
foreground loss during Creeper. Neither attempt establishes uniform desktop
stability.

Those full public suites precede a test-only GCC portability follow-up.
Runtime bytes remain unchanged. The follow-up removes a shadowed test local
and makes benchmark setup nibble extraction explicitly unsigned, outside
timing. All 19 changed C translation units pass strict GCC syntax checks;
Windows and sanitized Clang rebuilds and the color replay pass. Fresh Leaf
and four-profile Workbench SDK captures bind the updated test sources.

[Concrete Block harvesting](client/block-harvest.md) adds
`client.block_harvest` and `tools.block_harvest_packet`. The Windows Release
controller comparison matches 63 original scenarios and 208 exact rows;
four native failure-prefix controls bring the run to 67 fresh processes and
6,158 checks in 1.39 seconds. The packet has 32 validation tests, including
31 rejection controls. Its 29 supplemental direct original calls remain
outside native direct-entry coverage.

The [provider presence comparison](performance/world-queries.md#provider-presence-measurement)
retains five CPU scenarios, 30 fresh processes and 1,260 samples. Baseline and
indexed candidates vary only one provider object over the same earlier compiled
library closure. Semantic cache controls pass before and after that change.
Its failed six-process native frame cohort is retained with no FPS aggregate;
foreground loss and selected test-source edits invalidate intervals.

The [World query CPU benchmark](performance/world-queries.md) has an optional
`mc_benchmark_world_queries` target and an asset-independent runner. Its
recorded Windows A/B samples verify values and complete declared state outside
timing, with no timing thresholds in CTest. It does not measure FPS.
[Held Item mining](item/mining.md) adds public `item.mining`, `item.combat`,
`client.mining_controller`, `client.mining_tools` and `tools.item_mining_packet`
coverage for speed, harvest, destruction and statistics, with original packet
comparisons and separate native ownership/failure controls.

The earlier query/tool runtime passes 632/632 Linux Clang 18 ASan/UBSan public tests in
173.49 seconds, with 4,338 source files and 520 executables unchanged and all
1,434 runtime files matching Windows. Windows passes 633/637 in 226.45 seconds
and 636/637 in 250.01 seconds; each keeps 4,338 sources, 520 products and 823
assets unchanged. The first cohort fails light/Spider/Wolf/Zombie scenarios;
the second passes those and fails Chicken's zero-draw compound assertion.
Unchanged isolated probes pass. Two separate 370-test CPU load cohorts pass,
while two native scenarios lose foreground to Remote Desktop before their
renderer assertions. The original zero-draw failure remains unexplained;
no assertion or backend behavior is changed to conceal it.

The [Windows frame toolkit](performance/world-queries.md#matched-windows-frame-intervals)
records a separate valid matched pair and the complete failed longer repeat.
Its public build/run smoke passes strict focus, camera, source-screen, ownership
and cleanup checks at 20.88 FPS. This qualifies the declared finite scene and tool,
not global graphical stability or extended gameplay.

## Current targeted and public qualification

The Workbench runtime passes all 630 Windows public tests in 326.54 seconds
and all 625 Linux public tests in 189.95 seconds. Windows snapshots keep all
4,275 authored inputs, 512 built products and 823 assets unchanged. The Linux
Clang 18 Debug run uses ASan/UBSan, leak detection and halt-on-error under
Xvfb/software OpenGL. All 4,275 copied files match between hosts. Formatting
passes for 1,979 C/header/fragments; source bindings cover 10,391 entries in
4,274 files. Later documentation and proof metadata updates leave production
source unchanged and receive separate binding-sensitive checks.

The [Workbench SDK](client/workbench.md) passes 1,853 checks in 22.96 seconds
on Windows MSVC Release: real crafting, placement/activation, both Shift
transfers, close drops, three equipped-Pickaxe frames, ordinary save, exact
Inventory/Item NBT and cleanup. Independent decoding checks 403 saved Chunks,
the placed Table and unchanged unrelated region bytes. The same runtime passes
the preceding Inventory SDK profiles in 16.71 seconds with 705 checks and
22.75 seconds with 828 checks for Pumpkin armor. Selected source inputs and
assets remain unchanged. These are finite acceptance timings, not FPS results.

Full Windows Release and Linux Clang 18 Debug ASan/UBSan builds pass. The
15-test component selection passes on Windows in 1.69 seconds and sanitized
Linux in 4.34 seconds, covering the Workbench original projection, lifecycle,
Container, getters, activation, geometry, Creeper damage and packet controls.
Original/native completed draws retain their distinct scopes. The historical
full-suite results below describe their earlier checkpoints.

The frozen runtime passes all 611 Windows public tests in 280.15 seconds and
all 606 Linux public tests in 145.58 seconds. Windows snapshots confirm all
4,105 source inputs, 499 built products and 823 assets unchanged across the run.
The Linux full build and public suite use Xvfb/software OpenGL and Clang 18
ASan/UBSan with leak detection and halt-on-error, after a test-only `size_t`
cast fix. The 4,105-file source archive matches on both hosts.
Formatting passes for 1,932 files, and the binding audit covers 9,921 entries
in 4,104 files. These are finite suite results, not a claim of global graphical
focus stability. Hosted checks apply to their exact tested commit; SDK,
full playable client and FPS qualification remain separate.

The historical broad Linux snapshot builds fully and passes all 597 public tests in
166.82 seconds under Xvfb/software OpenGL with display tests, Clang ASan/UBSan,
leak detection and halt-on-error. The later held-Stack diagnostic/frontier
correction has separate Windows/Linux 747-check component coverage. The
asset-dependent Linux SDK death/autosave encounter remains unqualified.

The historical Windows full run passed 593 of 602 public tests in 215.03 seconds.
Its 3,293 selected execution inputs and 823 resource files remain unchanged.
Two failures record actual foreign `msrdc.exe` foreground activation in the
Slime and Cow profiles; the client correctly pauses. Seven other failures are
source-binding rejections: the failure-only diagnostic fixture changed after
the preceding binding refresh. The source declarations are now refreshed and
audited across 9,789 entries and 4,050 files. The exact seven rejected tests
all pass in a separate 13.29-second rerun, with comparisons and guards unchanged.
The historical 593/602 run remains failed; its focused metadata resolution
did not itself establish a full passing result. Whole Windows graphical focus
stability remains unqualified.

The preceding 26-test regression selection passes 24 in 188.02 seconds, with
2,693 selected execution inputs and 410 resources unchanged. Slime and Wolf
failures both have actual Remote Desktop foreground owners: Slime game PID
41924 versus `msrdc.exe` PID 24888, and Wolf game PID 38344 versus `msrdc.exe`
PID 45416. The Slime receipt records class `TscShellContainerClass`, NULL
game-thread focus/active windows, no SDL keyboard focus and visible nonminimized
Frame/Canvas with correct parentage. Local attack passes in 12.65 seconds within
that selection. A separate instrumented repeat passes 1,900 native checks.
These owner receipts qualify only their instrumented failures; older
uninstrumented foreground owners remain unknown. Focus behavior and the
immutable-file predicate remain unchanged.

Earlier Windows results retain their exact snapshot scopes:

- The 21-test targeted selection passes in 74.09 seconds, with 2,693 selected
  inputs and 410 resources unchanged.
- The original broad run passes 601/602 in 294.30 seconds. Spider rendering and
  cleanup return, then save-byte immutability fails. Independent decoding finds
  Pause, World time 10 and 48 changed Chunk records. This is separate from the
  qualified period-40 attack autosave.
- Corrected actual-focus/frame guards and SDK acquisition retain every byte
  predicate and do not resume Pause as a substitute. Five corrected tests pass
  in 112.40 seconds: creatures 43.97, animals 33.12, Zombie 11.09, Wolf 11.33 and
  attack 12.85 seconds.
- A later parallel broad run passes 601/602 in 255.61 seconds. Its new guard
  rejects actual Chicken focus loss with Pause, no native/keyboard focus and no
  SDK grab. All 3,293 selected inputs and 823 resources remain unchanged.
- Disjoint phases pass 541/541 nongraphics tests in 102.93 seconds, then 60/61
  serial graphics tests in 310.19 seconds. Repeat fails with Pause and no
  focus/grab. The same selected input/resource counts remain unchanged. The
  local attack scenario is not invoked after that failed graphics gate.

Selected hash inventories do not establish a complete environment audit.
Hosted evidence applies only to the exact tested commit. Earlier original
comparisons and finite graphical passes retain their own declared scopes.

## Retained World reload ownership

The loader allocates successive invocation records without a fixed load count.
Terminal classification checks screen-node order against reciprocal Load links
and the complete class count. Direct controller-owner slots avoid repeated
screen-history searches. These ownership changes add no frame-loop work; no
FPS or frame-time improvement has been measured. Old World graphs still remain
allocated until shutdown. Reclaiming them during play remains necessary.

A retained Windows Release Tiny run passes 7,037 native checks across ten
World loads and ten ordinary Save and quit transitions. It reopens the same
World, alternates two Worlds, then preserves a real eleventh conversion failure
before acquiring storage. Independent replay of the saved decoder report
checks all ten save stages, twenty raw disk snapshots and reopened stable
Player fields. External-owner refusals preserve all World graphs for retry;
checked cleanup closes both native windows without further save writes. The
controller did not record execution-time executable/source hashes, so this
retained result does not prove correspondence with the current executable.

A separate hash-bracketed Windows Release snapshot passes nine tests in
62.66 seconds. Reload completes 6,417 checks in 36.96 seconds; save/title passes
in 17.94 seconds. All 1,539 selected execution inputs and 410 selected resource
files remain unchanged. The inventory includes all runtime and CMake sources,
the executable/DLLs, build metadata, four chosen fixture/decoder files and the
local wrapper. Other test support files, imported icons and desktop/driver
state are outside that inventory. Subsequent runtime changes need a fresh run.

Seven earlier adjacent Windows screen/menu/World and terminal-inventory tests
pass in 4.18 seconds. Another registered pair passes reload in 38.92 seconds
and fails save/title in 4.95 seconds at its initial native Canvas focus check.
The later passing snapshot preserves that failure. Linux ten-load graphics,
failures after a successor acquires storage, unrestricted focus/reselection,
default-Far performance and extended play remain unqualified. The
[native receipt](../tests/reference/client/world_reload/native-validation.json)
and [ownership contract](client/block-selection.md) record the finite scope.

## Complete death loop and source autosave

The Windows GY component passes 193 checks and seven exact original tick rows
in 0.17 seconds. Its CPU draw component passes 115 checks and six original draws
with 48 exact words per draw in 0.14 seconds. Eight packet tests pass in 0.18
seconds; the three-test selection passes in 0.23 seconds. Constructor/Math
entropy remains independent of the selected deterministic tick/draw comparison.
Two existing RenderGlobal-access and sky-change controls pass in 0.35 seconds
after preserving Java `dcmpl` NaN continuation into the particle-name comparison.

The strengthened Windows SDK Sheep encounter passes 1,230 checks in 13.90
seconds. Normal Timer ticks complete twenty distinct GY particles, real World
removal at death age 21 and three further World/HUD frames. It then observes
the real post-removal period-40 autosave: old World time 39, next time 40,
24 eligible Chunks and return before the source time store. Independent NBT,
region and entry/exit disk verification checks saved time 39 and Player Score
14. Declared inputs and imported resources stay unchanged. The observer is
compiled only into the test target; normal gameplay has no observer hook,
autosave suppression or repaired time. The entry observer preserves cold
EntityList phase/maps/counts across 380,628 bytes before and after its own work,
with zero selected-slice calls at actual source entry. Direct NBT traversal and observer-owned IDs perform no early
Registry initialization. The region mask permits only selected headers and
exactly four length bytes plus declared record length at the new offset; old
payloads and reused tail padding remain protected. The sixteen-case corruption
suite passes in 0.91
seconds; the two tests pass in 14.85 seconds with checked native cleanup.

The earlier frozen Windows cohort passes twelve of thirteen tests in 101.48
seconds with 2,669 selected execution inputs and 410 selected resources unchanged.
Reload/save/title/menu pass, but the attack scenario stops at `ls.U:489` and
`n.a:296` missing GY construction. After particle implementation, a 602-check
native death/removal continuation returns but the old immutable-disk gate rejects
a real autosave. These failures remain historical prefixes; the current strict
audit validates the observed source saves without relaxing their content.

The pre-GY Linux full build and sixteen focused ASan/UBSan tests pass in 27.76
seconds. Six fresh Linux particle/renderer/packet controls pass in 0.63 seconds,
including GY 193 checks/seven original ticks and draw 115 checks/six exact word
sets. The broad Linux snapshot builds fully and all 597 public tests pass in 166.82
seconds with display checks under Xvfb/software GL and ASan/UBSan. Its separate
SDK encounter remains unqualified. The separate Windows focus failures above
remain open; hosted validation keeps its exact tested-commit scope. [Explosion particle scope](entity/explosion-particle.md) records exact
limits. No original full-frame/pixel, Wool pickup, save-restart or extended-play
claim follows. No FPS, frame-time or hosted-speed result is claimed.

## Held Item attacks and direct extrusion

The Windows component selection passes eight tests in 17.75 seconds. The
native held-attack harness executes all 422 declared deterministic cases and
three lethal Cow cases on genuine owners, passing 37,416 checks. The
[packet](../tests/reference/entity/held_item_attack/README.md) identifies all
38 actual Item Classes and inventories 202 original IDs. Its ten corruption
tests protect typed fields, ordering, overflow/break/Saddle boundaries and
per-process Cow Random/sound/drop/publication audits. The older five unarmed
rows remain unchanged. The current Player attack component passes 1,804 checks,
including 1,056 checks in twelve new callback/order controls; direct Item combat
passes 588 checks. These authored controls retain their separate original
comparison scopes. A later six-test current core selection passes in 4.14 seconds.
The full Windows build completes all 370 steps. The final 611/606 public suites
above qualify the frozen runtime on their respective hosts.

The [geometry packet](../tests/reference/client/held_item_geometry/README.md)
observes real original RA/NW execution with genuine App/Engine/Font/Player/Stack
constructors and a hidden Pbuffer. Read-only JDI captures all six flushes for
five Swords and Bow, with live Code pins and ordinary completion checks.
Native CPU execution of the same production emission kernel matches all 36
groups and 19,008 words. Eight geometry corruption tests pass. The actual
Font-used initial buffer is retained; zero inactive color/reserved words give
this full-word comparison its finite prior-state scope.

The damaged-Item overlay comparison now passes nine original profiles with
24 rectangles and 576 exact active XYZ/color words. The original completes
24 GL draws; native CPU controls execute entered numeric/rectangle prefixes
and zero completed draws. Each process checks inactive words against its own
prior backing, retaining all 1,152 raw words and genuine stale Font UV contents.
The [fixture and scope](client/gui-ingame.md#damaged-item-overlay) include eight
live original Code pins and eight passing packet corruption controls. The
Windows `client.inventory_block`, `tools.item_durability_overlay_packet` and
`client.item_durability_overlay_cpu` selection passes in 0.76 seconds.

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

Earlier GUI-color, Dirt-hand, maximum-durability, focus/Pause and unconsumed-click
failures remain failed historical runs. A later conservation assertion wrongly
counted an unrelated distant Seed Item, ID 295, after correct Wool publication.
The observer now follows only the actual active `GS.d` Sheep producer. It does
not require conservation across unrelated World Items. Sixteen public Inventory
corruption controls run in CI and reject incorrect saved-slot observations.
The passing public suite does not resolve unrestricted focus stability or the
separate Linux saved-World SDK encounter.

The geometry packet optimization replaces only a three-row `deepcopy` in the
comparison tests. It preserves eight tests and 478 comparison calls, with source,
captured helpers and fixtures unchanged. A paired run decreases from 11.352 to
10.662 seconds, about 6.1%; this measures the packet tests, not client FPS.
Hosted checks apply to their exact tested commit.

## Player attacks and reached graphical dependencies

Earlier Windows and Linux Clang ASan/UBSan `entity.player_attack` snapshots each pass 747
authored checks and match five unchanged-original integer/Boolean rows. The
held-Stack control recorded the correct `iz.a(sn):9` child frontier and required
unchanged target health/statistics before checked cleanup. Windows completes
its component in 0.20 seconds (0.23 seconds for the enclosing test); Linux
completes it in 0.28 seconds (0.30 seconds enclosing). Six
packet tests reject corrupted semantic fields and packet shapes. All eleven
canonical Overworld Mob classes have RAW/removed-flag picking controls with
the unchanged 0.1 border; original reflection and method pins identify inherited
LS/SN bodies. Wool inventory controls preserve white color, no-op shape,
literal textures and bounds across sixteen metadata values. Original reflection
identifies EE/UU inheritance; sixteen actual original color and BI Item-icon
calls retain separate coverage, including inverse low-four-bit damage mapping
and inherited GM leaf pins.

The earlier bounded Windows SDK Sheep encounter passes 507 checks in 10.37 seconds; the
inventory-Block regression passes alongside it in 0.05 seconds. The actual
source ray finds the published health-1/score-7/color-0 Sheep. SDK left click
executes fatal hurt, score/kill statistics and Wool publication; three World/HUD
frames and visible Wool return before checked native cleanup closes both windows.
All 1,393 selected runtime/harness inputs and 413 resources remain unchanged.
Other Python helpers, toolchain and desktop state are outside this inventory.

The earlier strict damage-dealt expectation of 1 failed. A read-only death-sound
callback now samples one Player Y-velocity operand while the attack is active.
Its word `bfb41205c28f5c29` is negative, requiring the original damage-2 bonus;
actual victim health -1 and damage-dealt 2 agree. No Player field is repaired.
Earlier dependency failures keep their own prefix scope. This finite encounter
gives no original graphics, Wool pickup, save/reload or extended-combat result.
[Player attack scope](entity/player-attack.md) records the implemented order,
retained failures, entropy limits and remaining combat work.

## Animal death and retained Entity drops

The native fatal Wolf regression first stopped at `ls.a:316` with health zero,
no dying flag and no wool Item. It now executes the actual death callbacks,
Sheep drop, Item constructor and World/Chunk publication. Windows Release
and Linux Clang18 ASan/UBSan each pass 2,709 authored animal-death checks,
69 shared Entity-drop controls and 43 original comparison rows. The retained drop module also replaces Falling
Sand's duplicate inherited drop body.

The new unchanged-original capture constructs 38 real Items across 42 profiles
and 43 calls. Read-only JDI validates 234 Random returns and 54 live method
pins. Independent native/original audits preserve each process's actual Math
stream and constructor entropy. Original publication exceptions and native
I/O callback failures compare only their completed source state and remain
different categories. Eight packet corruption controls pass with the supplied
archive. [The death contract](entity/animal-death.md) records exact scope and
reproduction commands.

Failure work stays on the actual victim. Controls verify NULL error output,
active/BUSY retirement, late reads, already-published Items and targets outside
World membership. World error retirement follows the typed failed victim;
terminal admission refuses its pending death before changing the graph.
The late-watcher control exposed a stale diagnostic location after the first
getter returned. Each fresh getter now records its own reached invocation
before reading the watcher. The source failure and earlier prefix are retained.

The complete Windows and Linux builds pass. The focused Windows selection
passes seventeen tests in 25.03 seconds. Linux passes sixteen in 12.84 seconds
and its terminal-inventory regression in a separate 0.52 seconds, with leak
detection and sanitizer halt-on-error. Formatting checks 1,912 C source,
header and fragment files. These results precede the broader hosted checks.

The broader Windows public run passes 595 of 596 tests in 233.21 seconds.
World selection returns its native rendering and cleanup receipts, then fails
its immutable-file audit. Independent decoding finds metadata rotation and 48
Chunk rewrites at World time 10, consistent with two real Pause drawing saves.
The repeat fixture previously credited World/HUD returns beneath that overlay.
It now requires no screen, source focus, an unpaused App, actual native active
and keyboard focus, and SDK mouse capture before crediting any repeat frame.
Every byte-continuity predicate remains. The rebuilt full selection test passes
in 38.21 seconds in isolation. This diagnostic improvement and finite rerun do
not establish stable focus under concurrency or replace the recorded broad failure.

## Named-data identity validation cost

One paired local Windows CPython 3.14.3 run changes from 25 validator tests in
31.124 seconds to 28 tests in 27.436 seconds. Scans of the same client graph
with 1,927 identities take 0.236 to 0.242 seconds before the change and 0.106
to 0.112 seconds after it. The selected profiler call count falls from
2,430,484 to 1,203,584. These local measurements do not establish hosted CI
or gameplay/FPS performance.

The validator queues containers instead of scalar leaves and validates each
identity's syntax once. Every one of the 43,924 reference occurrences still
receives its type and class-consistency checks. The graph budget still counts
scalar leaves and repeated container occurrences. Three added controls verify
passive traversal, late conflicting owners, exact budget boundaries, null
pairs, repeated aliases and invalid identity/class types. No comparison field
or corruption check was removed.

## Region-validator preparation cost

One paired local run of the region-writer Python tests changed from 34 tests in
33.674 seconds to 35 tests in 28.366 seconds. The host ran native Windows
CPython 3.14.3 on an Intel Core i9-10900F at 2.80 GHz, with 10 cores and 20 logical
processors. This was a single pair of runs, without controlled background load
or a repeated statistical benchmark; it does not establish hosted CI speed.

The validator now borrows read-only snapshot arrays, copies only fields needed
for the closed-handle and timestamp comparisons, and compares identical files
in bulk. All corruption cases remain. The added control checks that audit and
comparison leave every input field unchanged and reject a changed byte outside
the permitted timestamp slots. Under cProfile, recursive deep-copy calls fell
from 54.3 million to 23,516. All 316 typed state validations remained; integer
checks increased from 36.225 million to 36.227 million with the new control.
These measurements concern test validation work, not gameplay performance.

## Native desktop ownership and animal tick continuation

The asset-dependent World scenarios now share a CTest desktop resource with the
menu and SDK window checks. CPU tests can continue in parallel. The first
592-test Windows run passed 584 tests and failed eight: three obsolete Cow
damage expectations stopped one Mob test, and competing native windows broke
seven graphical tests. A separate two-test run reproduced the focus collision.
The corrected eight-test graphical cohort passes in 181.70 seconds with every
assertion retained. This is a focused rerun, not a fresh all-592 qualification.

Focus-required load frames request real native focus. A valid loaded but
ungrabbed World can acquire input through the actual Mouse press and
`Minecraft.k:442` focus call. The fixture waits for ordinary source ticks
before offering input within the original 200 ms rule; it never changes the
Timer, source clock field or focus Boolean. It checks the grab, released
button and unchanged gameplay counters. Earlier isolated focus failures remain
recorded; these finite passes do not establish unrestricted focus stability.

Cow suffocation, drowning and lava profiles now complete their actual damage
and full Mob ticks. Windows and Linux each pass 113,945 native checks against
a fresh 62-case unchanged-original capture and its separate read-only JDI run.
The comparison checks 19,838 typed values, 14,558 identity relations and 75
presentation events. The three Cow profiles check each process's own exact
shared-Math draw and direction without equating independent constructor
entropy. Their earlier damage-entry records remain separate evidence. Lava's
later weak fire hit still resets the idle counter before damage suppression;
its final fire timer is 601.

## Create World and reached natural interactions

The [Create World lifecycle](client/create-world.md) now has a full native
Windows Release scenario from empty saves. The current run passes 3,266 checks
in 49.82 seconds, creates seed 777 with 289 preparation samples and the initial
forced save, returns three World/HUD frames, saves to the title, and reselects
the actual disk World for three more frames. Independent NBT decoding checks
390 Chunks across four regions and the selected live Player/WorldInfo values.
Three corrupted metadata copies are rejected. Both host windows close and
native terminal cleanup returns. The [run summary](../tests/reference/client/create_world/native-validation.json)
records its 1,394 bound inputs and 413 immutable imported-resource files.
The earlier 54.99-second run has different natural inputs and an older diagnostic
site; these are finite execution records, not a controlled speed comparison.

The preceding creation selection passes all 22 Windows CTests, including ordinary save/title.
All 20 corresponding Linux Clang ASan/UBSan CTests pass in 14.33 seconds,
followed by a separate X11 SDK input check. RO/FJ model tests complete 42/207
checks. Crossed-plant replay matches
125 exact unchanged-original CPU rows on both hosts; native Water/Lava controls
complete 306 checks. Snow's 700-check suite now includes the minimized 22-layer
Windows stack-overflow regression and a failure after eight distinct removals.
The [Falling Sand tick](entity/falling-tick.md) passes 112 native checks and owns
its failed constructor/publication/placement prefixes through checked cleanup.

A later natural Wolf attack failed at the previously missing concrete body.
The [Wolf component](entity/wolf-attack.md) now executes pounce and bite routing;
nonfatal [animal damage](entity/animal-damage.md) now returns through its actual
LivingEntity body. Both hosts pass the Wolf component's 75
authored checks and match all 24 unchanged-original CPU rows. These component
results remain separate from the full Windows graphical lifecycle.
The preceding damage selection passed thirteen Windows tests in 37.90 seconds
and thirteen Linux Clang ASan/UBSan tests in 29.17 seconds, including the region
validator. Animal damage then passed 145 authored checks and 27 original rows
per host, with a fatal sound checkpoint and distinct throwing-observer/native-I/O
outcomes. That historical scope preceded the completed animal death body above.
Original GUI/pixels, the full Linux native lifecycle, default-Far performance,
unrestricted reselection and extended play remain unqualified.

## Mining controls and execution-guard cost

The [mining contract](client/mining.md) describes the public controller,
WorldAccess, DiggingParticle and inventory-Block controls, plus the separate
local SDK save/pickup scenario. The latter requires supplied imported resources
and does not run in public CI.

Three final Windows MSVC Release scenarios pass in 21.53, 22.39 and 19.46
seconds. The final run completes 1,843 native checks. It performs three genuine World loads and two ordinary
save/title transitions. Independent decoding checks air/metadata at (0,64,2),
the live-entry Player fields, all persisted Item bodies and the final one-Dirt
Inventory. The decoder searches all allocated Chunk records, including cross-Chunk
drops; incidental seed Items are preserved in the comparison. Three actual BB frames and three
nonempty HUD/hand frames return, with no runtime pose/Hit/Timer/progress writes.
Nine focused component/lighting/HUD tests pass on Windows Debug and Linux
Clang18 with ASan/UBSan; their finite evidence is separate from this Release
SDK scenario. Debug fresh-click admission under concurrent build load remains
a recorded failure. See the [validation record](../tests/reference/client/mining/native-validation.json).

Mocked JDK/process execution guards now use small real source trees through
`tests/support/attributed_project.py`. They still read and hash real driver,
declared Java, helper and authored native bytes. Real same-length source changes
must fail the final audit. Production collectors, native replays and the positive
World-storage source-binding test continue to inventory the actual checkout;
the full positive control also copies and binds its constructed Git tree.

A WSL Python 3.12.3 cProfile run of eight acquisition execution guards took
273.981 seconds before this change. The same group, with a ninth source-mutation
negative, passed in 2.225 seconds afterward. The checkout was on `/mnt/c`, the
fixture on the Linux temporary filesystem, on an Intel Core i9-10900F with
10 cores and 20 logical processors. This measures test preparation cost, not
gameplay performance or hosted-runner throughput. No timeout or source assertion
was relaxed. Concurrent source edits still invalidate the full binding test.

## Client Mob NBT and source World persistence

`entity.client_mob_nbt` loads all eleven client Overworld Mobs through the real
source World factory and Registry. Two full saves and two reloads check 83
snapshots: 61 common original cases and 22 own-field readbacks from new Worlds.
The fixture emits 82 binary NBT files and one false Pig Boolean result. Each
host's executed headless fixture passes 972 native checks. The separate
`entity.client_mob_nbt_wolf_owner` profile passes 43 checks for counted UTF16,
equal-owner identity at budget zero, overlapping replacement limits, retained
reader stores and external String holds through Entity/World/class retirement.
These ownership limits are native policy, without Java OOM equivalence.

`entity.player_nbt_errors` retains the measured 544-byte diagnostic contract and
checks value expansion of actual cold-Skeleton and first/repeated Sheep class
failures after owner retirement. Its authored all-member matrix remains a
separate passive storage control. See the [Mob contract](entity/mob-nbt.md).

```text
ctest --test-dir <build> -C Debug -R '^(entity.client_mob_nbt|entity.client_mob_nbt_wolf_owner|entity.player_nbt_errors)$' --output-on-failure
```

The unchanged original recipe ran 62 outputs per ordinary/JDI VM on Windows
and Linux, with 3,086 events and 74 observed Code pins per host. The optional
original CTest defaults off and requires a full JDK 17 and the verified client
JAR. [Comparison instructions](../tests/reference/entity/mob_nbt/comparison-README.md)
record 61 shared cases, the single original-only mutable-Compound control,
explicit input-Z/constructor-entropy differences and separately qualified
corruption checks. Current native/comparison metadata identify the actual
executables and retained captures. These headless controls provide no visible
Save-and-quit or complete original World caller qualification. The
[ordinary client save route](client/world-saving.md) records that separate
static-source and UI scope.

## Source Chunk output and World reload

`storage.source_region_output` runs four fresh-process profiles over real
region files: allocation/rewrite/growth/reuse, shared ownership, consumed-close
cleanup failure and constructor limits. Six normal writes and six common
abandon/cache-flush snapshots match unchanged original observations on each
host. Windows MSVC and sanitized Linux have separate native reports and real
clock intervals. The [region contract](world/region-output.md),
[capture](../tests/reference/world/source_region_output/README.md) and
[comparator](../tests/reference/world/source_region_output/comparison-README.md)
describe the exact scope. Original caught return after diagnostic441 remains
outside native completion credit.

`world.source_saving` uses the actual source World constructor, Store-owned
Chunks, Registry and Entity owners. Empty and Item/Chest Worlds perform two
full saves. Independent decoding checks every Block byte, fresh typed records,
metadata before late region growth and the second persisted Info size. Actual
native retirement, a shared-cache flush and a newly constructed source World
exercise reload from the same files. Session mismatch, opaque records, a late
Item null Stack and null Chunk.m/l projections check retained unclosed streams
and unchanged region bytes. Projection controls restore the same owners before
cleanup; they do not alter native ownership ledgers.

Build `mc_test_source_region_output` and `mc_test_source_world_saving`, then run:

```text
ctest --test-dir <build> -C Debug -R '^(storage.source_region_output|world.source_saving)$' --output-on-failure
```

These authored native Worlds do not establish an ordinary UI save session,
natural generated-world restart or original whole-World equality. Null canonical
Entity occurrences and embedded slice pointers are rejected by native admission;
their source diagnostic branches have static review without runtime credit.
Linux qualification enables ASan leak detection and UBSan halt-on-error.

The final focused run builds twenty targets per host, including the ordinary
client. Windows MSVC Debug and Linux Clang18 each pass seven World profiles
with 581 native checks, all four region profiles and seventeen existing
regressions. The region fixture reports 10,587 Windows and 10,435 Linux checks;
their constructor byte budgets reflect each host's actual native owner sizes.
All selected code/helper inputs and twenty products per host are hashed around
qualification. The Windows fixture uses explicit CRT read/write sharing when
copying a region that remains open. This test-only access does not change the
production RandomAccessFile provider.

## Source metadata output

Windows MSVC Debug and Linux Clang18 ASan/UBSan each build eighteen selected
targets, including the ordinary client. `storage.source_metadata_output` passes
23 fresh-process profiles and 1,294 checks per host. The profiles exercise fresh
and existing files, exact preceding-current backups, ignored rename/delete
refusals, actual FOS open failure, native literal/codec/UTF/output ceilings,
retained child owners, reentry and passive terminal admission. Consumed native
close failures retain an allocation-free retry without another close.

Four profiles add an authored selected Player array, a partial three-byte
constructor header, a large-array write failure followed by source finally30,
and a failing finally close that replaces the write cause. Normal close22
remains separate. Independent readback checks all supported metadata fields,
modified UTF16 and real clock intervals. Fault streams preserve their actual
partial bytes and trailer state without receiving completed-NBT or valid-gzip
credit. Prepared Player payloads do not establish a live LocalPlayer/List call.

`storage.compressed_output` separately passes 141 checks across ten real-file
scenarios on each host. Its two successful decompressed payloads, 40,240 and
65,548 bytes, equal the independently executed pinned JDK primitive output.
Link maps prove that the fault controls use the canonical native byte-output
body once. They do not replace the production FOS with a callback transport.

Sixteen existing storage, source constructor/read, SavedData, Player NBT,
World-save and terminal-inventory regressions pass per host. The final
supplement changes only the new fixture: all seventeen inherited executables,
including the client, remain byte-identical, retaining those execution results.
All eighteen final products remain unchanged during qualification. Its 3,205
recorded code, helper, Java and metadata inputs remain unchanged through the
build/test phase. Later documentation and evidence annotations add no execution
credit. That metadata checkpoint checks 1,802 C/header/fragment files and
8,698 source-binding entries. Linux leak detection and UBSan
halt-on-error are enabled throughout.

The registered original metadata test passes seven prepared scenarios in
independent ordinary and read-only JDI VMs on each host: fourteen original
calls, 504 events and 22 exact observed Code pins per host. The installed
profiles are Windows Temurin17.0.17+10 and Linux OpenJDK17.0.20.1. Seven
matching-host native/original comparisons pass exact supported typed values,
file-result projections, sentinels and intra-process backup preservation.
LastPlayed remains independently interval-checked rather than forced equal.
Native result flags are listed in reviewed source order; the original call
order is independently observed. No native File event trace is invented.

The separate authored original stream-fault test passes eighteen calls,
205 events and eleven observed Code pins per host. It qualifies constructor,
serialization/finally and normal-close exception ordering on that prepared
OutputStream. These are separate from original operating-system FOS failures
and from the native actual-I/O-first controls. The original caught open failure
returns150; native execution still stops at the real `fm.a:147` diagnostic
dependency. Complete JDK/NBT caller stacks, Java heap/OOM timing, HashMap byte
order, compression-library identity, full World/Chunk saving and reload remain
unqualified.

Build `mc_test_compressed_output` and `mc_test_source_metadata_output`, then run
`ctest --test-dir build -C Debug --output-on-failure -R '^storage\.(compressed_output|source_metadata_output)$'`.
Original tests require supplied verified JARs and
`MC_ENABLE_SOURCE_METADATA_OUTPUT_REFERENCE_TESTS=ON`; select actual JDK17
`Java_JAVA_EXECUTABLE` and `Java_JAVAC_EXECUTABLE` paths. Run the two
`reference.source_metadata_output` CTests. The
[original recipe](../tests/reference/world/source_metadata_output/README.md),
[comparison recipe](../tests/reference/world/source_metadata_output/comparison-README.md)
and [handler contract](world/save-handler.md#metadata-output) record the scopes
and retained source/tool/capture hashes. Public CI keeps original tests off.

## Visible Windows Tiny save/title

The current Windows selection passes all seven CTests in 106.43 seconds:
six Frame/Canvas tests and the 95.08-second visible Save and quit test. The
latter completes both normal Tiny leave and the session-mismatch failure
control. The [hash-only qualification record](../tests/reference/client/save_title/native-qualification.json)
retains actual product, source/helper, capture, execution and independent
verification hashes. Earlier failing attempts keep their original results.

Both modes use actual GameSettings input `viewDistance:3` and a valid
pre-bootstrap unsent openInventory statistic loaded by the real statistics
reader. SDK Escape, genuine ID4 recovery when needed, and a separate Pause ID1
drive the source leave. No active/paused flag or runtime statistics Map is
repaired. Tiny with that saved-player statistic does not qualify fresh-player
notices or default-Far playability.

The final normal capture enters on frame 1 with 88 eligible Chunks at time 18.
Live Info grows from 3,207,168 to 3,506,176 after metadata; stored SizeOnDisk
therefore retains 3,207,168. Independent decoding checks 377 Chunks and separates
48 earlier Pause writes from the 88 explicit-leave changes. All App clears,
fresh FU, retained renderer/effects references and 864 fixture checks pass.
The strict source-list rule remains Byte1 for written empty lists, Compound10
for nonempty lists, and the original type for untouched authored records.
The earlier 54-file retained recheck and fresh normal run remain separate
observations; their 56 and 62 changed Chunks are not forced equal to this run.
The old Compound-only decoder failure is retained.

The session capture enters on frame 0 with nine eligible Chunks at time 18 and
unchanged Info size 3,506,176. It reaches `fm.b:42`, the native `us` allocation
dependency, then stops at leave64: only `i` is cleared; `f` and `h` remain, no FU
is created, the original successful load remains retained and replay is BUSY.
No thrown `us`, source finally-close or successful title return is claimed.
Its exact-entry metadata/region bytes remain unchanged; 121 prior Pause writes
are separate. External-effects BUSY, retry and terminal retirement pass. Only
after Windows closes the retained handle does the fixture restore and read back
the exact original eight-byte token. All 1,264 fixture checks pass.

The actual source-World terminal-input regression first fails against the old
runtime on both hosts, then passes all eight default profiles on Windows and
sanitized Linux. Additional real FileInputStream and Handler holds cause BUSY;
actual release permits admission. Passive state, metadata, regions and the
original token remain preserved. Admission is limited to the
[known inactive mismatch input](world/save-handler.md#retained-session-mismatch-and-terminal-retirement).
The seventeen original Code pins remain static evidence; these native UI and
ownership checks supply no complete original caller comparison. Linux visible
save/title, ordinary reselection and extended play remain separate.

The final isolated Linux Canvas invocation passes six tests in 10.602 seconds
with private Xvfb/Openbox, llvmpipe LLVM 20.1.2 / Mesa 25.2.8, a 4.5 core context,
ASan leak detection and UBSan halt-on-error. Source, products and assets match
across the run; all ten recorded cleanup entries pass and its authority is
removed. This is Canvas qualification, not a Linux visible save/title run.

An independent read-only audit of the earlier 9.82-second isolated run verifies
3,263 source inputs, six products, 413 assets, ten tools and three CTest-registration
hashes. It records 64 real focus cycles and 128 WM transitions. Native capabilities
report seven and warp capability one; native warp is actually exercised. Later
drift from that earlier capture is confined to the World-save fixture and its
executable; the Canvas products remain unchanged. Openbox identity comes from
its launch record and native process identity; `_NET_WM_PID` is absent. Its ten
cleanup entries pass and a later read-only check finds no active members in all
eleven recorded command sessions. That cleanup covers the recorded PIDs and
sessions. WSLg warp/native-auxiliary-focus failures remain unresolved. The
[Frame/Canvas recipe](client/frame-canvas.md#scope-and-limits) requires an
already-running private Xvfb server and Openbox with explicit X11, software-GL,
leak-detection and UBSan environments.

The seven affected Entity tests also pass on both hosts: `entity.nbt`,
`entity.classes`, `entity.factory`, `entity.player_nbt_errors`,
`entity.nbt_observation`, `entity.client_mob_nbt` and
`entity.client_mob_nbt_wolf_owner`. The obsolete client unsupported-family
expectation was updated without changing server failures or original fixtures.
These results keep their own headless scope. The final E cohort passes all
33 distinct selected headless CTests on both hosts, with no failures or skips:
13.08 seconds on Windows and 47.80 seconds on sanitized Linux. Both hosts build
34 selected targets in 33.01 and 21.49 seconds, respectively. All 3,264 recorded
inputs match before and after each build/test phase. The hash-only native record
pins these E receipts separately from the Windows UI and isolated Linux Canvas
runs. These selected regressions do not establish fresh-client, default-Far or
complete original caller qualification.

## Native Frame and Canvas

Twenty-two selected targets, including the normal client, build on Windows
MSVC Debug; Linux Clang18 ASan/UBSan builds 21. Each build/test cohort tracks
unchanged hashes for its 2,563 program, helper and build inputs. The Windows-only
successor and Linux product audit are distinguished below. Formatting checks
1,795 C/header/fragment files.

The latest Windows selection passes 27 of 29 CTests in 153.31 seconds. All five
new host checks pass: the asset-independent Frame/Canvas owner and four
imported-resource hidden/visible/fault profiles. Constructor, NULL MouseHelper,
SDK transport/window, controller, GL setup, menu, World-frame, camera, lighting
and the six Mob/overlay/fire rendering selections also pass.

The two loaded-World return tests fail. In a separate failure-only diagnostic,
Chrome owns the foreground after a 17.161-second frame; Win32 and SDL both
report that the test window lacks focus. The prepared NULL-Canvas graph then
fails at `Minecraft.i:16` through its real Component width read. The initiating
foreground action is not established. The diagnostic was removed afterward;
no fake focus result, changed Timer/Player input or weaker assertion replaces
these failures. The later child-only SDL focus correction keeps the existing
top-level path and still retains those two failures. A reliable loaded-World
return or extended-play result is not claimed for this cohort.

Linux passes all 22 selected CTests in 224.86 seconds and all four separate
standalone profiles. The complete phase, including the final input audit, takes
255.16 seconds. The actual X11 cursor capability is seven; both physical warps
and both native floating-point failure prefixes execute. No sanitizer finding
remains in these passing runs. After the Windows-only focus correction, a fresh
Linux build performs no compilation and retains all 21 recorded ELF hashes.
That product audit supplies no extra test execution credit.

The native tests check actual parentage, a distinct desktop/effective Mode,
pre-context Graphics, parent-relative origin after resize, physical cursor
coordinates, focus loss/recovery, native close and checked retirement. Retained
event tests cover successful delivery before another callback fails, retry,
port replacement and callback reentrancy. Earlier failed graphics, extent,
cursor and allocation-leak runs remain separate from the passing cohort.
See [Frame and Canvas hosting](client/frame-canvas.md) for reproduction and
remaining source, device and persistence limits. No whole original/native
Frame, launcher, pixel or gameplay comparison is established here.

## Burning billboard qualification

The current Windows source passes nineteen affected CTests, including the
registered loaded-Zombie continuation. The first seventeen take 127.09 seconds;
GL setup and loaded-Zombie take another 25.94 seconds. Linux Clang18 with
ASan/UBSan passes fifteen affected CTests in 240.40 seconds. These selections
cover the fire and overlay bodies, the four earlier Mob draw families, camera,
lighting, SDK window and World-frame paths. Windows also exercises menu and
World selection. They are focused regressions, not a full-suite result.

Seven post-draw profiles and eight fresh-process controls pass 3,085 native
checks on Windows MSVC Debug and Linux Clang18 ASan/UBSan. The matching Mesa
comparison pairs 145,690 typed checks, 4,761 identity relations, fourteen entry
operands, seventy slot/invocation results, thirteen actual shadow/fire batches
and 2,784 raw words. Ten copied-observation corruptions and four original
manifest corruptions are rejected. Matrices retain the existing four-ULP
bound; words, colors, inputs and enums remain exact.

The actual original ordinary, read-only JDI and independent unobserved runs
return all seven body calls without GL errors. The native comparison reads
those immutable observations and does not rerun the original JVM. The original
archive/class/Code, authored inputs, observer ELF and tool/output fingerprints
remain pinned separately from native compilation and execution.

A separate matching-device Windows observation equals all fourteen native
before/after RGBA files, without tolerance or discarded channels. It retains
the actual SDK4.6/core3.3 context distinction and the frozen helper's late
Linux-only metadata-export exception after all seven calls and fourteen
readbacks. Its wrapper finishes class-origin metadata; no whole-main return
or Windows live-batch matrix comparison is claimed.

Linux matches all seven baseline images. Its drawn images retain
84/4/37/19/64/18/7 differing pixels. These remain unresolved; the passing
typed comparison does not qualify Linux draw-image parity. The native fixture
now preserves incoming lighting through the authored background before
disabling it, matching the source helper's preparation order.

The earlier strict matrix failure remains retained. Correcting the float
radian boundary makes the same comparison pass without widening its bound.
A separate real-device SDK probe verifies the shared baseline cosine word;
other NVIDIA angles/compositions retain driver differences. The
[fire guide](client/burning-billboards.md) records body and gameplay limits.

## LivingEntity overlay qualification

Windows MSVC Debug and Linux Clang18 ASan/UBSan each pass seven authored
overlay profiles and three native controls: 1,226 C checks, 209,478 selected
original typed checks, 5,769 identity relations, eight model receivers and 48
model-argument words. Seven comparator, four original-manifest and four actual
build-record corruptions are rejected per host. Both actual build/output
records precede the qualified executions; source/helper inputs remain unchanged.
The original ordinary and read-only JDI captures remain immutable and are not
rerun by the native comparison.

Seven affected graphical CTests pass on each host without failures or skips:
the overlay, four existing Mob-drawing tests, SDK window and GL setup. CTest
takes 25.00 seconds on Windows and 132.35 seconds on Linux. Two additional
Windows menu/World-frame regressions pass in 5.02 seconds. These are focused
results for that checkpoint; the older 134/126 and 135-test cohorts below retain
their historical scopes.

The native SDK now requests the original default framebuffer format. A
separate exact RGBA audit matches all seven baseline images per host. Windows
matches five drawn images; each Spider draw differs at one pixel. Linux
matches the Slime draw; the other six draws differ at 51/5/14/14/14/51 pixels.
No channels or mismatches are omitted. Original/native draw-image parity
remains unqualified on both hosts.

At that checkpoint the registered loaded-Zombie regression fails in 23.78 seconds at the
missing fire billboard child after progressing past the overlay. A prior
33.65-second development run passed before the framebuffer correction; that
success does not turn the final failure into a pass. Earlier focus-release
and missing-overlay failures remain retained. No full current-source suite
or reliable extended loaded-world run is claimed for that checkpoint. The
subsequent fire implementation returns in the registered profile; the earlier
failure remains a separate result.

The [overlay guide](client/living-overlays.md) and
[reference packet](../tests/reference/client/living_overlay/README.md) describe
the exact call, stream, device and image limits.

<a id="focused-mob-drawing-qualification-unpublished"></a>

## Default Mob drawing and Wolf interest qualification

All 102 selected targets build on Windows MSVC Debug and Linux Clang18
ASan/UBSan. All 134 Windows and 126 Linux tests pass. The same 2,665 C, helper,
build and reference inputs remain unchanged across both build and test phases.
All 32 fresh original-comparison wrappers pass, sixteen per host. The
independent current-input audit verifies 6,413 resolved paths, merging Windows
separators and `/mnt/c` aliases of the same file. Formatting passes for 1,774
files, and the six binding tables pass with historical metadata intact.

A separate publication check reconfigured and rebuilt after the CMake
CRLF-to-LF conversion. All 204 selected executables, 102 per host, remain
byte-identical, with 1,792 runtime C/header/fragment/shader files unchanged.
The original build, test and comparison receipts remain immutable.

| Host | Build seconds | Tests | CTest seconds | Phase including hash audit |
| --- | ---: | ---: | ---: | ---: |
| Windows | 148.94 | 134 | 527.40 | 527.805 seconds |
| Linux | 40.03 | 126 | 577.96 | 634.673 seconds |

The [fourteen-call renderer pair](client/mob-drawing.md#wolf-zombie-and-skeleton-with-its-bow)
retains 35,040 native checks and 357,680 selected typed comparisons on Linux;
Windows retains 35,063 and 357,763. Both check 3,719 identities, 29,624 expanded
records, 310 direct queries, 25 lists and 150 faces. Five genuine Skeleton
draws contribute 30 external Bow boundaries and 15,840 raw backing words.
Actual WE/O, V/EJ/LC, PS.b/c and the FR.a Stack/RA path use their genuine owners.
Raw constructors, displaced LC allocations, complete actor fields, native live
GL order, full GPU submission and original/native pixels remain unpaired.
Only prepared matrices retain the recorded four-ULP/signed-zero allowance.

The [Wolf interest pair](../tests/reference/entity/wolf_interest/README.md)
passes freshly on both hosts: nine cases and three native failure controls,
531 C checks, 122 selected values and 153 alias relations checked within
their respective profiles. Five bare-mode comparator controls, ten Original
comparator controls, three manifest controls, six build controls and two
recorded-pin drift controls are rejected for their intended reasons.

Original uses genuine DC/IX owners and runs actual LS.o with declared
LS.V=true. Native enters only GI.o4..186; the selected pair is GI51..126.
Source superclass work and full GI return remain separate observations.
Native range return186 earns no superclass, full-method or tick credit.
Dynamic Item/GM classes, complete temporal/cross-case identities and Native
before51 state are not paired. The compiled-input companion binds the actual
post-build/pre-paired-execution output; it makes no before-first-Native claim.
The Source food-method receiver pairs the second Item-array read;
first-element equality is a separate native alias control. Raw constructor
entropy remains independent.

The corrected [Monster attack pair](../tests/reference/entity/monster_attack/README.md)
passes on both hosts with a genuine Pig target: 605 native checks and 360
selected comparisons over twelve cases. Seven return, three reach actual
Source NPE gates and two retain unreturned hurt61 prefixes. The latter earn
no damage completion, enclosing-tick or loaded-Zombie return credit. The
authored packet preserves the historical receipt and exact later
archived-CRLF-to-LF source-file provenance, without general normalization.

The Windows loaded Wolf development run passes 5,333 checks and four returned
World/HUD frames; the fresh registered test passes in 27.43 seconds. Both
retain first compilation/reuse, real tick 1328, World 1013, N 569, HUD 2101 and
checked cleanup. Timer, placement and random inputs remain unchanged. The
original Zombie/Skeleton II97 failures and the later Zombie periodic-fire
SN.U501 failure remain preserved; no loaded Zombie return is claimed.

Real P -> A -> P alias, external-hold and active-IY-lease partial-refusal/retry
controls pass on both hosts. Fresh pinned-codec configure/build and init/clear
controls also pass. The separate warm control retains all ten adapted files'
bytes and mtimes without recompiling the five codec sources. These native
ownership/build controls do not add game-parity credit.

The first 101-target cohort remains failed evidence: all 125 Linux tests
passed, while Windows passed 132 of 133 and stopped only at actual Wolf
interest GI51, not its renderer. Its thirty passing original wrappers and
6,308-path audit precede the fix. The new qualification does not rewrite that
cohort. The 2dab hosted 1,635-test and c88e648 broad records remain historical;
no new hosted result is claimed. Live combat/hurt, Skeleton Arrow work,
Mob NBT/save/reload, Source Region writes and other gameplay remain unfinished.
Additional NULL-World/fire work is outside this qualification.

<a id="creature-drawing-pb-particles-and-creeper-components"></a>

## Earlier creature drawing, PB particles and Creeper components

All 98 selected targets build on Windows MSVC Debug and Linux Clang18
ASan/UBSan. The registered selection passes all 129 Windows and 122 Linux tests,
with no failures, skips or sanitizer findings. CTest takes 457.67/460.55 seconds;
complete phases with following input audits take 458.08/501.85 seconds. All
2,610 C/helper/build/reference inputs remain unchanged across both builds and
tests. Formatting checks 1,757 C/header/fragment files. The six current binding
tables verify 8,353 entries across 3,550 files, preserving historical metadata.
Thirteen original-comparison suites pass freshly on each host; the independent
final audit verifies all 26 wrappers and 4,614 resolved current paths. Windows
separator variants and `/mnt/c` aliases share one resolved-file entry.

The full local selection above was recorded at `c88e648`. A subsequent
test-only GCC repair makes the existing cosine-count assertion's `&&` grouping
explicit within `||`, preserving C precedence and every expected count. GCC13
with the actual target flags rejects the original and accepts the correction.
Rebuilt Windows and Clang18 creature comparisons each retain 3,722 native checks,
366,155 selected original checks and twelve rejected comparator corruptions.
Production and build configuration are unchanged; hosted results keep their
separate commit scope in [published checkpoint](https://github.com/frankischilling/minecraft-c/pull/52).

`client.creature_draw` uses genuine Spider, Slime, Squid and Creeper owners.
Windows and Linux each pass 3,722 native checks and 366,155 selected original
graph/state comparisons over thirteen draws, including 341 queries, 42 lists,
252 model faces and twelve rejected comparator corruptions. Five fresh WN
component controls preserve actual partial model state through cleanup; these
are Code-qualified native controls rather than additional original Throwables.
The [drawing contract](client/mob-drawing.md#spider-slime-squid-and-creeper)
separates ordinary/JDI evidence from the matching-device NVIDIA supplement.

`entity.item_particle` runs five fresh processes with real PB/XW, App, World,
Registry, N and DN owners. Each host passes 1,863 native checks and 67,444
selected original checks over seventeen operations: thirteen returns and four
actual null failures at PB17/PB42/SN394/SN118. The comparison checks 180 identity
pairs, 45 stream-progress relations, complete 48/48/384-word NW batches and
1,024-word backing prefixes. Four corrupt manifests and eight comparator
corruptions must fail for their intended reason. Eleven actual native
constructor receipts have 77 independent scalar checks; twenty original
constructor intervals retain separate proofs. Raw default entropy is never
transported into execution.

```sh
python tests/tools/entity/test_item_particle.py --executable /path/to/mc_test_item_particle \
  --work-dir /path/to/fresh-results \
  --observations /path/to/original/observations.json \
  --original-audit /path/to/post-capture-current-output-audit.json
```

The original input/helper audit checks 28 inputs and four compiled helpers.
The explicit companion records a separate post-capture inventory of 234 current
outputs; it is not a capture-start output manifest. Both are checked before and
after execution. Saved failure reports distinguish rejected provenance from
started native execution. Actual private-input drift, changed/missing copied
audit data and undeclared stdout are rejected by separate process controls.
[Particle ownership](client/particles.md) and [drawing](client/particle-rendering.md)
state the independent landing-position, constructor, JDK-layout, current-color,
texture and pixel limits.

`entity.creeper_attack` exercises the real protected components through the
production admission and checked-cleanup runner. Both hosts pass 615 native
checks and 864 selected original comparisons: nine returns, the actual
null-World PC4 and two explosion-entry prefixes. Its optional comparison uses
`--observations` and `--original-audit` with its separate revalidated companion.
Seven manifest corruptions, six stdout corruptions and actual exit/drift controls
pass. Full original explosion after-states remain separate; native FD/QX
completion is unfinished.

The Windows `client.world_selection_creatures` mode runs four independent loaded
App/World scopes with actual constructors and ordinary Entity publication. Each
returns four frames: real delay, exact undrawn traversal, first draw and reuse,
then checked cleanup. The existing-player inventory statistic is a declared
precondition. These native integration checks do not establish fresh-player
tutorial completion, serialized Mob loading, original/native pixels, whole-frame
equality or a playable client.

## Integration qualification

At `a303b86`, all 92 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 119 Windows tests pass in 227.09 seconds and all 114 Linux tests in
321.27 seconds, without failures, skips or sanitizer findings. The same 2,543
C, helper, build and reference inputs remain unchanged through both builds and tests.
All nine original-comparison suites pass on each host. Formatting checks 1,742
files; six source-binding tables preserve their historical metadata. These scoped
results do not establish playability or whole-frame original/native equality.

The subsequent clamp-registration test repair changes no production code.
It replaces an obsolete GL_CLAMP failure expectation with actual successful
upload, logical/physical sampler, image ownership and cleanup checks. The
other five failure cases and four original trace rows remain unchanged.
The direct test and both Python controller modes reproduce the old failure,
then pass on Windows and Linux with unchanged inputs. Hosted qualification
is checked again for the repaired commit; the failed parent run is preserved.


## Sheep rendering and legacy clamp sampling

`client.mob_draw` constructs actual RAW App/static inputs, Settings, GAME
World, Sheep/Cow, Engine and TH owners. Three finite calls prove primary/fur
compilation, reuse and separate true-fancy BW shadow work. Each native host
passes 666 checks; paired runs compare 70,341 typed graph/state values, 6,960
expanded objects, 147 direct queries, twelve lists and six comparator negatives.
The [drawing contract](client/mob-drawing.md) separates full Linux ordinary/JDI
evidence, the NVIDIA ordinary GL supplement, native raster checks and limits.

```sh
python tests/tools/client/test_mob_draw.py --executable /path/to/mc_test_mob_draw \
  --work-dir /path/to/fresh-results \
  --observations /path/to/audited-original-capture/observations.json
```

The optional original capture must pass its current input/helper audit.
Windows NVIDIA comparison additionally supplies `--device-observations` with
an audited matching-device ordinary capture. Without it, the strict comparison
to Mesa retains its real current-normal mismatch. Bare CTest runs use authored
inputs and independent native controls; they earn no implicit original credit.

`client.legacy_clamp` passes 46,802 native checks per host, with 3,872 exact
matching-device SDK samples, five dynamic list replays and three negative
controls. The finite loaded repeat requires two copied Sheep draw receipts,
full World/HUD returns, stable list identities, real simulation and cleanup.
An exact delay or undrawn traversal consumes only its bounded frame budget.
Source vertices and NW-expanded triangle vertices are counted separately.

The selected regression command builds 92 targets and includes both new tests
alongside the existing client, Path, Mob, World and ownership suites. Fresh
original wrappers run nine suites per host. Formatting and current source
bindings are checked after the final source freeze; historical capture inputs
and nested provenance remain unchanged.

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
ownership and limits are in [client pathfinding](world/pathfinding.md) and
[Mob active ticks](entity/mob-active-tick.md). These scoped results do not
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

The [Mob tick contract](entity/mob-active-tick.md) separates full results,
genuine source failures, callback failures, missing-child prefixes and native
policy controls. Source and native references retain actual classes, logical
roles, aliases and identity continuity across each call; address values are
not equated between processes. The lifetime controls include Piston-only target
cycles and 16,384-node raw chains through generic release and aliased replacement.
Exceptional pending-ray retirement failure/retry and cold Registry initializer
classification remain unqualified. No whole-client or gameplay claim follows.

## Preceding client random display checkpoint

All 78 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 93 Windows tests pass in 150.97 seconds and all 89 Linux tests in
209.98 seconds, without failures, skips or sanitizer findings. The same 2,441
C, helper, build and reference inputs remain unchanged through all four phases.
Formatting checks 1,685 files; source bindings cover 7,909 entries and 3,381 files.

Windows MSVC Debug and Linux Clang18 ASan/UBSan each pass 72,124 checks.
All 99 direct Block state rows, twelve World state rows and 2,162 ordered
sound/particle events match the unchanged original exactly. Positions and
velocities compare complete binary64 words; volume and pitch compare binary32.
Three additional native sampler controls and unused-null argument controls
check ownership, true failure prefixes and the independent local Random.

The original package verifies 24 live method bodies, 172 class identities,
171 initialized classes in each VM and byte-identical ordinary/debugger
records. Its input and compiled-helper fingerprints remain unchanged.
See [random display updates](world/random-display.md) and the
[capture procedure](../tests/reference/world/random_display/README.md) for
source inputs, entropy rules and explicit limits.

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
and 28,880 samples before the display-call dependency at `Minecraft.k:1311`.
That call now returns after all 1,000 samples. Further Block simulation bodies,
Mob ticking/storage/drawing, concrete display particles and gameplay remain
unfinished.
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

The constructor reference now runs 33 actual calls per ordinary/read-only JDI VM,
covering all eleven default kinds with local, remote and null Worlds. The current
capture checks 25 live method bodies, 561 checkpoints and the actual 190-class
initialization closure. Captured private entropy and Math formula checks remain
separate from independent native constructor execution. The original spawn
predicate package and its native comparison are described in
[Mob spawning](entity/mob-spawning.md).

The World scheduler retains eleven preceding original prefix observations.
Additional authored native controls exercise returning rejected attempts, actual
publication, the per-Chunk group counter, cumulative totals, Sheep color and
Skeleton publication before the missing Spider jockey mount. Real stored terrain
supplies the World methods; no successful query callback is substituted.

Focused loaded-window controls require the completed default predicates before
random Chunk work or the genuine jockey mount. Native terminal controls retain
nonempty active coordinates and reject malformed count/hash/duplicate/foreign
Set inputs without mutating the input graph.

## Preceding hostile-constructor checkpoint

The following results describe published source `71aedbd`, before the passive
constructors and spawn predicates were added. All four hosted jobs pass there.

## Hostile Mob constructors and the spawn continuation

All 67 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan. All 76
Windows tests pass in 89.99 seconds and all 72 Linux tests in 118.22 seconds, without
failures, skips or sanitizer findings. All 2,365 source, helper, build and reference
inputs remain unchanged through both builds and tests; formatting checks 1,658 files.

Each host passes 578 dedicated constructor/ownership checks. The original comparison
matches 3,552 independent field values and 81 separately labelled scalar replay checks.
Actual native constructor entropy is qualified separately from independent JVM entropy.
The unchanged-original package executes 15 constructors per ordinary/JDI VM, verifies
258 checkpoints and 13 live method bodies, and pins the 182-class prepared registry
closure. Final JDI observations cover Slime sizes 1, 2 and 4; fresh native
declared-clock controls cover all three sizes independently.

Fresh focused Windows profiles continue from the returning frame into the actual
Mob spawn prefix. The five admitted hostile classes complete construction, yaw and
pose before eligibility at `cq.a:820`; other constructors remain at `cq.a:773`.

The native World fixture separately exercises all five constructors, the eleventh World
Random call for yaw, exact pose/bounds, no publication or lease changes, and an
externally retained candidate surviving scheduler retirement. The eleven preceding
original scheduler observations remain unchanged. Portable constructor tests use
authored inputs. Local original comparison additionally supplies the private capture
through `--observations`; it never rebinds a profile after World setup.

Cold and previously failed Item initialization, retained RAW Skeleton Stacks, immutable
failure causes, all-five early allocation/Math failures and early Creeper/Slime watcher
failures have separate native controls. These results do not close spawning, arbitrary
initialization, complete Mob behavior, rendering or gameplay.

The hosted GCC build exposed a C17 test declaration issue: converting the mutable
two-dimensional input array to a const-qualified array pointer requires later C
qualification rules. The helper declaration now matches its caller. Strict GCC13
syntax checks pass with the existing warning flags; the runtime and assertions
are unchanged. Both complete native cohorts above were refreshed after the fix.

A refreshed Windows run also exposed an external-focus precondition in the visible
repeated profile. A real forced hide reproduced the documented null-Canvas
`vy.b:4` failure through `Minecraft.i:16`; SDL and SDK both reported inactive, and
the Component was already null. The focused fixture now hides/shows its own window,
waits for actual SDL/SDK focus, and verifies Component and source-grab preservation
before ordinary source continuation. Three isolated repeats pass. It rechecks
physical focus before subsequent frames. Source `N`, PX timing and Canvas fields
are never assigned by this control. General Canvas integration and ordinary
focus-loss ungrab remain unfinished; initial hidden-window saving retains its
separate `oz.a:22` frontier.

## GuiIngame and a returning loaded frame

All 55 selected production/test targets build on Windows MSVC Debug and Linux
Clang18 ASan/UBSan. All 64 Windows tests pass in 84.40 seconds and all 60 Linux
tests in 124.25 seconds, without failures, skips or sanitizer findings. All
2,349 C/helper/build inputs remain unchanged through both builds and tests;
formatting checks 1,652 files. These are finite selected cohorts, separate
from hosted whole-suite validation.

The [HUD contract](client/gui-ingame.md) runs the actual UQ entry, PX overlay
projection, SN brightness paths, vignette, UB/NW widgets, health/Random effects,
lighting, nine empty slots and empty chat. The
[unchanged-original fixture](../tests/reference/client/gui_ingame_draw/README.md)
records 26 complete calls, including two successful in-height light queries.
Source modes, stack depths, matrices, Random and final NW payloads are compared
with the actual native owners. Native pixel controls use authored textures;
the reference authored-pixel receipts remain separately preserved observations.

All 26 state/Random rows and all 26 final payload hashes match exactly, and all
matrix words are bit-exact. Two additional light receipts match the real
in-height bounds query, brightness and sky subtraction. Native controls pass
1,742 assertions on Windows and 1,743 on Linux; the assertion count includes
bounded teardown retries. Both native images contain 3,521 green hotbar pixels,
270 red heart pixels and 60 white crosshair pixels, and share the same PNG hash.
The two nonblack blend controls return exact RGB (38,51,38) and (204,153,102).
Their complete raw RGBA readbacks stay unchanged; the specified comparisons
cover RGB only. Other expected controls include null/pending receivers, foreign
lookups, mutation refusal and reached source-effect preservation.

The Windows loaded selection now has one visible focused profile that requires
a returning World draw and complete HUD/frame. Hidden profiles require the
actual pause-screen save frontier after HUD return. A separate fresh visible
profile continues until the unpaused Mob constructor dependency and checks
completed drawing retirement, stale-HUD view clearing and normal coordinator
shutdown. All copied-save and imported-resource preservation checks remain.
The 72 original input histories still run in the existing loaded profiles.

Nonempty hotbar items, populated-armor qualification, active overlays, sleep
fading, debug/record/chat text, original pixels and complete gameplay remain
unfinished or unverified. No matching shape or native authored screenshot is
used as proof of original pixel or whole-frame equality.

## First-person hand and World-frame return

The [hand contract](client/first-person-hand.md) covers the actual PX hand pass,
empty-slot RA body, DS/FH pose, lazy PS/TZ geometry and ordinary dry overlays.
All 53 selected production/test targets build on MSVC Debug and Clang18
ASan/UBSan. All 62 Windows tests pass in 79.72 seconds and all 58 Linux tests in
120.12 seconds, without failures, skips or sanitizer findings. All 2,341
C/helper/build inputs remain unchanged through builds and tests; formatting
checks 1,647 files. Both hosts pass the
[native control](../tests/tools/client/test_first_person_hand.py). Two fresh
App/GAME World/Player processes preserve the original lazy-list setup.

The [paired fixtures](../tests/reference/client/first_person_hand/README.md)
compare 64 outer return/null-receiver outcomes, matrix modes and stack depths
exactly. Their 32 matrix components use a predeclared 2e-6 absolute tolerance;
maximum on both hosts is 1.7881393432617188e-7. Four complete RA state rows,
two arm compile/reuse rows, 16 exact flag-pose rows and all six selected face
payload hashes match. Reserved word7 is excluded; duplicate normal words are
preserved. The native list inspector compares the final pool cursor, while
intermediate per-face cursors remain reference-only observations.

Each host passes 1,741 hand/arm checks and renders 146 authored-skin pixels.
Native controls also check pending RA exclusion, foreign
texture lookup preservation and explicit fire/inside-block/water frontiers.
Their null OpenAL playback device has no capture backend; the expected warning
is recorded exactly and other diagnostics fail. No audio, ready downloaded-image
upload, original pixel or whole-frame equality is established.

The loaded Windows suite now requires a returning World draw at1013, completed
arm and overlays, and the enclosing delay/HUD frontier at `px.b(F)V:383`. It
preserves saves/resources and all 72 input histories. Its capture still precedes
HUD composition. Full Entity drawing, repeated frames and gameplay remain
unfinished.

## Cloud drawing and post-cloud continuation

The [cloud contract](client/clouds.md) implements both source cloud bodies and
their actual Dimension height children. All 48 selected production/test targets
build on Windows MSVC Debug and Linux Clang18 ASan/UBSan. All 57 Windows tests
pass in 75.89 seconds and all 53 Linux tests in 96.70 seconds, without failures,
skips or sanitizer findings. All 2,327 C/helper/build inputs remain unchanged
through both builds and tests. Formatting checks 1,638 C/header/fragment files.

The [paired fixture](../tests/reference/client/clouds/README.md) compares 72
post-call states and 72 final NW batch hashes exactly on both hosts. Windows
passes 2,518 native checks; Linux passes 2,529. The observer performs current-color
queries in original order, including Mesa's staged-attribute commit. Its real
OpenAL Soft null playback device has no capture backend. The fixture records
the exact expected warning and rejects other diagnostics; it makes no audio claim.

The loaded Windows suite retains all 72 input histories and save/resource bytes.
Its actual clouds return before fog975, depth clear990 and the missing hand997
child. The inspected capture shows terrain, Sky and clouds without HUD. Original
observations cover the final NW batch, not every fancy tile or original pixels.
Complete frame equality, hand/HUD drawing and gameplay remain unfinished.

CI archive controls verify real CMake cache reuse without source/stamp reuse,
corrupt-archive refusal and unchanged source archives. Five configure-wrapper
cases check success, transient recovery, permanent/integrity refusal and final
failure status. Actionlint passes. These checks do not establish hosted timing.

## Precipitation and World-frame continuation

The [weather increment](client/precipitation.md#qualification) builds 46 selected
production/test targets on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
All 55 Windows tests pass in 74.43 seconds and all 51 Linux tests in 112.59 seconds,
with zero failures, skips or sanitizer findings. All 2,319 C/helper/build inputs
remain unchanged during both builds and tests; clang-format18 checks 1,634 files.

`client.precipitation` passes 677 checks per host. Its 100 unchanged-original
dry/null-camera rows compare outcome and subsequent Random state, including NaN
branch behavior. Separate native graphics cases exercise snow/rain/dry biomes,
both radii, actual World brightness/surface queries, texture ownership, reached
null-Random failure and cleanup. Native pixel checks distinguish alpha reference
0.01 from 0.1. These controls do not compare original rendered precipitation.

The Windows selection suite preserves save/resource bytes and all 72 original
input histories. Its loaded frame returns from weather, executes fog951 and
reaches clouds963. The inspected capture shows terrain and Sky without HUD.
Clouds, full Entity drawing, hand/HUD composition and gameplay remain unfinished.
The source and native [fixture contract](../tests/reference/client/precipitation/README.md)
records how to reproduce each scope.

## Particle drawing and World-frame continuation

All 45 selected targets build on Windows MSVC Debug and Linux Clang18
ASan/UBSan. The selection passes 54 Windows tests in 79.27 seconds and 50 Linux
tests in 103.43 seconds, with no failures, skips or sanitizer findings. All
2,313 C/helper/build inputs remain unchanged through the builds and tests.
Formatting checks 1,630 files. The [draw contract](client/particle-rendering.md)
records exact source order, retained lifetimes and the remaining children.

Both hosts pass 661 native particle-draw checks and 44 origin checks. Windows
also executes the genuine RenderGlobal device control, passing 16,775 checks
with RAW/inactive/active replay coverage. That optional device test is built
on Linux but is not registered in this local sanitized selection. Seven Windows
World-selection modes preserve save/resource bytes; both loaded modes retain
all 72 input histories. The terminal mode passes 1,165 checks and reaches
weather932 after real particle, fog and translucent-terrain calls.

The [original observer](../tests/reference/client/particle_draw/README.md)
separately passes all three genuine-object CPU profiles, with 505 actual inputs
unchanged. Its 124 logical rows and 30 complete exception stacks derive 40
finite outcome projections. These are original observations with zero native
comparison credit. The first private populated attempt failed in the observer's
read-only Math reflection before any draw; it remains retained. Its reviewed
successor adds the required `java.lang` module opening without changing game
objects or source fields. Both the corrected private run and the public
reproduction pass. Original negative N-constructor evidence remains unchanged.

## Preceding RenderGlobal Entity-pass controls at 9fb0b27

All 42 selected production/test targets build on Windows MSVC Debug and Linux
Clang18 ASan/UBSan. All 51 Windows CTests pass in 70.85 seconds and all 48 Linux
cases pass in 105.25 seconds, with no failures, skips or sanitizer findings.
All 2,300 C/helper/build inputs remain unchanged through builds and tests.
Formatting passes 1,621 C/header/fragment files. Native distance/List tests pass
193/95 checks per host; the Windows composed N control passes 34 checks.
Both successful loaded modes preserve saves/resources and all 72 focus histories.

The [Entity-pass contract](client/render-global-entities.md) separates native
composition coverage from original method comparisons. The local Windows loaded-App
control uses a second genuine SOURCE-constructed N. Two null-argument calls
consume constructor I2; the first also supplies nondefault FTZ controls and
must return17 before reading services or FP state. The next invocation binds
actual LL and TH, clears counters, stores six origins and reaches null World249.
A real World attachment rebuild sets I2 again. After its two actual delay calls,
a nonempty ordinary Player List traverses the actual distance/frustum/camera
predicates and returns569. Expected frustum/camera counts follow actual culler
results; the control never forces visibility or substitutes an empty list.

The retained call blocks N terminal detachment. After call retirement, N ends
only its own LL/TH consumer records while real foreign records and startup's
TH record remain attached. The normal outer coordinator subsequently exercises
LL-present cleanup. Independent Player-retain refusal is checked after both
dispatchers have ended their own Player occurrences, so the existing binding
cannot mask that control. All preceding focus, terrain, save and resource checks
remain in the same profile. At that checkpoint the loaded frame stops at PX518
after its captured N returns17 with I1; no full frame or composed original N equality
is claimed. The private genuine-original null-App constructor capture ends at
N constructor190 before any returned N or delay invocation and earns no such
comparison credit.

## Preceding normal menu-run terminal coordinator

All 40 selected targets build on Windows MSVC Debug and Linux Clang18
ASan/UBSan. All 49 Windows CTests pass in 68.21 seconds; all 46 Linux cases pass
in 98.26 seconds. There are no failures, skips or sanitizer findings in the
complete retained output. All 2,283 C/helper/build inputs remain unchanged
through both builds and tests. Formatting passes 1,607 C/header/fragment files.

The [normal shutdown coordinator](client/terminal-retirement.md) is exercised
by the real Windows menu and saved-World profiles. `client.source_menu_loop`
keeps a genuine foreign TH consumer across early bootstrap close, verifies
expired getters and unchanged source state, then balances that consumer and
finishes through the same loop/context. Its existing default-client subprocess
separately captures three menu frames through normal `mc_client_menu_run`.

`client.world_selection_loop` preserves all preceding modes. Empty/large menus
and populated/double conversion failures explicitly prove EMPTY_STORAGE before
checked shutdown. The loaded terminal mode preserves the complete graph while
the foreign TH consumer blocks; an early close must not bypass that refusal.
After fresh selected-load admission, its actual external screen blocks the
tail after World consumption. A new real controller retain then independently
blocks the next checked destructor; releasing it completes the same owner slots.
Every retained-loop attempt preserves the original source failure and counters.

The additional `load-partial` input is authored saved NBT: Motion has three
doubles, Pos is an empty double List, and Rotation has two floats. The actual
Entity reader fails at Pos index zero after World ownership is acquired. The
coordinator must refuse without tail entry or a fabricated successful load.
Its final fixture cleanup explicitly uses the separate low-level native API;
the normal runner never falls back to that path on unsupported storage.
This is native failure/lifetime qualification, without a new original-runtime
shutdown or NBT comparison claim.

On Windows configured with imported resources and display tests enabled:

```sh
ctest --test-dir build -C Debug -R '^client\.(source_menu_loop|world_selection_loop)$' --output-on-failure
```

The driver preserves all pre-existing save and imported-asset bytes and the
actual session-lock checks. Both successful loaded modes still compare all 72
original focus histories. Hosted CI compiles these resource-dependent menu
executables but does not register or execute either menu-loop test.

## Selected Handler and Store admission controls

All 39 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
The selection passes 48 Windows CTests in 69.44 seconds and 46 Linux tests in
98.83 seconds, without failures, skips or source-input changes. Retained raw
CTest output has no sanitizer findings. All 1,607 C/header/fragment inputs pass
clang-format18.1.3.

The [World terminal inventory](world/terminal-retirement.md) now passes 1,047
native checks per host. Real extra empty cache registration, reservation and
generic stored-entry lease controls refuse without mutation, then admit after
the actual blocker ends. Generic inactive storage remains owned until its
separate checked retirement.

The PRIMARY and OLD_ONLY source-World controls qualify exact World/HC/loader slot identity and
four derived Handler occurrences, real extra Handler and loader holds, balanced
positive retries and unchanged owner/error snapshots. Eight RAW allocations and
six existing failed-construction Worlds preserve their refused outputs. The
fixture does not newly exercise direct-metadata or copy entries.

The real loaded Windows terminal profile additionally refuses a direct Handler
retain, a selected-loader retain that leaves Handler holds unchanged, an
independent source SavedData manager and a second real loader. It then completes
admission and checked cleanup with all 72 focus histories and prior save/asset
bytes preserved. This resource-dependent profile remains local Windows
qualification; it is not registered in the hosted test inventory. Active
reentry and an independent compression occurrence are not newly executed.
Complete Format/App/shared-service admission and partial-load shutdown remain
unfinished; passive checks cannot guarantee future descriptor-close success.

## Client terminal admission and dispatcher controls

All 38 selected targets build on Windows MSVC Debug and Linux Clang18 ASan/UBSan.
The selection passes 47 Windows CTests in 66.85 seconds and 45 Linux tests in
107.02 seconds, without failures, skips or source-input changes. Complete
retained CTest output has no sanitizer findings. All 1,606 C/header/fragment
files pass clang-format18.1.3.

The [terminal primitives](client/terminal-retirement.md) have a real loaded
Windows menu profile: actual prefix completion, outside Input/controller/effect/
Player refusals, a separate native TH consumer blocking retirement, checked
dispatcher retirement with the World still READY, exact client-anchor admission
and full checked cleanup. The wrapper checks original focus histories and
preserves pre-existing saves and assets for both loaded modes. This is one App
and a real separate native consumer; LL is absent in this profile.

Both platforms also qualify passive controller/effect owning-slot inspection
and existing-LL lookup for actual absent, cold, READY, quota-failed and consumed
associations, with foreign Registry/WorldClasses refusals. Active lookup reentry,
inactive RETIRING lookup, present/partial LL bootstrap retirement and two-App
shutdown remain unexecuted, as does controller/effect inspector reentry.
Live dispatcher-frame adoption and full service admission remain separate work.

## World terminal admission controls

The passive [World inventory](world/terminal-retirement.md) passes 834 native
checks on Windows MSVC Debug and Linux Clang18 ASan/UBSan. The dedicated
`world.terminal_inventory` runner retains complete stdout, stderr, source and
executable hashes, plus the actual fresh Unicode World files. It enforces the
single namespace's complete `16 achievements` then `151 recipes` bootstrap
diagnostics and one result footer. There is no original-runtime equality claim.

All 35 selected targets build on both platforms. The regression selection passes
44 Windows CTests in 57.53 seconds and 42 Linux CTests in 105.80 seconds, without
failures or skips and with source inputs unchanged. It includes the existing
renderer/menu selection, World Entity publication and Piston tick. Retained
Linux output has no sanitizer findings. All 1,604 project C/header/fragment files
pass clang-format18.1.3. Failed/partial client anchors and the complete outer shutdown coordinator
remain unfinished.

## Terminal preparation controls

Native terminal preparation ends the selected loop and renderer admissions
without destroying their retained World graphs or clearing shared RenderManager
fields. All 32 selected targets build on Windows MSVC Debug and Linux Clang18
ASan/UBSan. The selection passes 41 Windows CTests in 55.82 seconds and 39 Linux
CTests in 79.85 seconds, with no failures or skips. The retained Linux logs have
no sanitizer findings. Local Linux enables the same startup CPU test option as
the hosted workflow; imported default-directory device tests remain separate.

CPU admission controls pass 28 assertions on each platform. The Windows device
test passes 28,892 assertions, including its existing geometry loops. It uses
two RenderGlobal owners on one actual App and a constructed GAME World. A real
retained callback failure and a foreign WorldAccess membership refuse different
cleanup stages. Legacy retries preserve the selected policy, shared TH fields,
the other renderer and the World's provider/cache/storage state through final
local renderer release. These controls do not establish two-App shutdown.

Four non-loading menu profiles exercise preparation, repeat calls, frame
refusal and retained screen/service ownership. Existing successful loaded-World
modes retain their original cleanup path; their 13.15-second test still enforces
the 72 focus histories and save/resource preservation. The rebuilt client also
completes two menu frames and three ticks with all 413 imported assets unchanged.
Those recorded controls predate normal coordinator adoption above. N44/N80 frame
adoption, complete external-root admission and deferred old Worlds remain unfinished.

## RenderManager frame qualification

The [RenderManager CPU frame](client/render-manager-frame.md) retains all 432
rows from three fresh unchanged-original captures. Windows MSVC Debug and Linux
Clang18 ASan/UBSan both compare 2,738 columns exactly, with one typed failure
projection and one independently pinned source-PC projection. The remaining
136 columns are explicitly unqualified. Native replay does not claim the
original Pig constructor, instantiated actor Random/Math/Watcher state, Java
Map architecture or reflected allocation counts.

The two new CTests pass in 6.15 seconds on Windows and 77.08 seconds on Linux,
including source/resource hashing. They cover all 24 awake interpolation cases,
the null-Living store prefix, cold failed initialization and explicit numeric
refusals. A separate native-only test records 15 sleeping/lifetime rows using
real Math, World, ChunkCache, Player, Engine, Font and Settings owners. It covers
all four Bed orientations, non-Bed angle preservation, reached Math and World
failures, and checked retirement retry. Its 133,388 assertions include two full
65,536-word scans of the failed Math initializer's published zero array.

The sleeping controls have no original-runtime equality claim. Bed placement,
actor construction, an isolated TH101 failure and the typed source Settings
active-call preflight remain unqualified. The owned test World keeps all initial
files; only its region file changes, and its session lock is recorded. Resources,
executables and bound source inputs remain unchanged. These tests use no JVM or
graphics context. Public authored resources are available for asset-free runs;
local runs may select imported resources through CMake.

The actual RenderGlobal delay, live traversal, draws and complete frames remain
unfinished. Terminal and deferred World ownership must be integrated before
adopting these dispatcher captures in that path.

All 27 selected targets build on each platform. The broader selection passes
35 Windows CTests in 53.07 seconds and 34 sanitized Linux CTests in 79.00
seconds, with zero failures or skips. The Windows loaded-World test takes
13.06 seconds, enforcing all 72 focus histories and save/resource preservation.
Its inspected capture shows authored grass terrain and Sky without HUD. The
rebuilt client also completes two normal menu frames and three ticks with
all 413 imported assets unchanged and no JVM/JAR runtime.

## TileEntityRenderer CPU qualification

The [canonical TileEntity dispatcher](client/tile-entity-renderer.md) matches
254 original constructor/lookup rows, 251 null-World callback/failure rows,
and 96 frame-method rows from all 24 arithmetic cases on native Windows and
sanitized Linux. The raw original Pig-constructor prerequisite is retained
separately and earns no native constructor credit. Native replay uses the
common pose fields of a real RAW LocalPlayer; Random/Math/Watcher absence
preservation earns no original instantiated-state credit. Java stack-line to
source-PC projections apply only to the three declared null failures, with
raw fixtures and hashes unchanged.

Nineteen targets build on each platform. The selected 27 Windows MSVC Debug
CTests pass in 46.56 seconds; 26 Linux Clang18 ASan/UBSan tests pass in 47.60
seconds. The selection includes existing TileEntity, RenderManager, resource,
lighting and terrain checks. Native controls cover actual RAW World, Engine,
Font and Living holds; displaced RenderBlocks lifetime; quota prefixes;
failed-init latching; strict floating controls; and completed stores on refusal.
The new client tests use no original JAR, JVM, imported assets or graphics
context. The broader regression selection includes its existing device scopes.

The rebuilt Windows executable opens two normal menu frames with imported
assets, an isolated APPDATA directory and no JVM/JAR runtime. These CPU methods
are not yet connected to the complete RenderGlobal Entity/TileEntity pass.
Live traversal and renderer draws remain open
dependencies; no complete World-frame or gameplay result is claimed.

### Windows test build targets

Each Windows job selects its CTest shard before building. CTest still
groups dependent tests and fixture setup and cleanup tests on the same
shard. CMake reads the generated test commands, including commands whose
executables have yet to be linked. The planner follows executable arguments
passed to test drivers as well as direct commands.

Each shard builds its test targets, their dependencies and the other
default build inputs. The planner distributes default executables that lack
a test invocation across the shards. The union retains all default
targets. The test step uses the saved selection from the build step. A
planning failure selects the full default build for that job.

A clean Windows MSVC Debug configuration listed 1,414 tests, including
187 commands CTest omitted before their executables had been built. All
842 default build inputs were covered. The Ninja command inventory listed
742 executable links for a full build and 171 to 195 for each shard.

### Windows compiler cache

The Windows job uses pinned sccache 0.19.0 with a local 512 MiB object cache
restored between runs. CMake selects embedded MSVC debug information (`/Z7`)
so each object carries its own debug data. The C11 atomics option uses MSVC's
equivalent dash spelling, which the cache parser accepts as an option. An
isolated native MSVC check preserves atomic and strict floating behavior and
restores the identical object bytes on a cache hit.

Each shard restores its own previous compiler cache, with the older shared
archive available as a fallback. The job reports cache statistics and stops
the cache server after testing. A shard saves its archive after a successful
build and cache shutdown when the commit's cache needs to be published.

## Vertex lighting and normal qualification

Nineteen selected Windows MSVC Debug CTests pass in 47.10 seconds. Eighteen
Linux Clang18 ASan/UBSan CTests pass in 34.23 seconds. Neither selection has
CTest failures or skips. Eleven production/test targets build on each platform.
Windows terrain replay retains all 35 original rows with zero uncredited rows.
Mesa llvmpipe does not advertise the required ARB occlusion capability: its N
replay compares 30 rows and explicitly leaves five rows uncredited. That
unsupported profile supplies no N-entry or normal-return evidence.

Source U retains all 86 state rows on both platforms. The Windows loaded-World
regression passes in 14.08 seconds with all 72 focus histories and unchanged
save/resource bytes. Its inspected back buffer shows authored grass terrain and
Sky before the missing Entity/TileEntity child. The rebuilt executable also
captures two normal menu frames and exits cleanly, using imported assets and an
isolated APPDATA directory without a JVM/JAR runtime.

The [source renderer](client/lighting-raster.md) has three distinct per-driver
pixel cohorts: 38 initial profiles with 39 frames, 18 extended profiles with
18 frames, and two actual NW converted-quad profiles with two frames. Replay
compares every byte of each 64 by 64 RGBA8 frame and every separate state row
exactly on both measured devices. Material tracking adds 16 exact rows per
driver; nine independent prefixes and a complete unqueried draw add 12 rows.
The CPU NW comparison adds 30
original state/vertex rows, including nonfinite Java conversions and untouched
duplicate normal words.

The original driver probes distinguish direct-array normal conversion from
compiled-list conversion: NVIDIA differs for all 256 bytes, Mesa for 254.
Native list-state replay reads all 256 submitted GPU normals, plus six separate
current-normal/color/material rows. Color replay compares 512 submitted rows
and 6,144 components, with independently poisoned list storage. Expected bits are projected from observed
data rather than calculated from the native formula. These probes do not supply
World-frame or gameplay evidence. The [fixture guide](../tests/reference/client/lighting_raster/README.md)
records reproduction, input hashes and the corrected scope of the historical
empty-NW controls.
Direct-array native observation also reads the actual bound GPU VBO through its
queried attribute layout. All 256 values, three submitted vertices and 2,304
normal components match the captured legacy inputs exactly. Neither decoder
check supplies whole-frame evidence.

Additional native controls require rejection of used nonfinite inputs and
unsupported numerical ranges before submission, preserve unknown current
normal state after direct-array drawing, and restore known state through actual
setters. Borrowed System-output bindings are removed before their owner is
released, including when a counted graphics owner survives resource retirement.
The [hosted compiler matrix](https://github.com/frankischilling/minecraft-c/actions/workflows/ci.yml)
must be checked for the exact revision. The state-only results below retain
their earlier source scope.

The separate TG CPU/device regressions pass two CTests on each platform:
Windows in 0.85 seconds and Linux ASan/UBSan in 1.80 seconds. They match all
78 CPU and 17 original device rows. Their native observers query current color
in the original order, including after a failed-list prefix; query effects do
not replace the matrix, cursor or source-failure assertions.

## Standard lighting state qualification

The [standard-lighting owner](client/standard-lighting.md) passes three Windows
MSVC Debug CTests in 2.05 seconds, with zero failures or skips. Its replay matches
all 86 original state/parameter rows across five fresh profiles. The native CPU
and device controls separately check first-child failure, buffer admission,
strict FP handling, compilation rejection, sticky GL errors and MathHelper
failure prefixes. The native lit-batch control now requires successful source
drawing, normal-knowledge invalidation/restoration and numerical admission.
The separate [raster controls](../tests/reference/client/lighting_raster/README.md)
compare lighting pixels and material state.

The loaded-World test passes in 18.59 seconds and reaches `px.a(FJ)V:510` after
U.b496 and the actual pooled eye getter504 return. It preserves saves/resources
and all 72 original focus histories. Its inspected back buffer shows authored
grass terrain and Sky without HUD. These selected target builds and runtime
tests are native Windows evidence. The real rebuilt executable also captures
two normal menu frames from imported assets, with an isolated game directory,
then exits cleanly without a JVM or JAR at runtime.

Hosted [source checkpoint 0c0cc5a](https://github.com/frankischilling/minecraft-c/actions/runs/40968986848)
passes all four jobs and 1,520 tests: Windows 484 in 341.13 seconds, GCC 518 in
262.52 seconds and Clang 518 in 369.63 seconds. There are zero failures/skips
and no dropped names from 33f12b1. Both Linux sanitizer profiles run the full
86-row lighting comparison and native device controls; hosted Windows adds the
CPU control, with local device coverage recorded above. Linux N submission
still leaves five unsupported occlusion rows uncredited per compiler.

The warm GCC/Clang builds take 91/85 seconds, versus 304/294 seconds during
the preceding cache population. Both compilers report 1,368 hits out of 1,396
cacheable calls (97.99%). These observations span different revisions and runner
instances; they are not a controlled benchmark. Every test still executes.
The terrain records below retain their preceding source scopes.

## Terrain submission Windows qualification

Hosted [source checkpoint 33f12b1](https://github.com/frankischilling/minecraft-c/actions/runs/40966959872)
passes all four jobs and 1,513 tests: Windows 483 in 346.19 seconds, GCC 515 in
355.22 seconds and Clang 515 in 371.82 seconds. There are zero failures/skips
and no dropped names from checkpoint 6ccdc82. Both Linux software contexts
compare 30 ordinary N rows and explicitly leave five unsupported occlusion rows
uncredited. The strict local supported-device replay still compares all 35.
This hosted checkpoint precedes the standard-lighting extension above.

The current capability follow-up passes nine focused MSVC Debug CTests in
5.43 seconds, with zero failures or skips. The supported Windows context uses
`MC_REQUIRE_TERRAIN_OCCLUSION_TEST=ON`: all seven device profiles and all 35
original rows, including exact pixels, are mandatory and pass. Seven additional
receipt controls reject malformed capability evidence, incomplete captures,
missing cleanup and any execution output on an unsupported path.

Hosted [checkpoint 08c6cec](https://github.com/frankischilling/minecraft-c/actions/runs/40961956762)
passed Windows 482 tests and all but `client.render_global_submit` on each Linux
compiler. The Linux context did not expose the original ARB capability. The
follow-up accepts that result only after a genuine false CX query, complete
checked teardown and no N execution, while still comparing all 30 ordinary rows
exactly. It reports five original occlusion rows as uncredited. This does not
provide Linux occlusion coverage. Hosted Windows has display tests disabled;
the local strict run supplies the supported-device evidence above. Hosted checks apply to their exact tested commit.

Current source implements [N terrain submission](client/terrain-submission.md),
including its outer/subset methods, recenter/JO, TG buffers and ARB query paths.
The frame calls real N at PX486; a normal return continues to FLAT493 and the
explicit U.b496 lighting-enable dependency. Seven selected MSVC Debug targets
were built one at a time: six focused executables and the World-selection loop.
All eight focused CTests pass in 4.51 seconds, with zero failures or skips.
Component original observations retain their declared scopes. Whole-N originals
cover 12 CPU failure profiles
and seven device profiles with 35 exact rows, including the real-capability
16-entry occlusion branch and its subsequent empty range.
The separate loaded-World UI profile passes 704 checks in 12.69 seconds,
preserves all 72 original focus histories and resource/save bytes, and reaches
the actual frame frontier 496. The inspected `load.png.world-prefix.png` shows
real authored grass terrain with Sky and no HUD. This supersedes the previous
Sky-only capture for the current loaded profile; it is not an original matched
full-frame or gameplay comparison.

Fixture corrections establish the intended setup: canonical startup projection
admits an active capture frame before explicit GL preparation; an empty identity
List emits its declared `-` marker; the recenter fixture's range-wide command
budget is 600 rather than 64; and generated Ge ranges use canonical resource
retirement before final class release. Original rows and comparison tolerances
were not shifted or weakened. Zero-capacity Ge query controls preserve the
source IllegalArgumentException/minimum1 boundary and earlier native Names
admission priority. Cleanup retains its own cause without overwriting the
immutable source failure.

The initial [hosted submission run](https://github.com/frankischilling/minecraft-c/actions/runs/40958303944)
built all three compiler profiles but failed new fixture cases. Hosted checks apply to their exact tested commit. This local result includes no ALL build or local
Linux runtime suite. The 35-row N device cohort does not qualify an issued-query
N path or a 17-entry issued-query case; standalone ARB controls remain separate.

The following standard Block section records the previous checkpoint
6ccdc82 and its 1,490 passed tests. Its PX486 stopping point, back-buffer capture
and suite totals describe that checkpoint. Historical qualifications below
keep their own source and execution scopes.

## Standard Block geometry qualification

The new [RenderBlocks path](client/render-blocks.md) passes six focused MSVC
Debug CTests in 1.61 seconds: `client.chunk_compile`, `client.render_blocks_ao`,
`client.render_blocks_faces`, `client.render_blocks_flat`,
`client.render_block_colors` and `client.application_queries`. The replays match
1,680 face/float-color rows, 25 whole flat calls, 48 AO calls, 25 Block colors
and seven actual static AO queries. Four AO profiles invoke the whole
dispatcher/standard entry with the real published Minecraft singleton,
Settings and PX anaglyph flag. The final AO row preserves n after a later
EW array failure; m remains true. Native rail/bed controls check bound updates
before the remaining specialized geometry calls.

An actual one-stone DK section publishes one draw with 36 expanded vertices,
closes its batch and resets translation. The N caller clears its dirty flag.
A following specialized-family failure preserves the completed list and the
unfinished definition. These native device controls are separate from the
one-row unchanged-original empty DK fixture.

The loaded authored saved-World UI passes 702 checks, preserves resources and
saves, and retains all 72 original focus histories. Actual standard Block lists
are defined before the frame reaches missing terrain submission at
`px.a(FJ)V:486`. Its inspected 854 by 480 back buffer still shows Sky without
terrain or HUD. No matched original whole-frame or playable-client result is
claimed. The eight selected Windows targets build locally. Hosted ALL builds and
platform runtime suites pass as recorded below. Local Linux checks are strict
syntax checks; the current Linux runtime evidence comes from hosted CI while
the host disk has limited space.

Final verification rebuilds all eight selected Windows targets. The six
focused tests and four current-file binding checks pass together: ten tests in
3.51 seconds, zero failures/skips. Strict Clang18 and GCC13 syntax checks pass
for the production geometry and focused native helpers. Pinned clang-format18
checks 1,557 source/header/fragment files. Full-suite execution runs in
hosted CI; a CTest inventory comparison confirms all 512 preceding selected
names remain, with five new geometry/query tests. The final loaded-UI repeat
passes 702 checks; an earlier successful repeat passes 713. These real-clock
profiles retain their recorded frame/tick counts and the same required 72
focus histories. Lossless NTFS compression preserves all 16 checked final
executable/PDB hashes and recovers about 210 MB without deleting files.

Hosted [source checkpoint 6ccdc82](https://github.com/frankischilling/minecraft-c/actions/runs/40947497797) is terminal SUCCESS in all four jobs:

| Hosted profile | Passed tests | Test time (seconds) |
| --- | ---: | ---: |
| Windows | 478 | 338.57 |
| GCC | 506 | 200.46 |
| Clang | 506 | 365.99 |

All 1,490 tests pass without failures or skips. Comparing actual passed-name
inventories with 91da6e2 finds no dropped names and exactly five additions on
each platform: client.application_queries, client.render_block_colors,
client.render_blocks_ao, client.render_blocks_faces and client.render_blocks_flat.
Formatting checks all 1,557 files. The Windows hosted profile still excludes
the device-only client.chunk_compile; local Windows and both Linux software-GL
profiles execute it. Linux runtime passes are hosted evidence, separate from
local syntax checks and earlier disk-repair builds. That qualification-record
update changed documentation and file bindings; its runtime and test sources
were exactly 6ccdc82. Terrain submission is later source work with qualification
pending above.

## ChunkCache and compilation qualification

The preceding cache/compiler source increment reaches real dirty-chunk selection and padded
cache/list/NW construction. The loaded Windows frame retains missing RenderBlocks
geometry at n442/dk464 under frame396. Its source back buffer was inspected and
still contains Sky without terrain or HUD. Save/resource bytes, checked cleanup
and all 72 earlier SDK focus histories pass. Whole terrain frames remain open.

Focused MSVC checks compare 950 unchanged-original cache rows, a complete empty
DK call, eight sky-change profiles and three lighting-class profiles. Cache
tests also check independent Chunk leases, lazy Chest identity, nested source
PCs and failed-constructor outputs. The initial cache teardown assertion omitted
the lazy Chest's legitimate World hold; the corrected check measures the cache's
own release against the immediate pre-retirement count. This changed the test,
not source lifetime behavior.

Review found that the preceding Sky path inlined standard-lighting disables
without U class initialization. Sky and the terrain path now invoke the same
canonical U helper. The new three-row fixture covers the shared Ge float buffer
and terminal class failure that the earlier Sky post-state comparison did not
observe. Its native allocation limits remain distinct from Java OOM timing.

The authored object-sort regression compares all calls and final/interrupted
arrays in 108 JDK17 cases: 40 completed sorts, 65 interrupted comparisons and
three contract failures. A fresh linked native/JDK run passes. These authored
comparators have separate scope from actual game MD/selector observations.
The earlier generic insertion kernel was replaced after review demonstrated
different large equal-ordinal order. No failed comparator or contract result
is presented as a completed compilation.

The separate unchanged-game selector fixture matches 42 whole-call profiles
exactly in the linked MSVC executable, with 8,097 native ownership and prefix
checks. Original JDI receipts identify real DK calls at N442/519, EW112 under
DK159, and the genuine TimSort contract failure before any compilation. Fourteen
additional original direct-sort and eight comparator profiles are retained as
original research; the 42-row native replay does not claim to execute them.

The first full Windows MSVC Debug ALL build and all 512 selected CTests pass
in 225.39 seconds, with zero failures/skips. All 506 preceding selected names
are retained, with six additions. Six JDK references and the separate Sky device
replay also pass in 18.58 seconds. Final review then found a native lease-refusal
prefix bug: a failed cache cell could expose the getter result before its lease
was admitted. Publication now waits for successful lease admission. A real Store
lease-limit regression verifies the failed cell stays NULL, earlier cells stay
leased, block reads return zero and metadata failure preserves its output. The
950 original rows still pass. This fix requires a new final qualification phase.

The pre-fix Linux Clang ALL build completes 2,233 steps in 168.659 seconds. GCC stops
after 154.884 seconds with an I/O error because the host disk becomes full;
no Linux tests execute in that run. The source/archive and dependency manifests
remain exact after recovery. Lossless NTFS compression preserves all checked
Windows binary hashes and restores disk space. Neither the incomplete GCC run
nor the untested Clang build is reported as Linux parity qualification.

After the lease fix, Windows MSVC Debug ALL and all 512 selected tests pass
again in 215.93 seconds, with zero failures or skips. The six added names are
`client.sky_changed`, `client.chunk_cache`, `client.chunk_compile`,
`client.render_global_update_sort`, `client.render_global_update` and
`client.lighting`; every preceding 506 selected name remains present.

WSL recovery verifies the frozen source, all nine dependency copies and prior
authority manifests. The resumed GCC build finds one zero-byte FreeType object
left by the earlier disk failure; its exact object/archive are preserved before
regenerating the object. GCC then completes the remaining 422 actions in 73.015
seconds. Delayed VHD writes leave insufficient host headroom for local runtime
qualification, so no local Linux tests are launched. Successful local builds
alone do not establish runtime parity.

Hosted source checkpoint
[`91da6e2`](https://github.com/frankischilling/minecraft-c/actions/runs/40937788071)
passes all four jobs and 1,475 tests: Windows 473 in 241.13 seconds, GCC 501 in
344.56 seconds and Clang 501 in 348.19 seconds. Formatting checks 1,541 files.
There are zero failures/skips, and comparison with the preceding hosted
inventory finds no dropped test names. Windows adds five cases; its hosted
profile does not enable the device-only `client.chunk_compile` case. Both
Linux software-GL profiles add all six cases and execute that regression.
The local Windows profile separately executes all six additions.

That qualification describes the cache/compiler checkpoint before the standard
Block geometry extension above. The later documentation-only head9141b2f also
passes all four hosted jobs; its runtime bytes match91da6e2. Current geometry
changes require their own platform qualification.

The published
fog/Sky/culling checkpoint e65860c passes all four hosted jobs and 1,458 tests:
Windows468/GCC495/Clang495, zero failures or skips. Its hosted test times were
346.10/198.39/367.95 seconds. Those results precede the current source changes.
See the [compilation contract](client/chunk-compilation.md) for source order,
ownership, finite comparisons and remaining geometry dependencies.

## Source fog, sky and Chunk culling qualification

Windows MSVC Debug ALL and all 506 selected CTests pass in 304.44 seconds,
with zero failures or skips. Every preceding 502 test remains; four additions
are `world.sky`, `client.renderer_fog_state`, `client.render_global_sky_cpu` and
`client.frustum_culling`. The 553-case configuration excludes 47 reference-label
profiles. The additional local/imported-resource `client.render_global_sky_device`
case passes separately and matches 48 original Sky post-call states; it is not
part of the 506-case selection. Six additional Windows JDK-reference cases also
pass separately.

Fresh audio-enabled GCC13/Clang18 client ALL builds pass against a byte-verified
ext4 source snapshot, using the same disconnected dependencies and JDK17. Each
graph has 495 registered tests and passes all 489 selected public cases in
286.34/290.68 seconds, respectively, under ASan/UBSan, leak detection,
Xvfb/software GL and the null OpenAL driver. Six asset-independent JDK-reference
cases also pass per compiler. All final runs have zero failures or skips. The
new source snapshot and manifests preserve the preceding mounted-filesystem
qualification; no source/test/deadline guard is removed to avoid those earlier
metadata delays.

The new finite comparisons are distinct:

- [World/provider sky](../tests/reference/world/sky/README.md): 366 exact rows
  for angle/rain/stars/horizon and actual sunrise array identity/contents.
- [PX fog state](../tests/reference/client/renderer_fog_state/README.md): 48
  exact scalar/cursor rows on the NV-present Windows context. NV-absent Linux
  contexts compare the same common original fields, then separately check48
  source-derived skipped-selector outcomes. They do not claim an observed
  original false-capability profile or complete original NV-false state parity.
- The same fixture's six authored shader profiles compare30 exact RGBA pixels
  across LINEAR/EXP/EXP2 and radial/absolute distance. Channel error is zero on
  Windows NVIDIA and Linux Mesa 25.2.8 llvmpipe/LLVM20.1.2/OpenGL4.5. These are
  controlled GPU probes, not complete World-frame screenshots.
- [SR/N/DK culling](../tests/reference/client/frustum_culling/README.md):eight
  exact original rows for constructor/recenter, actual bounds/empty-pass flags,
  visibility throttling and counter wrap.
- [N sky](../tests/reference/client/render_global_sky/README.md):four original
  early outcomes and 48 complete original Sky-call post-state rows. The native
  device uses real App/startup/N construction, declared prepared World/camera
  slots, actual cached texture calls and an independently read lower-list GPU
  record. Authored native sun/moon texture pixels bound that state comparison.

The original Sky and fog captures repeat exactly. Public replays require native
completion, preserve every recorded row and verify their input fingerprints.
Current Math/provider/World sharing preserves the prior432 World-color rows.
Prepared operands, source-null and strict-FP controls remain separately declared
from original constructor and complete-frame claims.

The genuine loaded Windows graph now completes fog 306, actual Sky 312, fog 318/324,
SR 350/recenter 363 and live N/DK culling 378 before missing ChunkRenderer
compilation 396. The same retained successful World attachment is admitted.
All 72 SDK focus histories remain exact; the 707-check loaded profile preserves
save/resource bytes and cleans up native owners. A source back-buffer854 by 480
capture was inspected; it shows the reached sky passes without terrain or HUD.
It is not a matched original gameplay image. Direct unpaused World work still
stops at the selected Mob constructor773.

Initial full runs caught one stale assertion on all three compilers: the older
startup-device test expected GL_FLAT rejection. The completed source Sky needs
that mode. The test now positively checks FLAT and SMOOTH, then uses invalid
enum 0 for its unchanged no-publication contract. The failing runs remain
recorded; the final full suites pass after that correction. Earlier build
checks also caught a missing SSE2 include, a test link dependency, a runner's
self-pin filename and the native World class container's required trig table.
Fixes retain all original rows. Review corrected completed-Sky cleanup views
and partial-retirement refreshes; the loaded profile checks the released
cleanup pointer is null.

Formatting checks 1524 C/header/fragment files. GL3 fog uses the same source
matrix/state/list owners and performs no diagnostic scene entry. Whole terrain
compilation/drawing, Entities, particles, HUD/hand, ordinary World ticks, Canvas,
extended play, multiplayer and the server remain unfinished or unqualified.

## World colors, camera, frustum and spawn selection qualification

This preceding checkpoint retains its original validation scope and frontiers.

Windows MSVC Debug ALL passes. All 502 selected CTests pass in 321.45
seconds, retaining every preceding 498 case and adding `world.sky_leaves`,
`world.colors`, `client.renderer_camera` and `client.source_frustum`. The 548-case
configuration excludes 46 reference-label profiles. Both audio-enabled Linux
client ALL graphs pass with GCC13/Clang18 and ASan/UBSan. Each graph selects 485
of 491 tests with `-LE reference`. Initial full runs take 625.31/627.01
seconds, respectively: 479 pass, six existing helper tests time out, zero skip.
All six then pass from a byte-identical ext4 source snapshot with unchanged
test cases, deadlines and existing probe binaries; source paths relocate to ext4. This is a full-run plus
targeted-rerun result, rather than one clean 485-case run on the mounted tree.
Leak detection, Xvfb/software GL and the null OpenAL driver remain enabled.
The six excluded reference tests retain their opt-in scope.

The initial timeouts are `tools.world_storage_reference`,
`tools.chunk_storage_reference`, `tools.level_reference`,
`tools.acquire_reference`, `tools.callbacks_reference` and `tools.region_live`.
At a stalled callback snapshot, the Python processes wait in `p9_client_rpc`,
CPU use is 9% across 20 available CPUs, and about 22 GiB memory remains available.
A bounded isolated guard trace and the ext4 replay distinguish mounted-source
metadata delay from a runtime assertion failure. The failed runs remain part
of the qualification record; no assertion or timeout is relaxed.

The new original fixtures and acceptance rules are:

- [Sky leaves](../tests/reference/world/sky_leaves/README.md): 386 exact raw
  temperature, Biome/HSB and fixed-manager rows.
- [World colors](../tests/reference/world/colors/README.md): 432 exact sky,
  fog and cloud vector/pool rows across all three Dimensions.
- [Full fog](../tests/reference/client/world_frame/README.md): 96 actual original
  `px.h(F)` executions with real GL clear-color queries. Eight older JDK blend
  expression vectors remain separate from these original-method observations.
- [Camera](../tests/reference/client/renderer_camera/README.md): 36 prepared
  mode/partial profiles and 36 scalar field rows. Scalar bits compare exactly;
  matrix coefficients use absolute tolerance `2e-6`. The observed Windows
  maximum coefficient error is `4.76837158203125e-7`. Replays retain per-case
  and overall errors rather than claiming cross-driver bit equality.
- [Frustum](../tests/reference/client/frustum/README.md): four controlled real-GL
  profiles with exact input/combined matrices, planes, cursors and box results.
  Actual original W/DR construction and static identity run without prepared
  receivers. Native controls cover 28 allocation boundaries and retirement.
- [World scheduler](../tests/reference/world/tick/README.md): eleven rows,
  including one new selected-Pig prefix through ten bounded Random calls and
  state `98aeeda4389e`. Native execution stops at concrete construction 773;
  the original snapshot precedes yaw and insertion.

Prepared original receivers and authored block/meta transport are declared in
each fixture. These comparisons do not qualify bypassed constructors, complete
World/PX rendering, pixels, successful Mob insertion or gameplay. Repeat original
fog, camera and frustum captures match their retained fixtures. Fresh leaf,
World-color and scheduler captures also pass with pinned tools and originals.

The loaded Windows App/World/Player/SDK graph completes colors, actual camera
and W before reaching `px.a:306`. Its direct unpaused component call reaches
`cq.a:773`, retaining the real selected class/entry and progress. All 72 preceding
focus histories remain exact; save/resource preservation and checked cleanup
pass. The terminal enclosing frame is not replayed to resume source work.

Preliminary checks caught the original Sky Biome constant override, missing
authored test resources, a buffered output banner, explicit C++ test-link
requirements, a spawn-diagnostic type collision and an MSVC float conversion.
Fixes preserve all original rows and their acceptance rules. The preceding
`b1bb968` hosted run 40886849939 failed both Linux builds at the new missing
RenderGlobal sky-callback initializer; Windows and formatting passed. Named
callback slots now compile in both full local Linux graphs, with the concrete
sky callback still absent. Hosted checks apply to their exact tested commit.

Formatting checks 1504 C/header/fragment files. Explicit LF formatting keeps
raw-byte source pins stable. GL3 fog setup, sky/terrain drawing, concrete Mobs,
ordinary full World ticks, native Canvas, extended play and server work remain
unfinished or unqualified.

## World-tick fixture Region writes

The authored `world.tick` fixture assembles its 361 Chunks per World in
four Region images. It writes each image once and clears the fixture's
read cache before the runtime loads the Chunks. The fixture keeps record
order, raw timestamps and compressed Chunk payloads.

Across eight alternating Windows MSVC Release pairs, the complete
test runner's elapsed median fell from 3.56 s to 0.76 s. The paired
median reduction was 77.0%. All 28 Region files and the scheduler output
matched across every pair, apart from the fixture's assertion count.

A held destination reproduced Win32 error 5 at `replace.move.win32`.
The Windows Region interop test now checks the replacement refusal,
preservation of the old disk and cache contents, and success after the
handle closes. Ordinary client Region saves use the separate
[RandomAccessFile sector-write path](world/region-output.md).

## Source frame, pause and World scheduler qualification

This preceding checkpoint retains its original validation scope and frontiers.

The Windows MSVC Debug ALL build passes. All 498 selected CTests pass in
205.32 seconds, with zero failures or skips. All preceding 494 tests are retained;
the four additions are `client.mouse_filter`, `client.pause_screen`,
`client.source_world_frame` and `world.tick`. The selection excludes 46
reference-label profiles from 544 configured cases.

New pinned-original fixtures contain 246 observations: CU smoothing 96, focused
PX mouse look 72, OZ construction/init/tick 68 and World scheduling/drain 10.
The genuine loaded Windows App/World/Player/SDK graph matches all 72 focus rows,
checks pause key-release failure order and reaches sky color at `px.h:56`.
Direct unpaused calls on that graph run weather and gather 289 spawn candidates
before missing Biome spawn-list selection at `cq.a:290`. These calls remain
separate from the terminal enclosing frame.

All four new tests also pass with GCC13 and Clang18 under ASan/UBSan and leak
detection: eight executions, including real GL under Xvfb/software rendering.
Those graphs build the selected client libraries with audio disabled; they do
not qualify complete Linux client ALL builds or Linux composed SDK mouse look.
Both compilers also pass strict syntax checks for the three runtime composition
files: menu loop, gameplay input and World tick segment, six checks total.
Their numeric replays compare the 174 CU/OZ/scheduler rows per compiler. Eight
additional fog-blend vectors come from a JDK17 expression helper and pinned PX
bodies; they are not executions of the original World-render method. The
source-frame contracts retain that distinction and the missing sky-color child.

Preliminary validation caught a CU NaN-payload mismatch, missing explicit test
link dependencies in the audio-disabled graph, an uninitialized test diagnostic,
and a fixture's incorrect assumption that a constructed World's binding count
starts at zero. Fixes preserve all original rows and require exact binding-count
restoration. Complete World rendering, spawning, ordinary World ticks and
extended gameplay remain unfinished or unqualified.

## Renderer and World tick qualification

The Windows MSVC Debug ALL build passes. All 494 selected CTests pass in
213.50 seconds, with zero failures or skips. There are 540 configured tests;
46 reference-label profiles are excluded. This retains the preceding 488-case
selection and adds brightness, held-item tick, rain tick, renderer tick,
controller interpolation and World tick-state tests. The existing Timer test
also checks paused partial restoration without rolling back clocks/remainder.

Five exact public replays compare 267 pinned-original observations: brightness 12,
held-item 120, rain 20, renderer 43 and interpolation 72. Fresh original captures
establish those finite fixtures; their README files distinguish genuine
constructors from prepared original receivers. Ordinary replays need no JAR,
JVM or imported assets. Both GCC13 and Clang18 pass the six new tests plus Timer
with ASan/UBSan and leak detection, 14 successful executions total. Those Linux
graphs build the selected targets and their client libraries with audio disabled;
they are not complete graphical-client ALL builds or interactive play tests.
Both compilers also accept the runtime World segment and loop under C17,
`-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -fsyntax-only`.

The loaded-World Windows profile completes its paused tick and the real frame
listener, lighting, suffocation and controller-interpolation calls. Its hidden
inactive window reaches the exact pause-screen allocation dependency at
`Minecraft.i:9`; the test verifies Display inactivity and the 500 ms clock guard.
An active-window path instead reaches the existing focused-camera/World-drawing
frontier. Direct segment calls on the same loaded graph separately verify the
paused every-30 refresh, all 25 ordered Chunk getters, source Entity-ID membership,
renderer return186, RenderGlobal counter, real entity tick, spawn flags and
unfinished whole-World scheduler at1260. No failed source frame is replayed to
resume it. Save/resource preservation and complete native cleanup pass.

Formatting checks 1,458 source/header/fragment files. Source view/Stack holds,
captured Dimension lifetime, partial field stores, retained failures and cleanup
admission have separate native controls. The [ticking contract](client/renderer-ticking.md)
records unimplemented precipitation particles, scheduling, camera/terrain frames
and other remaining gameplay. These checks do not establish a playable client.

Windows CI selects an x64 MSVC developer environment and Ninja Debug, retaining
four build/test workers, ALL targets, the full suite and existing test-timing
cache. Java and Javac explicitly use the JDK selected by setup. The separate
local VS18/MSVC14.51 Ninja graph passes ALL and all 461 asset-independent tests
under JDK17 in 182.30 seconds, with zero failures or skips. It retains every
455-case Windows hosted test and adds the six new cases. All 480 required
native/runtime artifacts and 1,563 C/header/CMake inputs remain unchanged
during that test phase. The first ALL build has 2,069 steps and takes154.43s;
local sources/toolchain/cache conditions differ from hosted VS17, so this is
generator qualification rather than a causal hosted speedup measurement.
A preliminary graph selected JDK21 and failed its three explicit JDK17 guards;
those cases pass in the complete JDK17 qualification. Product guards account
for legitimate codec rebuilds during reconfiguration and optional outputs that
are not reachable from ALL. Preliminary failures remain outside the passing
qualification. The workflow's four-variable MSVC environment handoff also
passes a separate clean-process C17/C++20/Windows-SDK Ninja build and test.

Published input checkpoint [`94dcfca`](https://github.com/frankischilling/minecraft-c/actions/runs/40869607435)
passes all four hosted jobs and 1,409 tests: Windows 455, GCC 477 and Clang 477,
with zero failures or skips. Formatting checks 1,432 files and each source-binding
preflight checks 5,899 entries across 2,634 files. That hosted result precedes
the renderer/World-tick extension described above.

## Gameplay input and controller ticks

The preceding Windows MSVC Debug ALL build passes for the gameplay-input extension.
All 488 selected CTests pass in 212.09 seconds with zero failures or skips;
reference-label profiles are excluded. The five native World-selection profiles
pass, including real existing-save loading, input return1073 and the explicit
next World-tick dependency at1074. Direct input-segment calls on the same loaded
graph check movement key press/release, one number-key hotbar store, four GUI
toggles, wheel selection, stale-wheel rejection and preserved unread keyboard
events after a pause dependency. These checks do not resume the failed loop or
establish a complete World tick/frame. Native save/resource preservation and
cleanup checks remain in the same profile.

`client.singleplayer_tick` reproduces 60 original controller tick/reset rows.
`client.input_fields` reproduces 63 original inventory-wheel rows. Both pass on
MSVC, GCC13 and Clang18; both Linux selections use ASan/UBSan and leak detection.
Fresh original captures reproduce both fixtures exactly. Each public replay
requires successful native completion and exact row comparison. Controller
tests also cover the actual SoundManager, per-call diagnostics, reentry,
foreign holds and rejection of an occupied output slot before effects.
Settings tests check untouched fields, literal toggles, exact wheel arithmetic
and refusal before arithmetic under unsupported floating controls. Settings
and input composition are authored/bytecode-derived checks, separate from the
original observed rows.

Both GCC13 and Clang18 accept the input segment and loop with C17,
`-Wall -Wextra -Wpedantic -Werror -fsyntax-only`. This is compile evidence,
not a new complete Linux graphical build or runtime result. Formatting checks
1,432 source/header/fragment files. The [input contract](client/gameplay-input.md)
records untested branches and unfinished gameplay. No whole-client or server
completion is claimed.

## Picking body and geometry qualification

The complete Windows MSVC Debug ALL build and all 486 selected CTests pass,
with zero failures or skips in 263.68 seconds. All three optional application
constructor cases are included; `-LE reference` excludes 46 of 532 configured
tests. Independent headless Release and actual GCC13/Clang18 client ALL builds
also pass. Formatting checks 1,423 files, and all 21 affected C translation
units pass strict GCC/Clang syntax checks, 42 checks total. Both Linux sanitizer
profiles pass all four new public CTests together, eight executions without
failure or skip.

The [picking contract](client/picking.md) connects the canonical HitResult,
Living view methods and real World block/Entity queries to `px.a(F)`. Windows
Debug and GCC/Clang ASan/UBSan each match all 26 prepared original singleplayer
cases and pass 1,964 native checks, including eight failure/ownership controls.
One separately retained original multiplayer-controller case is excluded:
its concrete native controller does not yet exist. The compared fields include
target and hit identities, source query order, raw vector bits, pool size and
cursor. Prepared PX/App receivers do not qualify their constructors or a
rendered frame. The original probe and native replay have separate provenance.

Windows also passes `entity.hit_result`, `world.raytrace` and
`entity.living_view`, plus the five-mode World-selection loop. The latter
invokes picking directly on the real READY renderer after loading and verifies
return452, source publication, pooled-vector use and checked retirement.
Geometry compares 942 original rows from each source namespace; block traversal
compares 365 original rows and Living position/look compares 192. The latter
two pass GCC13 and Clang18 ASan/UBSan as well. These finite comparisons leave
general NaN-payload behavior outside their measured coverage.

Reproduce the asset-independent picking replay with `ctest -R '^client.picking$'`.
Its driver creates authored temporary resources and four saved Chunks per
case; it requires neither Java nor original assets. The original-observation
commands and prepared-receiver limits are recorded beside each public fixture.

The optional Living-view observer now atomically requires a fresh work
directory, preventing an existing class from shadowing the pinned original
JAR. A seeded `bt.class` directory is refused unchanged before compiler/JVM
launch; a fresh original run reproduces all 192 rows byte-for-byte. The initial
complete native selection passed 480 cases while six source-fingerprint gates
correctly refused that changed observer. Refreshing the current pins, without
changing runtime code or assertions, produces the complete 486-case pass above.

A rebuilt Windows Release generated-terrain profile completes all 289 samples,
Player/input/renderer/effects/view publication, load return130, picking452,
focus, save/resource preservation and checked cleanup. Its explicit 300-second
process bound is not an elapsed-time benchmark.

## Hosted renderer checkpoint 3e05fcf

The [exact checkpoint run](https://github.com/frankischilling/minecraft-c/actions/runs/40853180366)
passes all four jobs. Windows passes 449 tests in 329.73 seconds; GCC passes
471 in 340.78 seconds; Clang passes 471 in 356.79 seconds. All 1,391 unique
starts have matching successful results, with zero failures or skips. All
four tested checkout trees match source tree
`d65010ca4ddb6cc44544f6e62e767d6f5ab9c20a`. Formatting checks 1,405 files;
each native input preflight verifies 5,684 bindings across 2,565 files.

The preceding `e77f675` run passed Windows but failed both Linux links before
CTest: bounding-box drawing was assigned to the CPU Engine archive while its
Tessellator provider belonged to the Textures archive. Moving that source into
the same archive fixes the actual link without introducing a CPU-to-GPU cycle.
The later run above includes that correction. Timing caches and four-worker
Linux Xvfb/software-GL selections remain enabled; the elapsed times establish
no causal speedup. Picking was added after this checkpoint and has its own
local scope above.

## Renderer attachment and image-worker qualification

The Windows MSVC Debug ALL build and all 482 selected CTests pass with zero
failures or skips in 209.59 seconds. There are 528 configured tests;
`-LE reference` excludes 46. All five native World-selection profiles and the
three optional application-constructor/ownership cases are included. The
independent headless Release ALL build also passes. clang-format18 checks
1,405 C/header/selected fragment files, and strict GCC13/Clang18 checks pass
for all 43 affected translation units, 86 checks total.

The new controls cover renderer World attachment and source DK bounding boxes,
logical list replacement, exact WorldAccess failure receipts, Player loading,
appearance and HTTP/ImageIO/RR workers. Full saved-World loading returns at
outer bytecode130; healthy null-screen focus returns before gameplay input337.
Foreign renderer and particle-manager occurrences retain the same World and
Player through BUSY cleanup. A separate current Release generation profile
also reaches that return and completes cleanup under a 300-second process
bound. That bound is not an elapsed-time benchmark.

GCC13 and Clang18 ASan/UBSan runs each pass 13 public headless cases and two
private CPU-wrapper cases, 30 total without failures or skips. Leak detection
is enabled. The wrappers compile the actual Engine/Font/RR source closure
with pinned dependencies and use no SDL/window/graphics context. They exercise
the original-grid pixel hash, concurrent image holds and genuine Engine CPU
construction. These results do not qualify a complete Linux graphical session.

The first complete Windows run exposed three stack overflows in Player action,
active tick and allocation controls. A real debugger trace follows Player
action/travel through movement to the World rain query. Complete nested error
records exhausted the existing 1 MiB native stack. Per-invocation checked heap
workspaces reduce the action/travel stack reservations to 64/288 bytes while
preserving full public diagnostics and source order. The same three unmodified
tests then pass on Windows and both sanitized Linux compilers. No stack-reserve
increase or removed assertion supplies the result.

The [image observer](../tests/reference/client/image_buffer/README.md) separately
matches 524,288 authored original-JAR pixels across two raster families.
Native image processing checks the canonical 262,144-pixel grid against its
original hash. The loopback image-factory control uses 14 GETs, 12 authored
routes and six release barriers. These finite checks do not establish original
HTTP timing, live-service behavior or terrain pixels.

## World selection in the default runtime

The genuine Windows native loop passes empty, populated, sixteen-save scrolling
and double-click save-directory
profiles. It opens the actual RQ from GuiMainMenu, obtains and sorts the real
SaveFormat List, draws and selects its rows, and returns to the exact parent
on Cancel. Held-button entry and trailing keyboard input keep the original
source receiver after synchronous screen publication. Select constructs the
actual `os` controller and enters the retained source World-load call. Version-zero
saves reach the conversion dependency at bytecode 52. Holding an old RQ blocks teardown until its external
occurrence is released; cleanup then completes.

The actual scrollbar drag reaches the lower clamp at 436 and returns to zero
without selecting a row. A second click within the real 250 ms window reaches
the controller/loader failure before LG's later index, clock and drag stores.
The startup owner refuses teardown while the runtime graph holds its lease.
A separate prepared native monitor-failure receipt checks retryable guard
cleanup, active-call refusal and idempotence. No host mutex failure was forced.

The profiles use isolated native APPDATA directories and authored NBT metadata,
including `level.dat_old` fallback. Save and imported-resource hashes remain
unchanged, with no new session lock in these menu/conversion profiles. Their empty and populated 854 by 480 captures
were inspected, along with the bottom-scroll capture. At that checkpoint Create/Rename stopped at `NEW162`/`NEW189`; the current Create World scenario is recorded separately. Delete stopped at
preparation 21 without skipping its earlier source work. See the
[World-selection contract](client/world-selection.md).

The additional existing-save Windows profile supplies version 19132 metadata
and all 289 authored Chunks in real zlib region files. It verifies source
`CLIENT_LOAD_OR_CREATE`/`READY`, all 289 x-major progress-before-block samples,
light drains through false, the final message/maintenance, and the same-App
Player/input publication. Renderer and particle attachment, actual Player
insertion, and view publication now complete. World loading returns at 130;
healthy null-screen/focus handling follows, before the same tick stops at
gameplay input `Minecraft.k:337`. A stored block 57 marker distinguishes the real
file-backed Chunk from generated terrain. Actual loading creates its session
lock; every pre-existing save byte and imported resource remains unchanged.
Foreign retained Loading and SaveFormat failure controls verify that BUSY
cleanup preserves their original owner and child identities.

A separate `--mode generate` Release invocation keeps only the stored marker
Chunk and generates its surroundings through the same complete preparation.
It uses the focused display setup from `--mode load`. A hidden display
opens Pause, whose draw writes level metadata and invalidates the fixture's
save-preservation check. The focused Windows Release run completed all 289
preparation samples, returned World and HUD frames, preserved the stored
marker and existing save bytes, and passed checked cleanup. The optional
generation profile has a longer timeout for Debug builds.

Seven focused headless source tests pass on each of GCC13.3 and Clang18.1.3:
handler construction/read/close, SavedData ordinary/close, source World
construction and regions. Both Linux Debug builds use strict C17 warnings,
ASan, UBSan and leak detection: 14 tests pass without skips. The World case
executes eight constructor scenarios; region controls include live Unix
descriptors and renamed paths, incremental compressed input and retained
malformed-reader cleanup. This is runtime qualification, separate from earlier
syntax checks and from the Windows Display integration.

Three further headless cases per compiler pass after the cache/gravel changes:
diagnostic layout (14 checks), Chunk finishing/cache (3,511) and falling (616).
These six tests also use ASan/UBSan and leak detection. All 24 selected
translation units pass strict GCC/Clang syntax checks, 48 checks total, with
pinned dependency headers and no extra diagnostic suppressions.

The generated-terrain profile exposed a native stack overflow during recursive
gravel updates. A 75-block authored column reproduces it in 0.63 seconds before
the fix. Checked heap diagnostic workspaces preserve synchronous notification
and immediate-tick order; the focused Windows case then passes 616 checks.
The [optional original observer](../tests/reference/world/falling/README.md)
uses the unchanged pinned client JAR and genuine World/SaveHandler constructors.
It independently confirms 38 surviving blocks at Y5..42, 150 scheduled-record
identities, unchanged F/E and unchanged World Random for that exact scenario.
This unusual result follows from source reentry and discarded setter booleans;
the test does not substitute a mass-conserving gravity algorithm.

Cache validation was also measured on the actual source function before its
change. For 289 entries, 5,000 validations improve by 18.5..31.5 times across
strict GCC/Clang O0/O2 probes. The bounded scratch index still validates every
mutable key, Chunk and insertion; it adds no allocation or cached validity flag.
Larger caches retain the existing exact fallback. These microbenchmarks do not
establish an overall client startup speedup.

DateFormat matches all 2,926 JDK17 timestamp vectors on Windows and Linux for
English/en_US, UTC/US Eastern and UTC years 1967..2099. Other locales, zones and
ranges return explicit unsupported errors. The
[observer and input provenance](../tests/reference/platform/date_format/README.md)
record the selected JDKs, historical Eastern transitions and exact UTF16 scope.
These observations qualify the formatter's UTF16 results. Original menu pixels
and gameplay remain unqualified.

The preceding source-loading Windows MSVC Debug ALL build and all 475 selected
CTests pass with
zero failures or skips in 208.25 seconds. This selection includes all five
native UI profiles, the source storage/World controls, the gravel regression
and all three optional application-constructor/ownership cases. There are 521
configured tests; `-LE reference` excludes 46. The independent headless Release
ALL build also passes. Formatting checks 1,379 C/header/selected fragment files.

The preceding World-selection Windows MSVC Debug ALL build passes, followed by all 468 selected CTests
without failures or skips in 197.43 seconds. The selection uses `-LE reference`
and excludes 46 configured reference-label profiles. The four native
World-selection profiles and the corrected startup fingerprint are included.
A separate headless Release ALL build passes with client, sound, audio and
testing disabled. Clang-format18.1.3 checks 1,356 files. Eleven affected
production translation units pass strict GCC13.3/Clang18.1.3 C17 syntax checks
under WSL; those checks are separate from a complete Linux build and suite.
Earlier local and hosted checkpoints below retain their source scopes.

The complete 468-case selection had the optional application-constructor
profiles disabled. Enabling them adds two constructor cases and an inventory
callback-ownership case. All three pass separately in 0.89 seconds after the
diagnostic-only change described below. That is not a complete 471-case rerun.

## Hosted World-selection checkpoint 1334db5

The [exact World-selection run](https://github.com/frankischilling/minecraft-c/actions/runs/40813601193)
is terminal with one failure. Windows passes 440/440 in 243.78 seconds and
Clang passes 461/461 in 370.74 seconds. GCC passes 460/461 in 193.30 seconds.
Formatting passes for 1,356 files. All unique test starts/results match, with
zero skips; every checkout tree matches `1334db5`. The fingerprint regression
passes on all three hosts; `client.startup` passes in both Linux selections.

GCC's sole failure is `client.application_construction_later_owners`: the third
profile reports `MC_CLIENT_DISPLAY_SDL_ERROR` while creating its real Display.
The first Display profile succeeds in that invocation, and refusal cleanup
completes. The log does not contain the captured SDL operation or detail, so
the underlying cause remains undiagnosed. A diagnostic-only follow-up prints
those existing error fields before cleanup, without changing the failure,
assertions or runtime behavior. Its two native Windows constructor profiles
and strict GCC/Clang syntax checks pass. The later hosted result follows below.

## SDL initialization and Xvfb lifetime

The [exact `d71bd94` run](https://github.com/frankischilling/minecraft-c/actions/runs/40815149868)
is terminal with one failure. Windows passes 440/440 in 278.67 seconds and
Clang passes 461/461 in 372.76 seconds. GCC passes 460/461 in 348.97 seconds.
Formatting passes for 1,356 files. Every unique test start has one result,
with zero skips and matching checkout trees. The test-name sets are unchanged
from `1334db5`; all three timing caches restore. The preceding diagnostic-only
run is cancelled by the configured supersession policy.

GCC's sole failure is now `client.display_sdk_transport`. Its native child
fails `SDL_InitSubSystem(SDL_INIT_VIDEO)` in `pending_failure`, before the
pending-event assertions. The supervisor correctly rejects its nonzero exit.
The later-owner case passes in both Linux selections. Neither hosted refusal
retains SDL's underlying error string, so their exact causes remain unrecorded.
The SDK test now prints `SDL_GetError` immediately on failed initialization,
preserving the single call, failure, checks and cleanup.

A bounded private WSL reproduction uses the pinned static SDL3.4.18 library
(`SDL-release-3.4.18-0-g829a65d76`, `SDL_X11_SHARED=OFF`) with the X11 driver and
the same default Xvfb screen. Four processes each repeat actual video init,
hidden-window creation/destruction and video quit up to 200 times. Across four
fresh default servers, three runs fail: six processes report
`x11 not available` at the real SDL init call and one exits on SIGPIPE. One
default run passes; it is retained in the result. Single-process repetition
passes 200 window cycles, and four processes without windows pass 800 init/quit
cycles.

Changing only the Xvfb server argument to `-noreset` passes all 2,400 window
cycles across three fresh servers and twelve processes. Each such server log
contains one keymap initialization block; default logs contain repeated blocks.
X.Org documents that
[`-noreset` prevents reset after the last client disconnects](https://cgit.freedesktop.org/xorg/xserver/tree/doc/Xserver.man.pre?id=ca5ebe3971d8ebcfed00c5ebcd026cdd0ce0c6ba).
These matched runs identify automatic reset as a cause of the reproduced
failure pattern. They do not recover the missing error strings from hosted CI.

Linux CI now keeps that owned Xvfb server alive between clients with
`-screen 0 1280x1024x24 -noreset`. It retains four CTest workers and the complete
suite. The actual SDK transport test passes all 37 checks in the private
sanitized Linux build; a real unsupported-driver refusal confirms the new
diagnostic and still exits with failure. The exact
[`9d83665` hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/40819123976)
then passes all 1,362 selected tests: Windows 440, GCC 461 and Clang 461, with zero
skips and matching checkout trees. Formatting passes for 1,356 files. Both
earlier Linux refusal cases pass and every test name remains in the selection.
This green checkpoint precedes the source World-loading extension; it does not
recover the old missing SDL strings or establish a general CI speedup.

## Default source menu runtime

The preceding Windows MSVC Debug ALL build includes the default client runtime.
All 463 selected CTests pass without failures or skips; `-LE reference`
excludes 45 configured reference-label profiles. A separate headless Release
ALL build passes with client, sound, audio and testing disabled. Formatting
checks 1,341 files.

That 463-case run precedes the diagnostic-site transport correction described
in [status](status.md). The affected runtime translation unit also passes strict
GCC and Clang syntax checks under WSL, and three affected native Windows tests
pass after that correction. The later `de4290b` hosted result is recorded below.

`client.source_menu_loop` constructs the genuine App and startup graph, updates
all nine registered effects with 15 real atlas uploads, advances the Timer and
source menu counters, reaches the one-second FPS path, then dispatches SDL
mouse events to Quit and retires the graph. A prepared `V=5999` control checks
the approved omission of account-session validation at tick6000. The executable
also produces an 854 by 480 PNG through its default entry point. A separate
100-frame, 32-tick run and its capture were inspected. These Windows checks do
not qualify original visual correspondence or a playable session.

The authored-resource upload test covers duplicate effects, repeated tiles,
separate texture IDs, anaglyph, actual GPU readback, preserved GL errors and
unsafe unpack rejection. Four-level mipmap uploads remain unexecuted. Source
events cover mouse-before-keyboard draining and unread tails at a dependency.

Published predecessor `3ec9892` passes [all hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40796960416):
434 Windows, 452 GCC and 452 Clang tests, 1,338 total, without failures or skips.
Formatting passes for 1,325 files; all tested checkout trees match that head.
The runtime has its own later hosted results below. Full source run/PX/shutdown,
World loading, other menu destinations and gameplay remain unfinished.

## Hosted runtime checkpoint de4290b

The [exact `de4290b` run](https://github.com/frankischilling/minecraft-c/actions/runs/40802203908)
is terminal with one failing test. Windows passes 435/435 in 329.63 seconds and
Clang passes 454/454 in 189.45 seconds. GCC passes 453/454 in 339.00 seconds.
Formatting passes for 1,341 files. Each native job has matching unique test
starts/results and zero skips; all four checkout trees match the published head.
The effect-upload and source-event cases pass in both Linux selections.

GCC's sole failure is `client.startup`, before launching the client. The old
`raw_file` guard used one assertion for regular-file type and the 128 MiB bound.
Its log reports neither actual mode nor size. A larger linked artifact is the
size explanation inferred from the completed link and resolved executable path;
the original bytes were not measured. This failure supplies no SDL/GL result.

The current executable fingerprint uses a separate 1 GiB bound and 1 MiB streaming
buffers, checks identity and size across the open/read/close operation, and
retains the receipt's before/after equality assertion. General resource files
remain bounded at 128 MiB and captures at 16 MiB. Failure output now includes the
actual file type, size and bound.

`tools.startup_executable_fingerprint` creates an authored sparse regular file
of 134,217,985 bytes, computes its independent expected SHA256 including a nonzero
tail, and checks the complete hash with bounded Python allocation. It also
checks stable identity, directory and over-limit rejection, and unchanged
resource/PNG limits. The regression reproduces the old guard failure and passes
with the streaming fix on Windows and Linux, normally and under optimized
Python. Its `.exe` filename also reproduces Windows' path/handle execute-bit
difference: path stat infers execute bits from the extension, while descriptor
stat has no filename. Cross-API identity compares file type; full modes still
must remain unchanged within each API. The real Windows executable passes two
independent complete-hash comparisons. No large binary fixture is committed. This correction is included in
the World-selection increment; its later hosted result is recorded above.

## Normal startup through menu initialization

The preceding startup checkpoint's Windows MSVC Debug ALL build passes, including the client, followed
by 460 selected CTests with no failures or skips in 207.15 seconds. The selection
uses `-LE reference`; configured reference-label profiles remain outside it.
Normal and GL-error window cases reach GuiIngame publication, typed statistics
saving, current-screen publication and scaled menu initialization. Startup
returns at `749` and stops before `Minecraft.run` clock `32`. The executable's
default title/inspection loop was separate at that checkpoint.

Nine focused cases cover startup, RenderGlobal, source statistics, File.delete
and MouseHelper CPU behavior. Four additional MouseHelper window runs each pass
91 checks; CPU controls pass 4,225. The fixture transfers real SDL motion into
the retained Display transport before polling and checks exact deltas 7/9.
MouseHelper adds no event pump or FIFO removal. Cleanup controls retain external
Screen, GuiIngame and menu-particle descendants while checking App dependencies.

Formatting passes for 1,325 files. The separate Release ALL build with client,
sound, audio and testing disabled also passes. Current original menu/visual and
Linux startup qualification remain unfinished. The failed `8288290` hosted run
and its two test-source corrections are recorded in [status](status.md).

## Resource worker and source menu integration

The earlier resource-worker checkpoint builds ALL on Windows MSVC Debug and
passes 460 selected CTests without failures or skips:

```powershell
ctest --test-dir build-client-startup-20261027b -C Debug -LE reference --parallel 4 --output-on-failure
```

This selection excludes the configured reference-label profiles. It includes
actual startup windows through resource-thread construction, `U676`, worker
start and the `Post startup` GL diagnostic. GuiIngame caller allocation at `697`
remains unconnected. Both normal and injected GL-error paths pass, along with
RenderGlobal device behavior and retained startup failures. Windows startup
controls isolate APPDATA while preserving the real native home. The default
executable still uses its title/inspection loop.

The selection includes six [resource-worker](client/resource-download.md) cases,
including a real loopback HTTP peer, and seven [source-menu](client/source-screens.md)
cases. Four separately observed original constructor scenarios retain their
finite scope; they do not verify the complete original worker or menu behavior.
The formatter checks 1,319 C/header/fragment files. A separate Release ALL build
passes with client, sound, audio and testing disabled; no dedicated-server runtime
result follows from that build. Current Linux qualification remains separate.

CI retains four test workers and its complete existing suites. It caches CTest
timing estimates by platform/compiler so later runs can start long tests early.
GCC restores these estimates in the `3ec9892` hosted run and starts long cases
early. Its test step takes189.20 seconds versus253.61 seconds in the preceding
cold run; source and cloud differences prevent a causal speedup claim.

<a id="current-public-runtime-integration"></a>

## Current client runtime integration

Hosted baseline `5d61f89` passes [all four jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40746811719):
410 Windows, 427 GCC and 427 Clang cases, 1,264 total, without failure or skip.
The later focused startup results below retain a separate source scope.

Earlier `6249a64` passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40692181754):
407 Windows, 423 GCC and 423 Clang cases, 1,253 total.

Earlier checkpoint `37dc83f` passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40544932686).
The audited logs contain 1,127 unique Start/Passed pairs: 367 Windows, 380 GCC
and 380 Clang cases, with no skips or failures. All 1,115 cases from `e8fcb3a`
remain; each compiler adds four resource-observer checks. All four actual
checkouts use `5b671b26e8d5922b41e61423a569249c4868b76e`, whose complete tree is
`fdda932e6f3578c1ec37cde5d0762cbc2601a3ed`, equal to the named checkpoint.
Independent readback rehashes the raw logs and source archive and verifies all
2,027 archived blobs against that tree. Formatting covers 1,027 C/header files.
Controller mirrors and 556 positive/2,011 negative lifecycle controls pass on
every compiler platform.

The observer option compiles both probes and runs four asset-independent Python
protocol/admission tests. The existing constructor, array, SoundManager, loading,
source-rendering and ZIP controls remain; Linux also retains the font,
floating-point and later-owner graphics cases. These are hosted public/native
and enabled JDK checks. Supplied-original profiles stay opt-in, and later
startup source proposals are outside this checkpoint. The earlier native
producer and retained original result keep their separate scope below.

The startup/resource increment has separate focused local qualification: 48
logical checks per compiler, comprising 47 CTests and the direct later-owner
regression. Each passes 774 constructor checks and 196,715 array/class checks.
The Linux profiles use ASan, UBSan and leak detection. Windows precedes the
POSIX-only unused-parameter annotation; both Linux profiles use that correction.
This selected scope is not a new complete local suite or an original-game run.
Normal startup adoption, physical input, World entry and gameplay remain unfinished.

The preceding published `4a6b805` [hosted checkpoint](https://github.com/frankischilling/minecraft-c/actions/runs/40464703757)
passed 1,055 public/JDK cases: 345 Windows and 355 per Linux compiler. All four
checkout trees matched `c3c7e45cb8b9b94d86078cea1dd8ac41289c0315`; its formatting
scope was 936 C/header files. The `37dc83f` hosted run retains every one of those cases.

## Normal startup owner qualification

### Startup scene construction and typed Settings save

The current local increment builds the native client and passes 24 selected
Windows CTests. Six cases belong to source snapshot `ff886a21`; eighteen belong
to `5f0bf5d0`. The latter changes only the RenderGlobal device control and four
current input maps. Production C/headers, CMake, flags and all other tests are
byte-identical. Earlier successful cases retain their original scope and were
not rerun to change labels. All 24 exact names/JUnits, process results and
current/historical evidence closures received independent read-only review.

The selection covers typed Writer and Settings save, normal and real-GL-error
Sessions, GuiIngame/RenderGlobal CPU construction, RenderGlobal device behavior,
four startup allocation bounds, Settings compatibility/actions/sound,
DataOutputStream/Stats and App ownership. Windows retains the default 1 MiB
stack, strict C17/floating-point settings, actual link maps and the unchanged
265-product SDL cohort, including 38 driver objects. Source, tools, original
inputs, imported resources and configured products remain fixed through each
admitted run.

| Actual native control | Checks and reached behavior |
| --- | --- |
| Typed FileWriter | 582; same FOS/File identity, source/native close distinction, quota/BUSY restoration and error precedence |
| Typed Settings save | 202; two saves, exact 25-line canonical-stream readback, shorter truncation and reload |
| Normal Session | 181; sound bind488, nine registrations, actual n625/g628/viewport641 and dn657/j660; next unexecuted NEWcz664 |
| RenderGlobal device | 16,723; actual triangle records/XYZ copies, sticky error, independent namespaces and full retryable cleanup |

Five genuine earlier build/runtime failures remain preserved: missing source
declarations/include path, device OpenGL linkage, a wrong physical-close count,
native-status loss at the new Writer adapter and wrong quad counts in the device
control. Corrections retain the core Writer and original authority. The final
device test checks six emitted triangle vertices per logical quad and the
original `[0,1,2,0,2,3]` copied-position order; disabled attribute slots are not
given invented equality.

Clang 18 passes 41 selected cases on production snapshot `ff886a21`: Writer and
Settings save first, 32 further CPU cases, then seven actual-device cases under
an owned authenticated Xvfb. ASan, UBSan and leak detection are enabled. Product,
SDK, source, tool, dependency, imported-resource and real-HOME guards close
without change. The later Windows device-test-only successor is outside this
selection. GCC qualification remains separate.

These selected cohorts are not a complete local/hosted suite. They execute no
original JVM/game, establish no original pixels or star/trigonometric
correspondence, and do not cover Linux default-directory/Session startup,
World entry, input/frame/tick scheduling or gameplay. The default executable
still uses title/fixed-camera inspection. The next ordinary startup child is
the resource download thread; GuiIngame caller publication and menus follow it.

### Startup tail through GL diagnostics

The earlier focused startup-tail source builds the client and passes 47 selected
Windows cases without failure or skip. Nine Core output cases retain their
separate preceding Windows test-header source. Clang 18 and GCC 13 each pass
53 selected cases: 41 CPU/protocol and twelve real-device cases, with ASan,
UBSan and leak detection. These are selected runs, not complete local suites.

Fresh Windows normal and real-GL-error Session profiles pass 103 and 109
checks. They reach Controllers.create383, diagnostic397, GL setup through460
and diagnostic466. The last App publication is C380 and the next unexecuted
operation is cx470. Output checks use the real System.out/PrintStream pipeline;
the nonzero diagnostic does not consume an extra GL error. Physical nonempty
Controller mapping remains the SDK Native12 frontier. Official SDL HIDAPI and
virtual joystick drivers are enabled for the actual driver-backed controls.

Source, tools, dependency inputs and configured products retain their recorded
before/after checks. Windows keeps the default 1 MiB executable stacks. Linux
device cases use owned Xvfb contexts. Linux default-directory/Session startup,
original/JVM observations, a complete local test suite and playable World entry
are not covered. A separate Release headless build completes all 372 build
steps and links `mc_region_inspect` with `MC_BUILD_CLIENT`,
`MC_BUILD_CLIENT_SOUND`, `MC_BUILD_CLIENT_AUDIO` and `BUILD_TESTING` disabled.
No runtime tests ran in that graph; utility linkage does not qualify server
behavior.

Published `6249a64` separately passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40692181754):
407 Windows, 423 GCC and 423 Clang cases, 1,253 total. That published suite does
not include this later startup-tail source.

### Earlier scoped results

The [source OutputStream encoder](reference/source-encoder.md) has a separate
target-only qualification: fifteen selected cases pass on each MSVC, Clang 18
and GCC 13 build, 45 executions total. Each new contract case passes 91 checks.
Actual inventories contain 354/356/356 cases; those inventory counts are not
pass counts. All selected cases run without failure or skip, Linux sanitizers
remain enabled, and link maps exclude a second Writer archive object. This
headless scope does not claim a full client or System.out implementation.

Checkpoint `671c003` passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40639702371).
Actual job logs contain 398 Windows, 414 GCC and 414 Clang Start/Passed pairs:
1,226 total, with no failure, skip or disabled case. Formatting checks 1,164
files. Early input preflight checks 4,085 entries covering 2,209 distinct files
on each native job before configuration; the native tests remain enabled.
This checkpoint fixes the Font test's terminal lookup-metadata cleanup.

The newer startup composition contains 2,247 files. Its initial full Windows
build completes 1,587 steps and links the client. New statistics admission and
null-Z controls pass 170 and 65 checks. The genuine Session window profile
passes 92 checks through statistics publication/callback, actual logo caller,
keyboard/mouse creation and App.C380, then stops at Controllers383. It starts
one real read worker and performs no startup join. The callback keeps its App
alive until the actual Registry-owned occurrence retires. This process belongs
to the initial source, before two later strict-warning corrections.

The first correction explicitly initializes the appended statistics-error
pointer, satisfying Clang's missing-field diagnostic. The Windows incremental
refresh recompiles one owner translation unit and relinks thirteen dependent
executables. The corrected source passes the foreign-ready admission profile
(78 checks), default/shared-Font failure profiles (82,137/82,142), five prepared
logo modes (419 total), nineteen selected CPU CTests and two cursor cases
(65/6,169). Across the two retained source phases, 26 actual CTests and two
direct window profiles pass. All 327 built executables retain the default
1 MiB stack; 758 owned C recipe groups retain strict C17 diagnostics/FP.

Clang 18 builds the client and passes 56 selected CPU CTests plus six real
graphics cases under ASan, UBSan and leak detection on that first correction.
The authenticated Xvfb display is verified by `xdpyinfo`; its supported abstract
Unix transport does not require a filesystem socket. Two WorldInfo controllers
copy C/header inputs for binding checks and execute the actual sanitized CMake
binaries. Those copied inputs are recorded separately from build products;
they are not standalone native compilations.

GCC 13 subsequently detects a signed/unsigned intermediate in the input trace
assignment. Splitting the two exact constant-380 stores preserves runtime and
ABI behavior. Its four-leaf source/metadata successor has current preflight
4,219 entries/2,246 distinct files. The same GCC graph completes its remaining
802 build steps, links the client and passes 56 CPU plus six authenticated
graphics cases. All 2,608 products remain unchanged through execution and
Xvfb retires normally. The minimal Clang refresh recompiles one input unit,
updates its archive and relinks two tests. All six affected startup, MouseHelper
and SDK queue/icon cases pass. A matching minimal Windows refresh passes the
genuine 92-check Session window profile again. These runs are justified by the
changed trace unit; the earlier full selections are not repeated. Earlier
passing products keep their original source
bindings. Windows default-directory/Session coverage does not credit a POSIX
home-directory or original visual-parity profile.

The corrected `bd8d7f1` [hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/40635329070)
passes Windows and formatting, and each Linux compiler passes 413 of 414 cases.
The Font child now executes but stops at its final Engine release assertion:
the test retained lookup policy metadata after retiring its pending call.
Its BUSY refusal is correct. Explicit terminal metadata cleanup fixes the test;
all 625 checks and eleven ordered rows pass on Clang/GCC with empty ASan/UBSan/
leak output. The original failed executable, assertion and leak report remain
retained. Production Font/Engine behavior is unchanged. Capture rejection now
includes bounded stdout/stderr tails from the same process. A current-input
preflight precedes native configuration in CI and leaves the full suite enabled.

The later `cd346b0` [hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/40632949338)
builds both Linux clients. Each compiler passes 406 of 414 cases; the eight
failures are current-source binding checks in App-owner, Biped and source
rendering controls. Windows stops at RenderManager's flexible-array declaration
under the older hosted MSVC C4200 diagnostic. Formatting passes. The scoped type
guard preserves the declaration and layout; all five affected C files compile
under installed MSVC with the existing C17, warning/error and strict-FP flags.
Refreshed bindings describe the current test inputs without relabeling older
native products or original captures. The later `671c003` result above passes.

Published `f37a96f` [passes all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40599463192):
386 Windows, 401 GCC and 401 Clang cases, 1,188 total, with no failures or skips.
The formatter checks 1,115 selected files. Exact-head checkout and complete
Start/finish inventories are verified from the actual job logs. The Linux
transport case passes on both compilers with sanitizer checks enabled.

The published `33c777c` [hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/40589053675)
fails separately from the focused local results below. Windows stops while
compiling the event allocator: older MSVC treats its C17 flexible array as warning
C4200 under `/WX`. Both Linux compilers pass 400 of 401 CTests, with only
`client.display_sdk_transport` failing. Formatting passes.

A fresh Clang 18 diagnostic reproduces 150,060 leaked bytes in 2,736 Xlib
allocations when SDL dynamically loads and unloads X11. An isolated final
`SDL_Quit` probe still reports those allocations. Using SDL's supported
`SDL_X11_SHARED=OFF` option instead makes X11 an ordinary linked dependency;
the unchanged original transport test exits zero after all 37 checks, with empty
stderr and ASan, UBSan and leak detection enabled. This is one focused Linux
result, not a complete corrected CI matrix. Three affected translation units
compile with the scoped flexible-array compatibility guard on installed MSVC
14.51; the later hosted VS2022 build and tests also pass. The SDK driver includes
bounded stdout/stderr tails when it rejects a failed child.

The later EntityRenderer/RenderManager/loading composition has eight selected
Windows CPU/protocol case results, including 1,673 RenderManager checks. Its
test successor preserves the actual cold Item-first initialization failure and
uses genuine Block-first and Statistics-first entry for successful construction.
Production initialization does not prewarm a Registry to avoid that failure.
The separate Minecraft textured-rectangle CPU helper passes 146 checks for
wrapped coordinates, binary32 UV conversion and retained failure prefixes.

Real Windows graphical coverage adds nineteen loading-draw modes (888 checks)
and nine normal-startup profiles (twelve actual Apps, 173,090 checks). Default
and shared-Font startup reach the explicit offset-324 boundary. The startup
fixture uses the import root for SDK resources and its real `jar/` child for
class resources, retaining both providers through their dependent owners.
One reader correction admits the already captured UTF16 directory trace; the
default native child is not rerun. Imported assets remain private. These runs
do not execute the original game or prove original visual parity.

The separate prepared startup-logo callee passes five real Windows modes:
success (102 checks), null Settings, null Engine, initial FP refusal and FP
refusal after the actual clear (78 each), 414 total. The real coordinator first
stops at offset 324. The control verifies two actual draws, resource/literal
identity, viewport/alpha/swap, reentry refusal and complete outer retirement.
The initial cleanup-harness failure remains retained; its correction invokes
the existing held-item retirement API before RenderManager class retirement.
The public driver's later source scan excludes private/build trees and uses
the existing default-directory opt-in. Its unchanged result admission reads
the same five complete captures without rerunning native children. Normal
startup adoption, Linux graphical execution and original visual parity remain
outside this result.

A combined 2,198-file source builds the actual client and passes 29 selected
cases on each Clang 18/GCC 13 profile, with strict C17/FP and ASan/UBSan/leaks.
Those tests combine twenty File/Logger/output/SaveHandler controls, the eight
renderer/startup CPU/protocol cases and the rectangle helper. A separate
headless configuration with testing disabled contains zero test targets.
This source snapshot predates the later metadata/session and logo additions;
its result is not a full-suite or current-window qualification.

The later [SaveHandler read cohort](world/save-handler.md) passes a 27-case scope
per compiler. Windows combines 26 original passing rows with the corrected
affected handler case; each Linux compiler runs all 27 on the final source.
Only the old assertions that metadata/session methods were unfinished changed.
The real new read/close controls pass 257/283 checks. Existing NBT/Info and
File/Writer/Store regressions remain enabled. These scopes do not establish
World entry, complete persistence or gameplay.

The earlier [normal startup owner](client/normal-startup.md) cohort contains
2,144 files. All three native compilers build ALL and the graphical
client. Windows MSVC Debug passes 25 selected CTests plus 42 disjoint regression
cases, for 67 distinct cases. Clang 18 passes 39 selected cases plus 42 regression
cases with seven deliberate overlaps, for 81 executions and 74 distinct cases.
GCC 13 passes the same 39 plus 42 cases, also with seven overlaps and 74 distinct
cases. None failed or skipped on any compiler. The full configured inventories contain 382 Windows and 384 Linux names;
those inventory sizes are not full-suite pass counts.

All 699 owned-C recipe variants compile on each Linux compiler. Linux uses the
existing C17 warnings, strict floating-point policy, ASan, UBSan and leak
detection. Windows retains its strict C17 warning policy and the default
1 MiB reserve/4 KiB commit in all 306 built executables. The Linux ELF stack
policy and 8 MiB process limit remain unchanged. Source, tools, dependency input
trees and complete configured product maps are checked through runtime.

This selected scope covers save-format ownership, streaming NBT input,
file attributes, Settings construction, SDK queues/icons, the CPU startup
boundary and retained constructor/resource regressions. The CPU startup case
stops before default-directory and device effects. Source assertions and named
failure frontiers remain separate from successful full application startup.

A later real Windows `window-default-directory` process exited zero with 166
authored checks. The supplied resource/SDK import and byte-identical resource
view passed their separate input checks. The process reached the declared
EntityRenderer frontier and completed its ownership assertions. The aggregate
runner stopped on its post-process capacity guard before admitting that mode;
its output grammar also omitted the real achievement and recipe banners.
Six further window modes remain unrun. The retained partial attempt is not a
qualified seven-mode matrix, an original run, World entry or gameplay evidence.


## Resource observer producer and later admission policy

The retained y producer snapshot has fresh Windows MSVC Debug, Clang 18 and
GCC 13 ALL builds. Each compiler passes six selected CTests and eleven fresh
native-only observations: seven color profiles and four real-Display texture
profiles. Clang/GCC use ASan, UBSan and leak detection; Windows executables keep
the default 1 MiB/4 KiB stack. Source, concrete inputs and complete configured
product maps remain unchanged through those runs. This is not a full local suite.

One actual Windows JDK17 CPU default attempt is separately admitted read-only
against the unchanged native producer. The seven water/cache/grass/foliage/
missing/clamp/blur rows match complete arrays, cache identity and selected state.
Independent review rechecks the actual original capture and helper/Code origins,
all 31 hosted JDK origins, source/input pins and closed native product gate.
The initial failed report remains a failure. Six byte-proved JDK class additions
and exact unpadded/three-space library tags resolve the reader's missing proof
and transport refusal; they do not rerun or replace the original producer.

The publication source map and Python/metadata policy are later than that native
producer. Their normal/-O parser controls require no JDK, JAR or private logs;
read-only default admission preserves the old producer and new policy roles.
Only the observer package's own provenance is rebound. Prior producer,
helper-compilation, failed-attempt and successful-review receipts stay immutable.

At `37dc83f`, `MC_ENABLE_RESOURCE_LOOKUP_OBSERVERS=ON` compiles both probes and
passes four public tests on each compiler: `tools.lookup_observation_normal`,
`tools.lookup_observation_optimized`, `tools.lookup_observation_admission_normal`
and `tools.lookup_observation_admission_optimized`. Existing public JDK checks
stay enabled; supplied-original options stay off and no private resources are
required by those four checks. This hosted run is not a new complete local
producer matrix or original comparison. It adds no original ZIP/static/GL,
normal startup, World entry or gameplay result.
See [resource lookup observations](client/render-engine.md#resource-lookup-observations).

## Preceding combined local cohort

The preceding ordered Timer, Minecraft class/worker, RenderEngine, Biped and
World/Player cohort passed 1,163 local CTests: 393 Windows MSVC Debug cases and
385 cases on each Clang18/GCC13 Debug build with ASan, UBSan and leak detection.
Every preceding 389/381/381 case remained enabled. None failed, skipped, was
disabled or remained unrun. Four new public cases per compiler cover ordered
Timer construction and native application-owner contracts/driver controls.

The frozen cohort contained 1,885 files and 1,643 non-Markdown inputs. All 936
C/header files and the separate shared-model trace include file passed clang-format
18.1.3. Before execution, 388 current source/helper fingerprints and twenty-three
original class/Code families verified. Source, configured artifacts, runtime
libraries, symbols and compiler/link configuration remained unchanged. Each Linux
profile bound 1,844 product/configuration files and 338 targets, including actual
extensionless executables and built objects. All 283 Windows primary executables
retained their default 1 MiB stack. Subsequent documentation updates preserve
non-Markdown inputs and pinned reference text.

All three profiles enabled the graphical client, display tests, sound and audio.
They exercised real OpenGL startup, title and World inspection. Each Linux
compiler also closed separate imported-resource title and fresh seed23 captures.
Four authenticated abstract-local Xvfb servers terminate cleanly. Actual Display
identity is Mesa llvmpipe OpenGL4.5 core. Compilation recipes instrument all 42
FreeType units and 599 strict project C17 units per Linux compiler. The 833
FreeType source files match the pinned official archive before and after use.

Fresh Windows production-client and headless ALL builds also passed with tests
and Java/Python package discovery disabled. The headless graph excludes font,
display and audio dependency targets. Its production-client companion disables
optional sound/audio; the complete test matrix independently enables both.
Those local checks are separate from both hosted checkpoints above.

Independent readback verifies 230 ordinary and 256 allocation checks for the
singleplayer controller on each compiler. Each native target matches twenty
unchanged-original records. Windows runs a fresh original comparison through
the public wrapper; Linux native comparisons retain their Windows-original
observation scope. The existing World Entity, weather, spawn/reset and camera
capture audits also pass without changing their declared scenarios.

Each preceding combined compiler product passes 132,659 Lava checks. Fresh unchanged-original
CPU execution on Windows and Linux matches all 348 array, RGBA and Math records
across 23 cases and 31 animation calls. This exercises the CPU constructor and
animation body; that profile did not include application publication, texture
registration or GPU upload.

LocalPlayer NBT passes 490 checks, coordinate ownership passes 110, the selected
diagnostic union passes nine and World Player publication passes 169. A fresh
Windows original run matches 33 cases and 1,302 normal tag nodes. Both current
Linux executables match those unchanged retained Windows observations through
the strict receipt comparator. Three LastPlayed values have separate clock
brackets. The distinct wake93 prefix contains 37 records, including 33 tag nodes;
native full-wake parity remains unfinished. These results include the actual
first-Player metadata save and saved Info.Player load/publication paths. They do
not establish a gameplay save/reload session.

Normal application Player/view publication, complete controller/World entry,
World time/block scheduling, physical input, dynamic rendering and the playable
frontend remain unfinished. The scoped method comparisons below describe their
supported operations and remaining descendants.

## Ordered Timer and Minecraft class/worker integration

The preceding combined local products pass 1,267 Timer-constructor checks, preserving the
existing supplied-clock API and arithmetic regression. Actual render partial
`c` remains distinct from accumulator `e`. Source wall25/g28 precedes native
nanotime32/h39, including its late floating-point prerequisite. A failed
candidate remains inspectable and cannot retry. Earlier isolated qualification
retains eight fresh original constructors/all ten fields on each host, with
independent clock windows rather than an invented exact raw nanoTime sample.
See [Timer](client/timer.md).

Each compiler passes 225 Minecraft class/worker contracts and 70 driver controls
normally and with Python optimization. The source initializer owns its real
10 MiB byte array and distinct 512-entry long arrays. Actual J/o use one atomic
location each. A genuine joinable native kg worker captures that same App and
preserves its long sleep, interrupt and source-stop behavior. Native cancellation
joins without storing J=false. Each current Linux product matches five fresh
unchanged-original class/worker rows. Windows retains the qualified original
observations and matching current native five-row profile.

The original observer prepares the actual concrete kq with Unsafe, executes the
real Minecraft initializer and creates genuine kg workers. It runs neither the
Minecraft nor kq instance constructor. Its original abstract-Minecraft allocation
failure is retained; the observer-only correction selects the actual concrete
subclass and binds its complete class/Code and origin. This changed no C body.
See [class activation and worker ownership](client/application-owner.md).

The combined freeze initially found one stale transitive Timer-header fingerprint
in the new application reference metadata. Only that current leaf was updated
before compilation. All native suites and post-suite semantic readers then
passed without a runtime correction. The separate older RenderEngine/Biped
qualification failures below retain their original checkpoint scope.

## RenderEngine and Biped integration

The combined products each pass 8,333 RenderEngine CPU checks, 223 real-context
texture checks and 55 separate source/device trace checks. Nineteen controller
controls pass normally and with Python optimization. Fresh unchanged-original
CPU execution matches every one of the 4,096 ARGB pixels and ten glyph metrics
on each actual host. Windows additionally matches ten original compatibility-GL
generation, parameter, cache, device and transfer rows. Linux runs no original
GL profile. See [RenderEngine](client/render-engine.md) for build options,
ownership and remaining pack/String/mipmap/GL_CLAMP boundaries.

Each Biped product passes 4,381 checks and 435 allocation prefixes. Its bounded
driver passes 128 controls normally and with Python optimization. Fresh original
execution matches all 838 constructor/alias/continuation records on each host.
The shared model graph is compiled once; the standalone Biped is distinct from
Notice's model. The existing Notice APIs and default-Random continuation retain
their earlier behaviour. See [Biped construction](client/biped-construction.md).

The preceding RenderEngine/Biped suites passed without a runtime correction. A Windows audit
stopped before tests because it counted EXE plus PDB as two primary executables;
the corrected audit selects one EXE and retains both artifacts. The same graph
then completed, without reconfiguration or rebuilding. Raw post-suite audits
also retain their two obsolete receipt-layout failures: one used host mirror
copy time, another expected an old combined phase list. Both now read the actual
terminal phase receipts. No source, native capture, original record or game
field was rewritten to make an audit pass.

Those local suites did not cover App.p/App.x publication or normal bootstrap.
The later standalone-constructor checks include App.x publication; App.p adoption,
normal bootstrap, model animation and gameplay remain unfinished. These finite
methods and actual frontend scenes do not establish a connected playable session.

## Lava animation and LocalPlayer NBT integration

The corrected native contracts assert all four Living Short getter sites: 4, 29, 39 and 49 in `ls.a(Lnu;)V`. Review found that DeathTime/AttackTime wrong-tag diagnostics pointed at the later field stores 42/52. A fresh native reproduction failed on those two sites before correction and passes afterward. Four native assertions and three added comparator controls retain the correction; the comparator now passes 31 controls normally and under Python optimization. This changes diagnostic locations, without moving source field stores or changing tag values.

`client.lava_animation` runs the native constructor and CPU animation contracts.
Its driver controls run normally and under Python optimization.
`MC_ENABLE_LAVA_ANIMATION_REFERENCE_TESTS` adds `reference.lava_animation` with
the supplied client JAR and explicit matching JDK17 tools. The actual original
profile is CPU-only and checks its class origins and initialization boundaries.
See the [reference package](../tests/reference/client/lava_animation/README.md).

`entity.player_nbt`, `entity.player_nbt_coordinates` and
`entity.player_nbt_errors` cover the concrete read/write hooks, coordinate
ownership and complete selected child diagnostics. Their native, original-driver
and comparator controls run normally and under Python optimization without
requiring a supplied archive.

`MC_ENABLE_PLAYER_NBT_REFERENCE_TESTS` adds the Windows-only
`reference.player_nbt`. It starts fresh native and original observations and
compares complete captured receipts. Configure the supplied client JAR, the
pinned support-library directory and native-library directory through the
existing `MC_REFERENCE_CLIENT_*` options. Linux comparisons use explicit
exact-hash mappings for retained original input locations; native executable
paths and raw captures remain unchanged. See [LocalPlayer NBT](entity/player-nbt.md)
and its [reproduction guide](../tests/reference/entity/player_nbt/README.md).

## Singleplayer controller integration

`client.singleplayer_controller` exercises the canonical constructor and selected
World-entry methods on actual App, World and LocalPlayer owners. The allocation
variant checks retained failures, aliases and allocation-free clear/retirement.
Together they pass 230 and 256 checks. The parser/process controls run normally
and with Python optimization; twenty-one controls reject incomplete or changed
process evidence and malformed records.

`MC_ENABLE_SINGLEPLAYER_CONTROLLER_REFERENCE_TESTS` adds the Windows-only
`reference.singleplayer_controller`. It starts a fresh native observer, requires
its complete process receipt and unchanged executable, then compares its twenty
records with actual unchanged-original execution. The original cohort contains
twenty classes, 736 methods and 731 Code bodies. Its records cover fourteen
completed observations and six interrupted factory prefixes. Original archive,
class origins, runtime/helper inputs and generated helper bytes are checked
before and after execution. The original does not return failed allocated
Players; their retained native prefixes are checked separately.

The controller reloads the current Session for each Player factory call,
allocates LocalPlayer before argument reads and stores only yaw during its
preparation hook. The two empty hooks are actual reference bodies. Application
publication, controller updates, mining and item use remain unfinished. See the
[controller contract](client/singleplayer-controller.md).

## Player spawn/reset integration

`entity.player_spawn_reset` runs genuine LocalPlayer spawn/reset and inherited
base-body cases. `entity.player_spawn_allocation` exercises retained failure
prefixes with the real descendants. `entity.position` executes the 36 raw-input
position vectors and requires native completion; its default route does not
supply an original numerical oracle. The reset and position parser/process
controls run normally and with Python optimization.

The isolated coherent MSVC and sanitized Clang/GCC qualifications pass 270 reset
and 273 allocation checks, 42 reset records and 36 position vectors. The old
position body differs from the unchanged original in eight two-NaN cases on
MSVC and Clang; the shared arithmetic correction matches all 36 on each compiler.
Linux native comparisons use the retained Windows-original observations and
do not claim execution of the original application on Linux.

On Windows, `MC_ENABLE_PLAYER_SPAWN_REFERENCE_TESTS` and
`MC_ENABLE_POSITION_REFERENCE_TESTS` add `reference.player_spawn_reset` and
`reference.entity_position`. Each starts a fresh native process, validates its
exit, bounded streams, executable fingerprints and positive marker, then passes
that exact stdout and process receipt to the unchanged-original comparison.
The reset comparison covers 34 completed calls and eight interrupted prefixes.
Both modes verify original inputs and helper products before/after execution.
See [spawn/reset](entity/player-spawn-reset.md) and the
[reference guide](../tests/reference/entity/spawn_reset/README.md).

## World Entity update integration

`world.entity_tick` exercises the actual client Entity/TileEntity pass on real
World, Store, Registry and Chunk owners. The isolated MSVC Debug and sanitized
Clang/GCC qualification passes 881 native checks per compiler, including 32
World-to-Player updates, Item updates, live removal callbacks, iterator failures,
Piston/Spawner state and retained riding actors. `world.entity_tick_abi` checks
the public layout contract. The normal and optimized controller controls require
completed native execution and retain capture failures.

`MC_ENABLE_WORLD_ENTITY_TICK_REFERENCE_TESTS` enables
`reference.world_entity_tick`. The untouched original CPU harness compares 54
ordered records: 37 states and 17 events. This covers the declared CLIENT GAME
owners and source prefixes. Server-owner admission, mob construction, the later
World time/block scheduler and application ticking have separate limits.
These isolated results do not establish a newer full combined matrix. See
[World Entity updates](world/entity-update.md) and the
[reference driver](../tests/reference/world/entity_tick/run.py).

## Weather method integration

`world.weather` exercises the client weather descendant with real World,
WorldInfo, provider and Random owners. Its isolated MSVC Debug and sanitized
Clang/GCC runs pass 473 native checks and the unchanged 8,565-check WorldInfo
regression. Eight controller controls run normally and under Python optimization;
the existing statistics capture controls cover the shared subprocess helper.

`MC_ENABLE_WEATHER_REFERENCE_TESTS` adds `reference.world_weather`. Its 68 exact
original records contain four completed Overworld initialization states and
64 weather observations: 58 method returns and six interrupted prefixes. Three
returning no-sky cases use the genuine failed native Nether constructor prefix;
they establish the weather early return while leaving construction failed at
PC403. They do not establish completed Nether generation. The enclosing World
tick and dedicated-server weather entry remain unfinished. See
[weather](world/weather.md) for the full source and finite qualification scope.

## First-person camera integration

The subsequent camera integration passes 34 selected Windows Debug CTests and
26 cases on each fresh sanitized Clang/GCC Debug build with leak detection.
Its tested cohort has 1,702 files and 863 formatted C/header files. All matching
targets rebuild; the selected Windows cases include the actual client
executable, startup, three World inspection captures, GPU drawing and the
unchanged-original GL comparison. Source inventories and configured products
stay unchanged across each selected suite. These 86 selected cases are separate
from the earlier full matrix below.

The native camera has 438 checks; sixteen genuine saved-Item callback cases have
1,198 checks. Late App/Settings/World reads, reached FP failures and hold limits
retain their source prefixes. The original Windows profile compares 42 baseline
matrices and ten callback prefix matrices under its declared `2e-6` coefficient
policy. It does not qualify full EntityRenderer construction, source fog/clear,
portal clock, third-person, normal App h/i publication or a playable frontend.
See [the camera contract](client/first-person.md) and its
[reproduction guide](../tests/reference/client/camera/README.md).

## Earlier water, Item and Player checkpoint

At published checkpoint `100adbe`, the combined water animation, Item pickup/tick,
active Player and pickup-particle source passes 952 local CTests: 332 Windows
MSVC Debug cases and 310 cases on each
fresh Clang 18/GCC 13 Debug build with ASan, UBSan and leak detection. Every case
from the previous 307/286/286 matrix remains enabled. No case failed, skipped,
was disabled or remained unrun. Windows includes actual OpenGL startup and World
inspection; the local Linux profiles are headless. Hosted public/JDK results are
tracked separately from these local checks.

The frozen build cohort contains 1,700 files and 1,476 non-Markdown inputs. All
859 project C/header files pass clang-format 18.1.3. Before execution, 157 current
native/helper fingerprints and eleven original class/Code metadata families
verify. Source inventories and bytes match before/after each suite. Actual Debug
target artifacts, copied runtime libraries, PDBs and compiler/link configuration
are also unchanged across each suite. All configured Windows executables retain
their default 1 MiB stack. Retained native captures and the new water, particle
and Item original records verify independently after execution.

The earlier particle integration passed 37 selected Windows tests before Item
tick import. Its 854-file format check and the isolated module qualifications
below remain dated evidence; they are not additional full-suite cases.

The first combined build stopped at an old Minecart enum-count assertion. The
existing selectors 22..26 retain their values; client xw/em append 27/28 and COUNT
is 29. The corrected assertion and class tests pass their two focused cases,
followed by the complete 37-case selected pass. This compiler assertion failure
is retained separately from runtime test results.

The preintegration module qualifications use their own coherent source and
products. Their counts do not add up to a new full-suite total:

| Operation | Scoped evidence |
| --- | --- |
| Pickup particle constructors/tick and CPU effect manager | 4,571 native checks; the paired original run passes 4,592 checks and 71 exact records |
| Effect-manager ownership and Lists | 12,095 native checks |
| Complete-App pickup notification and Item lifetime | 82 native checks |
| Active Player bodies and allocation lifetime | 678 active checks and 247 allocator checks |
| Input arithmetic/admission | 1,222 native checks |
| Active animation atan 2 | 8,676 separate JDK results |
| Water CPU animation | 103,098 native checks, with the separate exact original array/RGBA comparison |
| Item tick | 1,089 native checks and 70 exact original records across 37 states: 33 complete calls and four prefixes |

The CPU particle and water comparisons run on the qualified Windows and Linux
products. The original active-App profile retains its Windows LWJGL scope.
Particle drawing, normal RenderEngine startup, fog, the World Entity loop and
a playable client remain unfinished. [Item ticking](entity/item-tick.md) now
executes its concrete body; its three isolated profiles predate the current
combined matrix.

`entity.pickup_particles`, `client.effect_renderer` and
`client.player_pickup_particles` use authored native owners. The optional
`MC_ENABLE_PARTICLE_REFERENCE_TESTS` enables `reference.pickup_particles` with
the verified client JAR, pinned support archives and matching JDK17 tools.
Its controller checks the full 71-record order, class/Code pins, actual runtime
origins, helper inventory and before/after inputs/products. Native and original
captures require exit 0, empty stderr, bounded output and positive final markers.
See [particle ownership](client/particles.md) and its
[finite CPU qualification](client/particles-qualification.md).

`client.water_animation` and its normal/optimized driver controls need no JDK
or original assets. `MC_ENABLE_WATER_ANIMATION_REFERENCE_TESTS` enables
`reference.water_animation`; the [reproduction guide](../tests/reference/client/water_animation/README.md)
describes the 23 declared array/state cases, holder continuation and source
failure prefixes. The runtime uses its shared Math owner; the finite comparison
explicitly seeds that existing owner and supplies no draw outputs.

`entity.item_tick` and its two controller tests use authored native owners.
`MC_ENABLE_ITEM_TICK_REFERENCE_TESTS` enables `reference.item_tick` with the
verified client JAR, pinned libraries and matching JDK17 tools. Its original
profile compares 37 states and 33 events on constructed Item/World/Stack owners;
33 calls return and four retain their reached source prefixes.

[Active Player ticking](entity/player-active-tick.md) composes the real Player,
Living, Inventory, Input, travel, nearby and statistic bodies.
[Item pickup](entity/item-pickup.md) completes notification before the later
Stack/death check. These method-level results leave World scheduling, Map
tracking/terrain updates, later Living hurt, GUI closure and drawing as separate
work.

## Player runtime and application statistics

At the earlier `9da869d` checkpoint, the combined source passed all 307 Windows
MSVC Debug cases and all 286
headless cases each on fresh Clang 18/GCC13 Debug builds with ASan, UBSan and
leak detection: 879 completed cases without failures, errors, disabled cases or
skips. Its separately retained hosted public/JDK matrix passed 855 cases. These
counts date that earlier checkpoint; they do not describe the current combined
source. Every case from the preceding movement checkpoint remains enabled.
Windows includes real OpenGL startup and terrain captures. The frozen cohort
contains1,617 files and 1,400 non-Markdown inputs; all 822 C/header files pass
clang-format18. Current native/helper provenance and seven original class/Code
cohorts verify before execution; source and retained capture/product readback
are checked after execution.

New public tests cover real statistics files/workers, genuine application/Session/
writer ownership, actual statistic callsites, travel, base environment ticking,
inventory updates and Player/Living action bodies. Each product passes 601
application checks, 79 separately instrumented clock-fault checks, 115 connected
callsite checks, 195 travel checks, 1,109 base-tick checks, 33,158 inventory checks
and 523 action checks. These tests use authored resources and real native owners;
they require neither the original archives nor a JVM.

Optional reference switches are `MC_ENABLE_CLIENT_STATS_REFERENCE_TESTS`,
`MC_ENABLE_PLAYER_TRAVEL_REFERENCE_TESTS`,
`MC_ENABLE_PLAYER_BASE_TICK_REFERENCE_TESTS`,
`MC_ENABLE_INVENTORY_TICK_REFERENCE_TESTS`,
`MC_ENABLE_PLAYER_ACTION_REFERENCE_TESTS` and
`MC_ENABLE_PLAYER_STATISTICS_REFERENCE_TESTS`. Supply the original client JAR,
pinned client libraries and matching explicit JDK17 executables. The genuine
Minecraft/xi travel and direct-statistic profiles additionally need the pinned
Windows x64 native library and currently qualify Windows only. Other new original
profiles run on the qualified Windows and Linux products. JDK math component
records, completed original calls and source failure prefixes stay separate.

The initial combined Debug travel test exposed a stack overflow in nested
passive diagnostic initialization. Pointer initializers preserve typed defaults
and layouts without increasing the default 1 MiB stack or hiding the failure
with optimization. Its original failing products and default-stack fix remain
retained. The first full runtime cohort then exposed three failures on both
Windows and Clang: two older predicates still expected the newly supported
Minecart candidate-box method to fail, and the environment comparison repeated
that native failure. Actual client yl.f/server pr.e_ return null; the null-moving
pair call is later at260. The corrected exact assertions retain cases, rows,
cleanup and the separate moving-Minecart guard. The failing full runs, tight red
reproductions and subsequent four-case green run remain distinct from the final
complete qualification.

[Player statistics](client/player-statistics.md), [travel](entity/living-travel.md),
[base tick](entity/base-environment-tick.md), [inventory](entity/inventory-tick.md)
and [action](entity/player-action.md) describe the finite source boundaries.
The later active Player and Item pickup bodies have their own current entries
above. World Entity scheduling, Map tracking/terrain updates, Living hurt,
Container close and complete gameplay remain unfinished.

## LocalPlayer movement and walking effects

`entity.player_movement` constructs the real Player, Input, Session, Registry,
World and loaded Chunk owners using authored resources. It covers movement,
walking effects, block step-on dispatch, reclaimable sound identities and
explicit unsupported descendants. The existing Item/Falling regression stays
separate. The two `tools.player_movement_controller` variants check twelve
capture faults normally and under optimized Python. These public tests need
neither Java nor original assets.

The complete combined source passes 280 Windows MSVC tests and 261 headless
tests each on fresh Clang 18/GCC13 builds with ASan, UBSan and leak detection:
802 completed cases, no failures, errors, disabled cases or skips. Each product
passes 40,373 movement/step/sound and 15,297 environment checks. Existing
Item/Falling, Player/input/publication, crafting, material, lighting, persistence
and notice checks pass in the same cohort. Windows includes real OpenGL/client
tests; these local Linux builds are headless.

All 773 C/header files pass clang-format18. The 1,511-file frozen snapshot
contains1,303 non-Markdown inputs. Readback checks source, executable and capture
hashes and all actual rows, including 21 original movement records and twelve
separately labelled JDK rounding records per product. Both new twelve-case
controller suites pass normally and with Python optimization. Controller mirrors
and all 556 positive/2,011 negative lifecycle interval controls also pass.

Enable `MC_ENABLE_PLAYER_MOVEMENT_REFERENCE_TESTS` with the supplied client JAR,
`MC_REFERENCE_CLIENT_LIBRARY_DIR` and matching JDK17 runtime/compiler for
`reference.player_movement`. The controller compares 21 unchanged-client records
on actual constructed owners and twelve separate JDK rounding records. It checks
the exact executable, original class metadata and source/helper hashes before and
after capture. `MC_REFERENCE_TESTED_COMMIT` identifies the tested source; an
uncommitted snapshot must retain its separate complete source manifest.
These finite operations do not execute a Player tick or establish gameplay.

## Entity environment helpers

`entity.environment` runs the real dual-side World, Registry, Chunk and Entity
owners without Java or original assets. The two
`tools.entity_environment_controller` variants run the same twelve process and
capture-fault controls normally and with optimized Python. The integrated
Windows preflight passes all four selected cases, including the optional
unchanged-original comparison. The complete combined qualification above then
passes on MSVC and both sanitized Linux compilers.

Enable `MC_ENABLE_ENTITY_ENVIRONMENT_REFERENCE_TESTS` and supply
`MC_REFERENCE_CLIENT_JAR`, `MC_REFERENCE_SERVER_JAR`,
`MC_REFERENCE_CLIENT_LIBRARY_DIR` and matching JDK17 runtime/compiler paths for
`reference.entity_environment`. This portable comparison checks 1,353 original
client records and 1,027 original server records. The server observations cover
relative acceleration and null-World exception prefixes. Its 51 successful
native server World rows use client observations and paired bytecode evidence;
they are not successful original-server World observations. See the
[runtime contract](entity/environment.md) for exact scope and remaining ticks.

## Active achievement and tutorial notices

`client.active_notice_cpu` runs under ordinary BUILD_TESTING without imported
assets or a window. Its 48 checks use actual RAW/constructed owners for the
no-notice branch, App borrowing, pending/free guards, null Stack and unbound-App
prefixes. A RAW Font is never presented as a successfully constructed Font.
The compact Entity NBT error remains 544 bytes.

Graphical controls are opt-in:

```text
cmake -S . -B BUILD -DBUILD_TESTING=ON -DMC_ENABLE_CLIENT_DISPLAY_TESTS=ON -DMC_ENABLE_CLIENT_ACTIVE_NOTICE_TESTS=ON -DMC_APPLICATION_STARTUP_IMPORTED_RESOURCES=/absolute/path/to/imported-assets
cmake --build BUILD --config Release --target mc_test_active_notice_cpu mc_test_active_notice
ctest --test-dir BUILD -C Release --output-on-failure -R "^client[.]active_notice_(cpu|components|rounded|tutorial)$"
```

Windows registers `client.active_notice_components`, `client.active_notice_rounded`
and `client.active_notice_tutorial`. Components exercise six actual Notice calls,
twelve READY Font wrap/height cases, texture reuse, real clock expiry, retained
ownership and checked cleanup. Rounded uses physical 641x481 and the reached
VU projection 321x241. Atlas checks use the real Book340/icon59 and compare154
opaque texels/nine colors with an RGB8 allowance of one; they do not compare
original pixels. CPU/components/rounded pass on Windows Debug; the later run
passes all three in 11.47 seconds with 320/316 component/rounded checks.
The six-test Windows Release selection passes
in 11.16 seconds.

The tutorial uses actual SDK menu/World selection, authored saved Chunks and
`viewDistance:3` read through GameSettings. Its pre-bootstrap statistics directory
is empty. The Release run passes in 54.16 seconds with 61 returned frames, 49 Book
draws, 31 actual reminder refreshes, two real Pause ID4 focus recoveries and 1,125
checks. It awards no inventory statistic, changes no source clock/notice fields
and injects no actor. The independent capture checks the actual integer-y-zero
draw. It does not require or establish an exactly-zero quartic easing plateau.

The same corrected Debug fixture fails visibility in 64.17 seconds, with 24 draws
and no integer-y-zero draw. Retained same-source analysis finds minimum
reminder-to-draw intervals of 263 ms in Release and 809 ms in Debug. The earlier
99.44-second failure also included a35-second test-owned screen-hold cleanup
defect, now fixed. Neither timing analysis identifies the runtime bottleneck.
Default-Far playability remains unqualified.

On Linux, the current CMake registration exposes components and rounded only
when `MC_CLIENT_ACTIVE_NOTICE_LINUX_GAME_DIR` names the actual account's
`getpwuid` `.minecraft` directory. Execution also requires
`MC_CLIENT_ACTIVE_NOTICE_MOUNT_RECEIPT` from a live, validated disposable mount
namespace and a successful outer host-tree audit. HOME redirection is
insufficient. Use a private X11 display/window manager and the pinned software-GL
environment; the earlier WSLg failures retain their own scope. The corrected
private-filesystem cohort passes both tests with 330/332 native checks, zero
skips/errors, 30.72 seconds summed test time (30.73 seconds CTest real time), a
private `:99` Display and 4.5 core context under sanitizers. Inner source, products,
assets and tools remain unchanged. The successful outer receipt verifies the
unchanged host tree, actual private bind/unmount, closed namespace FD and no
remaining processes. Private bootstrap options/statistics writes are expected
outputs. Both prior failed namespace attempts remain retained. Linux tutorial
registration remains disabled; no Linux loaded-World or ordinary original VU
drawing comparison is credited.

The separate original component cohort passes 56 operations in each ordinary
and read-only debugger VM, with 1,637 events and 270 Code pins. It uses real Font
and null-App Notice constructors, real clocks, expiry and null-prefix calls.
The retained comparison checks 48 exact heights and 24 actual debugger root
operands across twelve common UTF16 cases and both native extents. Font pixels,
native per-line Strings, original active VU/Book pixels, QQ/KH and full caller
return through 477 are outside that comparison. See the
[draw contract](client/achievement-notice.md) and
[hash-only record](../tests/reference/client/notice/active-draw-qualification.json).

## Achievement notice and model construction

The final combined source passes all 272 Windows MSVC tests and all 253 tests
each on fresh headless Clang 18/GCC13 builds with ASan, UBSan and leak checks.
All 778 cases run without failures, errors, disabled tests or skips. The frozen
1,484-file cohort contains1,279 non-Markdown inputs; all 765 C/header files pass
clang-format18. Windows includes real GL captures and the unchanged-original
notice comparison; local Linux notice coverage uses authored CPU resources.
The original comparison matches140 geometry and 151 callback records plus
source diagnostics in order, including 1000 actual reminders. Both capture
controller modes pass nine controls on all three native products.

The initial Clang four-way suite retained a 120.02-second timeout in the unchanged
Java-free Python `tools.region_write_reference` controller. No child remained.
The same test passed under its existing deadline in isolation in 28.67 seconds.
Final Clang/GCC suites use CI's bounded parallelism two and pass in full; no
assertion, timeout or production algorithm was relaxed. The initial failure
does not count as a completed pass.

`client.achievement_notice` creates authored localization/map files in a fresh
directory and executes real Registry, Settings, Entity/Vec3, model, notice and
complete application owners. It requires neither original assets nor a JDK,
SDL, window or audio device. The two `tools.achievement_notice_capture` tests
run nine subprocess controls normally and under optimized Python. Native cases
cover aliases, mirrored geometry, borrowed lifetimes, 16 allocation prefixes,
default-Random failure order, null/failed prefixes and 1000 reminders without
permanent Registry growth.

The optional `reference.achievement_notice` currently qualifies Windows x86-64.
Enable `MC_ENABLE_NOTICE_REFERENCE_TESTS` and supply `MC_REFERENCE_CLIENT_JAR`,
`MC_REFERENCE_CLIENT_LIBRARY_DIR`, `MC_REFERENCE_CLIENT_NATIVE_DIR` and
`MC_REFERENCE_CLIENT_RESOURCE_DIR`, plus matching explicit JDK17 tools. The
resource root contains the imported JAR's `lang` and `achievement` directories.
The pinned LWJGL DLL profile is Windows-specific; it does not qualify original
execution on Linux. Missing private prerequisites return77 and count as skipped,
never a parity pass. See the [reference commands](../tests/reference/client/notice/README.md)
and [constructor/state scope](client/achievement-notice.md).

## Continuous integration scheduling

The hosted workflow runs four CTest cases concurrently and allows four parallel
Windows build jobs. The existing compiler, sanitizer, graphics, formatting and
controller checks stay enabled. New revisions cancel superseded review checks;
default-branch runs are allowed to finish. Linux build jobs cache downloaded APT
package archives and still run package installation and every existing check.
Measured cold/warm cache results are pending; no new hosted speed claim follows
from the cache configuration. The grouping follows the documented
[workflow concurrency rules](https://docs.github.com/en/actions/how-tos/write-workflows/choose-when-workflows-run/control-workflow-concurrency).

The [serial material run](https://github.com/frankischilling/minecraft-c/actions/runs/40244894912)
and [parallel scheduling run](https://github.com/frankischilling/minecraft-c/actions/runs/40245956977)
both pass all four jobs and the same 771 complete Start/Passed pairs. Every
checkout tree matches its corresponding code head. The observed test-step
durations were:

| Compiler | Serial | Parallel |
| --- | ---: | ---: |
| Windows MSVC | 690 seconds | 402 seconds |
| Linux GCC | 550 seconds | 218 seconds |
| Linux Clang | 667 seconds | 375 seconds |

The Windows build also falls from 372 to 314 seconds. These consecutive hosted
runs include ordinary runner and network variation; they establish these measured
results, not a fixed performance guarantee.

The client Display header now forwards only the SDL Window type. Source files
that call SDL video functions include the SDL header directly. This lets the
actual application state compile in CPU-only notice tests without SDL headers.
A complete MSVC rebuild and all six affected client tests pass with CTest
parallelism two; the full application-access source also passes strict Clang
syntax checking without an SDL include path. These focused checks are separate
from the earlier complete material cohort below.

## Material immersion and acceleration

The complete combined cohort passes all 268 Windows MSVC tests and all 250
headless tests each on fresh Clang 18/GCC13 builds with ASan, UBSan and leak
checks. All 768 cases run without failures, errors, disabled tests or skips.
The 1,464 frozen inputs contain 1,261 non-Markdown files; all 754 C/header files
pass clang-format18. Each product passes 1,944 material/Vec3 checks and all
300 fresh original-client records plus172 shared native server crosschecks.
Both controller suites also pass with Python optimization enabled on Windows
and Linux. Earlier World/Player/input/crafting/lighting comparisons pass again
in the same source cohort. Windows includes real GL captures; these local
Linux profiles are headless.

`world.material_movement` runs the actual dual-side World/Registry/Chunk/Entity
contracts without a JVM or imported assets. It covers identity and liquid scans,
fluid acceleration, eye immersion, the shared Vec3 pool, ownership, allocation
failures and checked work limits. `tools.material_movement_controller` runs twelve
subprocess controls, including real log-write, short-write and close failures.
The separate maintenance controller now has the same twelve controls. Capture
success requires an explicit empty `reader_errors` dictionary as well as complete
pipes, bounded output, zero exit, empty stderr and a positive final marker.

Enable `MC_ENABLE_MATERIAL_MOVEMENT_REFERENCE_TESTS` for the optional unchanged
client comparison. Supply `MC_REFERENCE_CLIENT_JAR`,
`MC_REFERENCE_CLIENT_LIBRARY_DIR` and matching JDK17 Runtime/Development tools.
The controller creates fresh native and original runs, verifies their completed
reports and compares all 300 client records plus172 shared native server rows.
The server evidence is paired bytecode and a native crosscheck; the comparison
does not run an original server process. See the [contract](world/material-movement.md)
for prepared inputs and remaining movement scope.

## World lighting, Player publication and input

The complete integrated suite passes all 265 Windows tests and all 247 headless
tests each on fresh sanitized Clang/GCC builds. Every case runs; there are no
failures, errors, disabled tests or skips. The same 1,446 source inputs cover all
three products, with all 745 C/header files formatted by clang-format18.
Linux coverage here is headless; the Windows suite includes actual GL captures.

The integrated contracts use real World/Store/Registry/Player/input owners.
`world.light_propagation` covers saved-light writes, live callback mutation,
failed popped records, 499-record limits and 50 actual nested drains. The
inspection test acquires its full footprint and drains before final meshes.
Its separate 60-second process deadline covers the measured strict Debug work;
pixel relations and exit/stderr checks remain exact.

`world.player_publication` covers duplicate Player occurrences, sleeping scans,
Chunk/World membership, callback reentry/failure, saved-tag prefixes and terminal
ownership. `entity.player_input` covers actual field attachment, shared/replaced
holds, source key/reset/sneaking forwarding and RAW/failed receiver prefixes.
`world.provider_maintenance` covers natural empty/cached state and declared
pending-Set inputs, including real Item unload/save and session failure.
The public controller/reader controls need neither original files nor a JDK.

Optional original comparisons use the supplied JARs and matching explicit JDK17
tools. Configure `MC_ENABLE_PLAYER_PUBLICATION_REFERENCE_TESTS`,
`MC_ENABLE_PLAYER_INPUT_REFERENCE_TESTS`, `MC_ENABLE_MAINTENANCE_REFERENCE_TESTS`
and `MC_ENABLE_PROPAGATION_REFERENCE_TESTS` to run their finite comparisons.
Maintenance also requires the pinned client library directory. The propagation
default compares newly produced 25-Chunk arrays, all ordered light regions,
scheduler ownership/order and boundary Random states. It supplies an explicit
post-constructor World.r seed on both sides; production default entropy stays
unchanged. Full 289-point fresh/warm profiles require the separate expensive
`MC_ENABLE_STARTUP_GRID_REFERENCE_TESTS` option. They are not default test coverage.
See [propagation reproduction](../tests/reference/world/propagation/README.md)
and [current results](status.md) for exact cohort qualifications.

## Local Player construction

The earlier [constructor contract](client/player-construction.md) passes a complete
Windows MSVC ABI rebuild and all 254 tests. Complete headless Clang 18/GCC13
rebuilds each pass all 236 tests with ASan, UBSan and leak checks. Every recorded
case runs without failures, disabled tests or skips. All 730 C/header files pass
clang-format18. The Linux profiles build with `MC_BUILD_CLIENT=OFF`; they do not
qualify a new Linux desktop or audio-device run.

Six focused tests per compiler include the new constructor, its 32 authored
probe controls, the unchanged-original comparison and existing Entity/Class/
Minecart regressions. Native constructor tests pass 736 checks. Fresh JDK17
normal and read-only JDI runs verify 187 class origins and 1,862 Code bodies,
six completed constructors, two actual failed receivers and 71 checkpoints.
The [reference README](../tests/reference/entity/player/README.md) separates
deterministic fields, aliases, bounds and Slot comparisons from scalar replay
of observed Math returns. Production constructors use their independent real
application Math profile.

Enable `MC_ENABLE_PLAYER_REFERENCE_TESTS` with `MC_REFERENCE_CLIENT_JAR` and
explicit JDK17 tools for the local original comparison. The public constructor
and probe tests use authored resources and require no original archive or JVM.
Full Player/World gameplay remains unfinished.

## Crafting inventories and containers

The [crafting contracts](inventory/crafting.md) pass three integrated tests on
Windows MSVC19.51 and sanitized Linux Clang 18/GCC13. Native tests cover all
151 recipes and pass 254 outer inventory/container assertions per side on
Windows and 253 on Linux; native allocation-budget branches depend on layout.
Each product passes 48 strict protocol controls and fresh JDK17 comparisons
against both supplied original archives: 1,047 authored cases and 1,153 exact
rows per side. Class/Code pins, actual class origins and initialization
boundaries are checked. The final published input/pin files use LF endings.

The complete frozen Windows suite passes all 251 cases without failures,
disabled tests or skips. All 723 C/header files pass clang-format18.

Use `MC_ENABLE_CRAFTING_REFERENCE_TESTS=ON` with both `MC_REFERENCE_CLIENT_JAR`
and `MC_REFERENCE_SERVER_JAR` for the opt-in original comparison. The public
`inventory.crafting` and `tools.crafting_probe_inputs` tests use authored
resources and need no original archive or JVM. Reproduction and finite limits
are in the [reference README](../tests/reference/inventory/crafting/README.md).
Output pickup and gameplay remain unfinished. The actual Player constructor
has the separate coverage above.

## Native client frontend

Checkpoint `5143b58fbba506bec1d9753080e5fcb3a70906a3` passes
[all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40218311052):
240 Windows, 246 GCC and 246 Clang tests. All 732 Start/Passed pairs are present.
Every checkout uses merge `1d012bd644dd57b0b767de78b747aebcd9307016`, whose tree
equals that code head. The later crafting changes have separate validation.

Checkpoint `3d26621d5e66741c4a4383336fd12e729fe7439b` passes
[all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40213051132):
237 Windows, 243 GCC and 243 Clang tests. All 723 Start/Passed pairs are present.
Every checkout uses merge `17ad0d82d141591bc123d4450a2ed52e49fa98a6`, whose tree
equals that code head. These hosted profiles omit the locally supplied original
archives and Windows desktop-only cases; they do not replace those local checks.

The next input/turn increment passes six selected integrated tests per compiler
on MSVC and sanitized Ubuntu Clang/GCC. They include 1,214 native MovementInput
checks, 137 Entity turn checks, 857 exact original input records and 3,330 exact
turn records. The backend's injected ledger-allocation regression fails against
the earlier branch and passes after preserving `ALLOCATION_FAILED`. It uses a
leaf allocation override with a real decoded cache and OpenAL context; the
normal backend has no runtime fault-injection option.
The complete frozen suites for this increment pass 248 Windows MSVC tests and
250 tests each on Clang 18/GCC13 with ASan/UBSan/leak checks. All tests run,
without failures or skips. Formatting covers all 707 C/header files.

The frozen World/audio increment passes all 243 Windows MSVC tests and all
245 tests each on Ubuntu Clang 18 and GCC13 with ASan/UBSan and leak checks.
No test fails or skips. These runs include public/JDK tests and both optional
unchanged-original WAV/CPU rendering comparisons. All 697 C/header files pass
clang-format18. Controller mirrors and 556 positive/2,011 negative lifecycle
controls pass. A final first-color-map-error preservation fix additionally
passes `client.world_session`, `client.world_renderer` and
`client.world_inspection` on all three compilers.

GPU tests use Mesa through Xvfb on Linux; audio uses real OpenAL loopback and
workers. `client.world_inspection` runs the actual executable with authored
resources, three fresh Worlds and two native pixel relations. Native Windows
and sanitized Linux/Mesa imported-resource seed23 runs also capture generated
scenes. Their finite scope and unresolved cross-driver pixels are recorded in
[World rendering](client/world-renderer.md). These results do not establish
playability or original whole-frame/device correspondence.

The SoundManager checkpoint `2c311612d78028e8ab17e454925e1d0106d4f124`
passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40203404635).
That earlier hosted result predates the World renderer, WAV and OpenAL backend.

The nonzero sound checkpoint `aa39f8f663d250052d6d2b9cae9c691cfa7026f3`
passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40190426923):
229 Windows, 233 GCC and 233 Clang tests, with 695 complete Start/Passed pairs
and no failures, skips or missing cases. Formatting covers all 658 C/header
files; controller mirrors and 556 positive/2,011 negative lifecycle controls
pass. Every checkout uses synthetic merge `839f22e2f21181a27d9b27f2381976bb0c412b51`,
whose complete tree equals that head. Independent readback reconstructs 331
trees/1,566 entries, consumes every one of the 1,236 literal source bodies and
joins all 1,056 Windows-tested non-Markdown inputs. The full console supplies
the test chronology; no hosted JUnit or artifact archive was retained.

The earlier sound checkpoint `e10a5e2708e81c81ea2cc9b721c060a2d2f056d7`
passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40171237434):
228 Windows, 232 GCC and 232 Clang tests, or 692 complete Start/Passed pairs,
with no failures, skips or missing cases. Formatting covers 657 C/header files;
controller mirrors and all 556 positive/2,011 negative lifecycle controls pass.
All checkouts use synthetic merge `ec63077a8db7674a197219458a9343fbedcd35cc`,
whose complete tree equals that head. Independent readback reconstructs 331
trees/1,564 entries and joins all 1,234 literal published files and 1,054
Windows-tested non-Markdown inputs. The console supplies the full chronology;
no hosted JUnit or artifact archive was retained.

The earlier option-action checkpoint `2afd39a70935a3ae167f7cb7fad6452392828c6d`
passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40154472178):
225 MSVC, 229 GCC and 229 Clang cases, 683 complete Start/Passed pairs, with zero
failures, skips or missing runs. Formatting covers 645 C/header files; mirrors
and lifecycle guards pass. Every host runs `client.game_settings_actions`.
All four actual checkouts use synthetic merge `c37ce7331a8bf643587081c7ae07e5e2a117797b`,
whose complete tree equals that head. Independent readback reconstructs 328
trees/1,542 entries and joins all 1,215 literal current committed bodies and
1,037 non-Markdown tested inputs. Nine later result-documentation changes retain
separate pins. This hosted result does not execute the new sound foundation.

The preceding code checkpoint `ea1aefc952739fd6e7fba023646039856324e721`
passes [all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40150298841):
224 MSVC, 228 GCC and 228 Clang cases, 680 complete Start/Passed pairs, with
zero failures, skips or missing runs. Formatting covers 644 C/header files;
controller mirrors and all 556 positive/2,011 negative lifecycle checks pass.
The audit rejoins all 1,213 literal Git source bodies and 1,035 non-Markdown
tested inputs. All four actual checkouts use synthetic merge
`2be1dc660f3bddbba4c1788c612cad18e963a3db`, with complete tree
`f7c2f270c059b83f10c31500160dd2e9c07861dd` equal to the head. The full tree has
1,540 entries and 328 trees. No hosted JUnit or artifact archive was retained;
raw console Start/Passed records supply the complete test chronology.
This includes GameDirectory on all hosts and startup graphics tests on Linux.
Linux CI requests software OpenGL under Xvfb; no actual vendor was measured.
The new float/discrete option actions below are outside this checkpoint.

The [sound resource foundation](client/sound.md#verified-native-scope) passes one
Windows MSVC19.51.36260.0 x64 Debug headless profile: 18,654 SoundPool, 581 file,
579 Vorbis, 43 integer-parser and 191 Random-profile checks. All five CTests,
seven supervised stages and eleven final audits pass. Independent file-only
readback consumes14,410 files and rejoins all 1,404 physical source bodies,
including 1,234 public members and 1,054 non-Markdown inputs. Formatting covers
657 C/header files. Retained decoder inputs are authored zero PCM, including a
mono-to-stereo chain and a real missing-page rejection. Four earlier local failed
attempts remain preserved, with their fixes and scope in the sound note. These
tests initialize no audio device; original PCM correspondence remains
unqualified. The 683-case hosted result above predates these modules.

Nonzero vectors exercise the actual binary32-times-32767/Java-conversion
helper and planar suffix interleaving. Encoded fixtures remain silence. The
[sanitized sound CI](https://github.com/frankischilling/minecraft-c/actions/runs/40169607338)
passes all 228 Windows and 232 GCC cases, plus 657-file formatting. Clang passes
231 of 232 tests; only decoder checking fails. Its native child exits 0 but
emits a UBSan null-pointer-offset report in libogg. The driver's strict stderr
assertion rejects that outcome. An exact-commit Ubuntu Clang 18 build reproduces
the same path; the private Ogg copy now guards the null page pointer.

Earlier bounded Ubuntu GCC ASan/UBSan failures locate libvorbis's negative Bark
shift, last-band interpolation read and signed decode search-word shift. The
corrected public driver passes 563 GCC checks, seven inputs and four exact
zero-PCM outputs. Independent file readback verifies its1,234-member copied
source, captures and closed PIDFD ledger. These focused diagnostics do not
qualify the full platform. The later 692-case hosted result above includes the
Ogg correction on all three compilers. A fresh corrected Ubuntu Clang ASan/UBSan
build passes all 563 decoder checks and independent file readback with empty
child stderr. Empty stderr,
successful status, exact footers, bounds and cleanup remain required.

The separate `client.vorbis_nonzero` regression encodes mono, distinct-channel
stereo, a format-changing chain and a longer stream from authored nonzero
rational PCM. It first reproduces a negative floor-deviation shift in
libvorbis. An exact private-copy multiplication correction passes a fresh
Clang 18 ASan/UBSan run: 5,469 nonzero checks plus the existing 563 decoder
checks. Independent readback verifies all 1,236 source members, four encoded
inputs, four nonzero PCM outputs, exact chain joins and complete dependency
copies. A fresh Windows MSVC19.51.36260.0 x64 Debug headless run passes all six
selected tests: the existing five counts remain unchanged, and the nonzero
case passes 5,480 checks. All seven supervised stages and eleven final audits
pass. Independent readback consumes14,431 files and joins all 1,406 physical
source files, including 1,236 public members and 1,056 non-Markdown inputs.
All 658 C/header files pass clang-format18.1.3. The terminal report SHA-256 is
`1a2a9ae0aa7e1fc4e20b9e8c764d1776b28faf10dabb4375a46b37ec334665cf`.
Later result-documentation changes remain separate from this tested snapshot.
Original PCM is not compared.

The separate [arranged original codec control](reference/client-sound.md#arranged-original-codec-observation)
completes its eight-operation plan and eleven final audits. It records a
null/EOS result for the authored mono stream and a later SoundBuffer with null
data. The generic native decoder emits 6,400 bytes from the same encoded input.
That difference remains explicit; observation completion is not a PCM match.

The [nonzero original mono comparison](reference/client-sound.md#nonzero-original-pcm-observation)
reuses the unchanged compiled helper and supplies only the actual authored
encoded input. Both decoders return 8,192 bytes. Complete comparison finds
four one-step differences among 4,096 signed16 samples, with no unmatched
suffix and no tolerance. Independent evidence readback passes all 2,368 final
file/tree checks; the comparison exits1 for failed exact equality. It does not
capture conversion-entry floats or locate the numerical cause.

Earlier code checkpoint `adb573dbc6998dcd5fabf72f81e2342e0feb147c` passes
[all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40129932174):
221 MSVC, 224 GCC and 224 Clang tests. All 669 cases have complete Start/Passed
records, with zero failures, skips or missing runs. Formatting covers all 635
C/header files; controller mirrors and lifecycle interval checks pass. The
actual synthetic checkout has the same complete tree as that head, and all
1,199 literal source bodies match the published snapshot. The separate
original/native persistence comparisons below retain their own finite scope.

The actual checkout
`e6f5a84b8c322fdea4b7842f0da814f71091e3c1` has complete tree
`5250b9b78d8b76f6c1c11b56fb073122ef3814c0`, equal to the head tree. These hosted
tests do not run the supplied-original settings comparison.

Code checkpoint `389b57361d9454b447c0f956cc39c5a1d32245b3` passes
[all four hosted jobs](https://github.com/frankischilling/minecraft-c/actions/runs/40117293002):
218 MSVC, 221 GCC and 221 Clang tests, with 660 actual Passed records and no
missing cases or skips. Formatting covers 630 C/header files. Controller
mirrors and lifecycle interval checks pass. The synthetic checkout's complete
tree equals the head tree. The preceding Windows build rejected the Font test's
constant condition as C4127 under MSVC19.44. A C17 compile-time assertion fixes
that condition without relaxing warnings. The earlier image allocation-layout
fix also remains covered.

The [startup contract](client/startup.md) records six frontend tests: image,
ScaledResolution, FontRenderer, assets, Timer and actual OpenGL display checks.
All six pass on MSVC and sanitized GCC/Clang. The same profiles complete
bounded 200-frame runs; Windows additionally passes window-close, Quit and
positive-size resize/Quit controls. Fullscreen and zero-drawable controls
remain unverified. The display test is opt-in with
`MC_ENABLE_CLIENT_DISPLAY_TESTS=ON` and fails if it cannot create a context.
Linux CI runs it under Xvfb with software Mesa.

The later shared [GuiMainMenu/probe checkpoint](client/gui-main-menu.md) passes
eight focused cases per compiler, including 100 display checks and 53 scene
admission controls. Ordered matrix replay makes the Windows conditional image
match every original RGBA pixel; Linux still differs at one pixel against that
Windows/NVIDIA baseline. The failed Linux comparisons remain failed. The
ordered FontRenderer interface passes 262,377
additional checks while the original 220 glyph checks remain. Complete startup
still needs qualification.

The preceding full source snapshot passed 211 MSVC and 213 Clang cases.
GCC passed 212 of 213 initially. Its named-data replay rejected an observed
1,253 ms backward wall-clock step; one unchanged-code retry with fresh OS
samples passed. The failed capture remains failed, and the strict comparison
was preserved. A later minimized-window adjustment passed the focused
frontend tests and captures on all three compilers. These results do not
qualify subsequent source changes or matched original rendering.

The [original title note](reference/client-title.md) records the independently
observed method and clock, including retained controller failures. The
[float parser](core/java-float.md) has separate primitive checks; it does not
complete options-file persistence.

The [legacy formatter](core/java-float-format.md) passes 55,240 external records
per compiler through the public shared core, retaining the separate 5,708
observed-JDK and 49,532 model-derived groups. The
[integer parser](core/java-integer.md) passes 43 unit checks and the complete
65,536-unit alphabet comparison per compiler. Its original controller reports
retain their footer-parser failure; separate file-only audits verify the actual
tests and rows and complete read-only binary checks without native reruns.

<a id="startup-settings-and-game-directory"></a>

## Startup settings and GameDirectory

The App now loads one real GameSettings owner after Display and uses its GUI
scale and initial anaglyph for the title. Explicit `--gui-scale0` overrides a
loaded value; absence of that flag preserves the loaded value. Fresh Windows
MSVC x64 Debug headless and client profiles pass these six selected CTests:

| Profile | Test | Actual result |
| --- | --- | --- |
| Headless | `client.game_directory` | 57 native checks and six independent file checks |
| Headless | `client.game_settings` | 548 native checks and six independent file checks |
| Headless | `client.game_option` | 883 metadata/query checks |
| Client | `client.display` | 100 actual OpenGL checks |
| Client | `tools.client_main_menu_probe` | 19 admitted and 34 rejected scenes |
| Client | `client.startup` | Nine App cases and eight exact decoded-pixel relations |

Both profiles complete all seven stages, identical before/after test inventories
and eleven independent final audits. The frozen family has1,213 members,
including 1,035 non-Markdown files and 644 C/header files. Source, SDK/tool,
dependency, product, stream and capture-tree pins remain joined. Configure/build
retain the explicit byte-pinned compiler-helper cleanup allowance; test trees
close naturally with no residual owned processes. A later file-only readback
rehashes 5,603 retained members, including raw/JUnit records, complete capture
trees and products. It repeats neither a native run nor pixel decoding.

An earlier B build remains failed: strict MSVC reported C4310 for a narrowing
cast in the malformed UTF-8 test fixture. Expressing the same authored bytes
as a C string literal fixed that compile failure without changing production
behavior or relaxing diagnostics. The 644-file formatter check passed before
that fixture edit; the corrected file then passed a dry-run check and diff
validation. The later 680-case hosted result above passes GameDirectory on
all three compilers and startup on Linux. It adds no original rendering or
ordinary-default-directory comparison.

`client.game_directory` runs the real native component in fresh authored
Unicode paths. It covers existing directories and accepted regular-file final
components, nested creation, canonical creation through a missing-prefix
`..` path, failure with a regular-file ancestor, independent owner lifetime,
and null/invalid/empty/encoding/length controls. Python independently checks
the exact created directory family and untouched sentinels after retirement.
No directory is deleted. Its Windows default case uses and checks a fresh
child-process APPDATA parent. Linux native-account default creation remains
excluded from the driver; no HOME override substitutes for that policy.

`client.startup` requires `MC_BUILD_CLIENT=ON`,
`MC_ENABLE_CLIENT_DISPLAY_TESTS=ON` and an actual OpenGL context. It creates
eight authored PNG/font/language/splash resources, then runs the real App nine
times with separate fresh game directories. Eight decoded-pixel relations
check loaded scale, explicit 1/0/negative overrides, initial anaglyph, malformed
line continuation, caught directory-load failure and absent-directory
creation. Ordinary options bytes, including an unknown key, must remain
unchanged; no run may save options automatically.

One splash, fixed splash time, identical button texture rows and empty button
labels remove the intended Random/time/hover variation without supplying an
expected image to the App. The local Windows runs use an NVIDIA RTX 3060 core
context; the hosted Linux jobs request software OpenGL under Xvfb without
recording a graphics vendor. The actual physical capture profile is 854 by 480;
other high-DPI outcomes fail that finite profile rather than changing the
expected scale. The PNG decoder checks framing, CRCs, legal chunk names,
noninterlaced RGB8/RGBA8, filters and a bounded complete deflate stream; palette
and transparency-key chunks are refused for this capture profile.

Each driver retains the complete raw streams, files, captures and receipts,
with binary and resource/input pins and failure cleanup. Forced direct-child
cleanup cannot pass. The outer process owner must supervise the complete
tree. These tests establish no original filesystem, unmodified default-home
or original rendered correspondence. [GameDirectory's reference contract](reference/game-directory.md)
records the remaining File, locale and startup requirements.

## Java output writer and GameSettings

The [shared output writer](core/java-writer.md) passes 110,708 stream checks,
19 real-file checks and five independent file checks per MSVC/GCC/Clang build.
All 15 selected headless cases pass on each compiler, including the renamed
temperature, LivingEntity and Dungeon regressions. Linux enables ASan/UBSan.
The complete retained source matches checkpoint `389b573`'s1,014 non-Markdown
Git blobs; all 630 C/header files pass clang-format18.

The MSVC/GCC CTest commands returned zero and every test passed. Their
controllers then rejected CTest's truncated successful Dungeon footer in the
JUnit file. Those reports remain failed. Independent file audits check the
complete raw output, actual Start IDs, Passed records and source footers.
Later metadata-only commands confirm unchanged test inventories and direct
imports for the two writer executables, Server constructor and Dungeon probe.
They rerun no tests. Clang's full controller passes with an explicit 256 KiB
bound for each successful test's retained output.

Run the public writer cases without Java, original archives or graphics:

```sh
ctest --test-dir build --output-on-failure -R '^core[.]java_writer(_file)?$'
```

The [GameSettings reference](reference/game-settings.md) separately records
16 original persistence cases on each of three charset/platform profiles.
The later writer observer passes 25 transport controls on each compiler.
Its finite Windows original/native comparison matches13,391 fields in 68
scenarios, with all 14 corruption controls rejected. The
[writer contract](core/java-writer.md#finite-original-comparison) defines the
matched projection and the unpaired Thread/private-state evidence.

The [native GameSettings owner](client/game-settings.md) adds headless defaults,
load/save and a public-state observer. Its two new tests are
`client.game_settings` and `tools.client_game_settings_probe`. They keep their
authored files, complete output and receipts below the build directory.
At the earlier persistence-only checkpoint, both pass on MSVC and sanitized
GCC/Clang: six actual CTest cases, with 481
native interface checks, six independent file checks and 26 observer transport
controls per compiler. All 635 C/header files pass clang-format18. The
1,199-file tested cohort contains1,024 non-Markdown files. A later independent
file audit rehashes1,706 artifacts, including all retained output trees and
the actual products. These focused native results and the later 669-case
hosted checkpoint retain their separate source and execution records.

The two Windows original/native comparisons each cover 16 cases and 64 paired
stages: 2,304 instance-role pairs, 11,389 matching fields and 2,877 logical
reference joins. Windows-1252/CRLF and explicit UTF-8/CRLF remain distinct
profiles. The separate GCC Linux UTF-8/LF comparison matches the same declared
projection; Clang Linux comparison remains pending. Exact plans are joined to
actual original input controls before a native target runs; no expected state
or saved output enters the producer. Independent Windows file audits verify
complete output trees, raw records, aliases and unchanged inputs.

Fourteen file-only controls on the Windows-1252 baseline reject the intended
changes: twelve full comparisons and two explicitly labeled admission-helper
checks. Full evaluations pass their consumed-file after-checks; an unrelated
pin error cannot count as an intended rejection. They run no native or JVM
target. The [reference record](reference/game-settings.md#finite-native-comparisons)
defines the finite projection. Static labels, Thread and stream-internal
correspondence and options screens remain unfinished. The new startup
connection is outside these older persistence projections and has only the
finite Windows and hosted Linux validation above.

## GameOption queries and labels

The earlier local [GameOption and label increment](client/game-options.md)
passes six actual Windows MSVC x64 Debug CTest cases in separate headless/client builds:
883 metadata/query checks, 1,241 label checks, 463 Assets checks, 4,404
Translation checks, 481 persistence checks plus six independent file checks,
and 26 probe controls. No test failed or skipped. The headless validation
controller stopped after the tests because its broad failure-word search
matched `0 tests failed`; its failed report is retained. An independent file-only
audit checks the actual raw/JUnit records, complete output trees, file bytes,
all controls, source/tool/SDK inputs and products. It does not repeat a test or
invent the unrun after-test inventory. The corrected client controller completes
all seven stages. Compile trees retain the declared qualified helper cleanup;
all test trees close naturally. Formatting passes for all 641 C/header files
with version 18.1.3. The later 680-case hosted run above also passes these native
contracts on Linux GCC and Clang with sanitizers. Original-label comparison and
interactive input remain pending. App startup has the finite Windows and
hosted Linux tests above; options screens remain unfinished.

## Float and discrete option actions

One fresh Windows MSVC x64 Debug headless profile passes these three CTests:

| Test | Actual result |
| --- | --- |
| `client.game_settings_actions` | 702 native checks and eight independent file-check categories |
| `client.game_settings` | 548 native checks and six independent file checks |
| `client.game_option` | 883 metadata/query checks |

The action target is `mc_test_game_settings_actions`. Its driver exercises the
real `mc_game_settings_set_option_float`/`mc_game_settings_set_option` APIs with
authored values and real files. The single profile closes all seven stages and
eleven independent final audits in 85.887 seconds. Tests exit 0 naturally and
are reaped; configure/build retain their qualified byte-pinned vctip cleanup.
There is no new local client-mode or Linux action profile and no original-action
comparison. The later hosted `2afd39a` checkpoint passes these native actions on
MSVC and sanitized GCC/Clang within all 683 cases, with 645-file formatting.
Earlier labels and App results retain their separate source and scene scopes.

The actual tested source contains1,215 public members, 1,037 non-Markdown
inputs and 645 C/header files. All 645 pass formatting before target execution
with unchanged source. A later file-only readback rehashes 2,788 retained members,
eight products, two capture trees, raw/JUnit records, identical test inventories
and source/tool/product pins. All seven consumed-file pins join the complete
actual output inventory. The retained input archive is a directory containing
the original authored files. Later result-documentation changes have separate
Markdown byte pins.

Before execution, review corrected bounded reads and joins between consumed
bytes and retained file hashes. The corrected driver and validation helper
were used for the first native action run, which passed.

The [implementation contract](client/game-options.md#float-and-discrete-actions)
covers all 13 descriptors plus null; foreign/BUSY report preservation;
float no-save behavior; completed no-effect discrete saves; signed arithmetic;
retained assignments at all six missing receiver fields; real completed-path
save output and reload; aliases, partial file prefixes and diagnostic reentry.
No fake SoundManager/RenderEngine/RenderGlobal callback can satisfy those
dependencies. Source PCs are static provenance, not measured action execution.

The concrete [SoundManager](client/sound-manager.md) now supplies the audio
option dependency. `client.sound_manager` records authored backend call traces,
while `client.settings_sound` checks genuine nested settings saves and guarded
diagnostic reentry. These tests do not qualify original SoundSystem or devices.

`client.vorbis_codec` exercises the low-level source-policy owner with frozen
authored Ogg bytes. Enable `MC_BUILD_CLIENT_SOUND=ON` for headless codec tests.
`MC_ENABLE_SOUND_REFERENCE_TESTS=ON` adds `reference.vorbis_policy`, requiring
JDK17 and `MC_REFERENCE_CLIENT_JAR`. It compares complete declared page/buffer
traces and reports exact PCM equality separately. Current mono synthesis
differences remain failed PCM comparisons; policy success never covers them.
The direct tool's `--require-pcm` makes those differences fail the command.

## Binding-code action

The new [binding-code action](client/game-settings.md#binding-code-action)
extends `client.game_settings` without changing its existing file driver or
the six independent file checks. Fresh Windows MSVC x64 Debug headless and
client builds pass all six selected CTests: 548 native settings checks plus six
independent file checks, 26 probe controls, 883 option checks, 1,241 label checks,
463 Assets checks and 4,404 Translation checks. Each profile completes all seven
stages, including byte-identical before/after test inventories, and all ten
independent final audits. Both use the same 1,206 public files and 1,376 physical
source inputs. All 641 C/header files pass clang-format18.1.3.

Configure and build retain the admitted pinned compiler-helper cleanup
allowance; all test trees exit naturally. Complete streams, JUnit, file receipts
and products are rehashed after execution. These results qualify the specified
native Windows contracts. The later `fce1539` hosted run also covers the action
on Linux GCC/Clang. The earlier 481-check and `2e02a61` results retain their
historical scopes.

The added authored cases target current-array aliases, signed int32 codes,
same-code calls that still rewrite the real file, and the noarg null-File save.
They also check a retained file prefix when a later null binding is caught by
save, directory/missing-parent failures, source null/index precedence before
save, unchanged file sentinels and diagnostic reentry/retirement refusal.
The production action uses the same admitted save body, preserving code and
file effects on later failure. No original binding-action comparison or
Controls UI execution has been added.

## Canonical Minecraft names

The renamed source passes all 619 public/JDK tests: 205 MSVC, 207 GCC and
207 Clang, with no failures or skips. Linux enables ASan/UBSan. All 587 C/header
files pass clang-format18; controller mirrors and 556 positive/2,011 negative
lifecycle interval controls pass on both platforms. The retained 1,130-file
source copy matches the naming checkpoint's non-Markdown inputs.

Eight additional file-only controls check complete historical/current module
families and WorldProvider recorder provenance. Fixed JSON/TSV fixtures keep
their exact bytes. The initial naming runs rejected historical paths and the
old recorder binding; explicit compatibility checks resolved those failures
before the full passing reruns. The [naming reference](reference/minecraft-names.md)
records the current roles, source aliases and preserved transport labels.

## WorldAccess and redstone constructor inputs

At checkpoint `ef1434015420678559cfa3d3b2f21018c5b733ce`, the predecessor of the
current `world.world_access` case passed 295 native checks through actual GAME World methods and
typed callback receivers. It covers all six implemented slots, raw numerical
arguments, live append/removal/replacement, duplicate and NULL registrations,
missing callbacks, partial failures, Entity sound coordinate changes, bounded
allocation and terminal holds. Callback-driven redstone updates reenter another
World sharing the same Registry. Those controls passed on MSVC and sanitized
GCC/Clang; original nonempty WorldAccess correspondence remains unverified.

The current `world.redstone_probe_inputs` entry names 52 native subprocess controls
on authored copied Worlds, verified at that checkpoint under their former name.
They check the unpaired CLI and declared constructor tapes, including
signed int64 boundary samples, actual discovered consumption, exhausted/unused
inputs, early witness rejection, canonical-format/size limits and existing-output
protection. Full operation prefixes and file preservation are checked separately
from consumption. They do not establish original tape provenance or clock parity.

```sh
ctest --test-dir build --output-on-failure -R '^world[.](world_access|redstone_probe_inputs|redstone_lifecycle|redstone_multichunk)$'
```

Add `-C Debug` for a Visual Studio build. These tests need no original archives.

At `ef1434015420678559cfa3d3b2f21018c5b733ce`, the complete local public/JDK suites
passed 205 MSVC, 207 GCC and 207 Clang tests, 619 in total, with no failures or
skips. Linux builds enabled ASan and UBSan. All 587 C/header files passed
clang-format18; controller mirrors and all 556 positive/2,011 negative interval
controls passed on Windows and Linux. The retained project copy matched that
checkpoint's sources. Its [hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/40052114598)
also passed all four jobs, all 619 tests and 587-file formatting. These results
precede the canonical naming migration and do not qualify the renamed sources
or schema-2 redstone producer. The [naming reference](reference/minecraft-names.md)
records the unchanged compatibility labels and migration boundary.

## Dedicated construction and synchronous fluid recursion

Public `server.construction`, `world.dedicated_entity_index` and
`world.dedicated_construction` cover native constructor prefixes, field shadows,
Entity publication, duplicate-key behavior and ownership. `world.fluids` includes
a stored enclosed water column whose seven downward cells execute synchronous
tick reentry on both sides. It checks every resulting ID and metadata value,
34 schedule requests, unchanged Random state and balanced World calls.
`core.java_random_profile_inputs` checks input progression, completeness,
fresh-profile admission and failure preservation without installing Random state.

```sh
ctest --test-dir build --output-on-failure -R '^(core[.]java_random_profile_inputs|server[.]construction|world[.](dedicated_entity_index|dedicated_construction|fluids|scheduling))$'
```

Add `-C Debug` for a multi-configuration build. These constructor tests use
project-authored inputs and need no original archives.

`tools.population_dedicated` runs eighteen fixture and original-semantic tests.
`world.population_dedicated_replay` runs the production native probe against the
lossless original-only fixture, then checks the complete comparison, actual
final disk inventory and eight native corruption controls. Both run without
Java or original archives. Replay supplies minimal resources and nine measured
constructor inputs to the native process; expected game state never enters it.

```sh
ctest --test-dir build --output-on-failure -R '^(tools[.]population_dedicated|world[.]population_dedicated_replay)$'
python scripts/reference/world/population/dedicated/replay.py \
  --executable build/mc_natural_population_probe \
  --work-dir build/population-dedicated-replay
```

For a Visual Studio build, use
`build/Debug/mc_natural_population_probe.exe` as `--executable`.

`MC_ENABLE_POPULATION_REFERENCE_TESTS=ON` also enables
`reference.population_dedicated`. Configure both supplied archive paths and JDK
17 tools using the existing reference settings. This workflow captures a fresh
original run, independently audits its source and Random observations, derives
the input tape, extracts exact original resource files and runs the native
comparison. A blank tested-commit setting retains null attribution; a named
commit must match the checked source context. Build and platform qualification
remain separate from capture completion.

```sh
ctest --test-dir build --output-on-failure -R '^reference[.]population_dedicated$'
```

The native child has a 120-second deadline, separate 4 MiB stream bounds and a
watched 64 MiB JSON bound. Public replay has a300-second CTest limit; the optional
fresh reference test has a600-second limit. Capture receipts record child
completion, termination, reaping and retained files.

The [dedicated evidence](reference/dedicated-world-construction.md) distinguishes
the inherited schema-1 original fixture from fresh schema-2 observations and
requires native schema2 throughout. Actual held Store tokens match the session
files at all eighteen boundaries on both sides. The eighteen Python tests and
eight actual-native corruption controls pass.

The [committed checkpoint](reference/dedicated-world-construction.md#committed-checkpoint)
at `9c87827` passes all 622 local executions: 206 MSVC, 208 GCC and 208 Clang,
with zero failures, errors or skips. All 1,099 source files match their literal
Git blobs; source, selected tools and products remain unchanged across testing.
Each compiler passes a fresh schema-2 original audit and native comparison,
including 18 original and 18 native actual Store-token boundaries. Linux enables
ASan, UBSan and leak checks. Independent retained audits repeat those checks.

The [hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/40000554912)
passes 601 public/JDK executions: 199 Windows, 201 GCC and 201 Clang. Its actual
merge checkout has the same entire tree as the code checkpoint. Formatting
checks all 569 C/header files; mirrors and 556 positive/2,011 negative interval
controls pass on every local and hosted build. The seven supplied-archive tests
per compiler remain local. Earlier development results, including 613 executions
and the 82.515-second fresh comparison, retain their dirty source and null tested
commits. The reference record corrects their historical byte-equality claim and
preserves the finite profile limits.

## Fresh World population

`reference.natural_population` and `reference.natural_population_ring` compare
fresh original and production GAME client/base-server Worlds for seed23. The
origin profile makes four acquisitions, retains four normal Chunks and populates
one, with 1,777 final ordered light regions. The ten-call ring profile reaches
negative coordinates, retains nine normal Chunks and populates four, with 6,968
final ordered light regions.

Both profiles compare complete retained Chunk arrays and headers, cache state,
ordered light regions, provider/manager numerical buffers, array aliases and
provider/cave Random state with copied continuations. Each run separately checks
its clock-seeded `World.r` remains unchanged. The
[evidence and commands](reference/natural-population.md) define the schedules,
resource binding, capture bounds and remaining acceptance work. Other seeds,
all feature selectors and arbitrary recursive schedules remain outside this
finite result.

Enable `MC_ENABLE_POPULATION_REFERENCE_TESTS=ON` with the supplied archive and
JDK paths, then run both fresh comparisons:

```sh
ctest --test-dir build --output-on-failure -R '^reference\.natural_population(_ring)?$'
```

Public tests need no Java or archives:

- `tools.natural_population` checks complete-state rejection, strict Random
  records, aliases and the derivation and integrity of the public ring fixture.
- `world.natural_population_replay` compares the real native origin profile
  with the older original-derived cache fixture. Numerical records receive
  transport and repeated-hit checks; this replay has no original numerical
  oracle.
- `world.natural_population_ring_replay` compares the real native ring profile
  with the public original-derived cache and numerical golden records. Its
  eleven boundaries include complete provider/manager arrays, aliases, Random
  state and copied continuations, plus shared state. The final cache hit must
  preserve the complete provider/shared projection, including array identities.

Both native replays use four project-authored translation strings and two empty
resource files. This minimal binding differs from the exact original resources
used by the fresh comparisons. The older [MCC1 callback replay](reference/cache-callbacks.md)
retains its separate imported-effect scope.

```sh
ctest --test-dir build --output-on-failure -R '^world\.natural_population(_ring)?_replay$'
python tests/tools/world/replay_natural_population.py \
  --executable build/mc_natural_population_probe --profile ring \
  --work-dir build/natural-population-ring-replay
```

Both population drivers accept `--profile origin` or `--profile ring`; origin is
the default. Use `--config Debug` and `-C Debug` for a multi-configuration build,
and the corresponding executable path on Windows.

### Earlier origin/ring qualification

Code checkpoint `4414dfd` passes complete local suites of 188 MSVC, 190 GCC and
190 Clang tests, 568 total, with no failures, errors or skips. Every compiler
runs both fresh original population profiles, both public native replays and
the prepared plant comparisons. Linux enables ASan, UBSan and leak checks.
All 550 C/header files pass clang-format18; all three hosts pass controller
mirrors and 556 positive/2,011 negative lifecycle-interval controls.

The independent [source and capture audit](reference/natural-population.md#committed-checkpoint)
verifies all 1,041 exported source files and all twelve fresh/public population
captures. Both resource bindings produce the same complete retained native
projection for every compiler, side and profile, excluding independently seeded,
unchanged `World.r` inputs. The [hosted code run](https://github.com/frankischilling/minecraft-c/actions/runs/39935917481)
passes all 559 public/JDK tests: 185 MSVC, 187 GCC and 187 Clang. Formatting and
all mirror/interval checks pass; all four actual checkout trees match the code
commit. The nine optional supplied-archive population/plant comparisons are local.

## Populated Chunk save/readback

`reference.population_save_readback` follows the unchanged origin schedule with
time 1234, two forced cache saves and four direct region loads. It uses both
supplied originals and exact extracted resources. The same population reference
flag, JAR paths and Java paths enable this test.

Public `world.population_save_readback_replay` needs no Java or archive. It runs
the actual native producer with the declared minimal resources and lossless
original-only fixtures. Both comparisons check all twenty cache/numerical
boundaries, fifteen Info/disk inventories, complete saved typed NBT and fresh
normalized readback arrays. Session and region clocks remain measured per-run
inputs. `tools.population_persistence` rejects corrupted observations and fixture
attribution. The [scope and commands](reference/population-persistence.md) retain
the independent full World save profile, unload and restart as separate work.

```sh
ctest --test-dir build --output-on-failure -R 'population_(save_readback|persistence)'
```

Code checkpoint `eee7fb0` passes all 577 local test executions: 191 MSVC,
193 GCC and 193 Clang, without failures, errors or skips. Every compiler includes
all three fresh original population profiles, all three public replays and the
prepared plant comparison. Linux enables ASan, UBSan and leak checks. The
[committed checkpoint](reference/population-persistence.md#committed-checkpoint)
records the complete 1,048-file source audit, eighteen fresh/public captures,
eighteen resource-variant pairings and formatting/mirror/interval checks.
The [hosted code run](https://github.com/frankischilling/minecraft-c/actions/runs/39945110219)
passes 565 public/JDK executions: 187 MSVC, 189 GCC and 189 Clang, plus formatting
and every mirror/interval check. All four actual checkout trees match the code
commit. Four archive-dependent tests per compiler retain their local scope.

## Held World full saves

`reference.population_full_save` uses the same optional population-reference
flag and JAR/Java paths. After the genuine origin prefix it calls the actual
full save twice. Public `world.population_full_save_replay` needs no Java or
archive; `tools.population_world_save` has eleven corruption tests.

The [full-save record](reference/population-full-save.md) defines all twelve
numerical boundaries, actual empty Player/SavedData collection owners, complete
typed metadata and Chunk NBT, and exact within-run metadata rotation. It
preserves the distinction between original resource files and the public
replay's minimal inputs. Nonempty serialization lies outside this empty-list
profile. The separate [named MapData profile](reference/population-named-data.md)
compares one default value through full saves and a separate manager load.
Nonempty Players, trackers, broader named subtypes, source I/O failures, unload
and restart remain acceptance work.

```sh
ctest --test-dir build --output-on-failure -R 'population_(full_save|world_save)'
```

Code checkpoint `cd41262` passes all 586 local executions: 194 MSVC, 196 GCC
and 196 Clang, without failures, errors or skips. Linux sanitizers and leak
checks are enabled. All four fresh population profiles, all four public replays,
plant comparisons, formatting and mirror/interval controls pass. The
[independent audit](reference/population-full-save.md#committed-checkpoint)
verifies1,057 source files, 24 fresh/public captures and 24 resource-variant
pairings. Hosted verification is tracked in its [separate run](https://github.com/frankischilling/minecraft-c/actions/runs/39951520244).
Five supplied-archive comparisons per compiler retain their local scope.

## Held World named MapData

`reference.population_named_data` uses the same optional population-reference
flag, supplied JARs and Java paths. After the unchanged seed23 origin prefix,
the World puts one dirty default MapData under a key different from its name,
saves twice, and a separate manager loads the named file and performs a cache
hit. The original World manager stays attached. This finite profile retains
nineteen post-origin observations and twenty-four cache/numerical boundaries
per side, including 72 copied Random records and 360 array descriptors.

Public `world.population_named_data_replay` runs the actual native producer
with declared minimal resources and lossless original-only fixtures. It needs
no Java or archives. `tools.population_named_data` runs 24 Python tests with
132 rejection controls. Separate `world.saved_data_map_value` and
`world.saved_data_named` tests exercise the constructed ownership, type,
aliasing, mutation-prefix and resource-limit contracts. Nondefault maps and
failure cases in those tests retain native scope.

```sh
ctest --test-dir build --output-on-failure -R '^(tools[.]population_named_data|world[.]population_named_data_replay|world[.]saved_data_(map_value|named))$'
ctest --test-dir build --output-on-failure -R '^reference[.]population_named_data$'
```

The [committed checkpoint](reference/population-named-data.md#committed-checkpoint)
passes all 601 local executions on MSVC/GCC/Clang, with Linux sanitizers and
leak checks, 559-file formatting and all mirror/interval controls. The
independent audit verifies1,073 source files, 30 fresh/public captures and
30 resource-variant pairings. Hosted public/JDK checks pass 583 executions;
the eighteen supplied-archive comparisons retain their local scope.
Map updates, trackers and packets, nonempty Players, other subtypes, original
filename/stream/error behavior, unrestricted ordering, dedicated runtime,
unload and restart remain unfinished or unqualified.

## Plant lifecycle validation

The finite original/native comparison matches all 59 prepared cases per side
with zero mismatches. It compares every block/metadata cell in X/Z0..31 and
Y0..127, four continuation fields for each supplied and World Random stream,
and ordered Item stack, pickup-delay and position fields. The original fixture
executes unchanged Block callbacks and selected tree bodies with prepared World
services. These results do not establish original World/Chunk, WorldAccess,
neighbor or light-propagation parity. The [evidence record](reference/plant-lifecycle.md)
defines the projection and its limits.

`world.plant_lifecycle` exercises native GAME Worlds and their actual Chunk,
Registry, mutation and publication services. The separate
`world.plant_lifecycle_replay` compares those native projections with public
fixtures derived from original captures. Replay covers all 59 cases and twelve
semantic corruption guards plus154 malformed-input guards per side, including
altered maps, drops, every Random-tail field, request order and strict field types. Both tests run without Java or original archives:

```sh
cmake --build build
ctest --test-dir build --output-on-failure -R '^world\.plant_lifecycle(_replay)?$'
```

Use `--config Debug` for a multi-configuration build and add `-C Debug` to CTest.
To recapture and compare both supplied originals, configure a separate build
with a full JDK17+ and the verified archives:

```sh
cmake -S . -B build-plant-reference \
  -DMC_ENABLE_PLANT_REFERENCE_TESTS=ON \
  -DMC_REFERENCE_CLIENT_JAR=/path/to/b1.7.3.jar \
  -DMC_REFERENCE_SERVER_JAR=/path/to/b1.7.3_server.jar \
  -DJava_JAVA_EXECUTABLE=/path/to/jdk/bin/java \
  -DJava_JAVAC_EXECUTABLE=/path/to/jdk/bin/javac \
  -DMC_REFERENCE_TESTED_COMMIT=SOURCE_COMMIT
cmake --build build-plant-reference
ctest --test-dir build-plant-reference --output-on-failure -R '^reference\.plant_lifecycle$'
```

Replace the paths and `SOURCE_COMMIT` with the actual tools, supplied archives
and tested source. On Windows, use the corresponding executable paths and
multi-configuration options from [building](building.md). The comparison creates
fresh test directories and retains its report under the build's
`reference-plant-lifecycle` directory. See the [plant contract](world/plants.md)
for implemented callbacks and remaining gameplay work.

At the plant checkpoint, complete local suites pass 183 MSVC, 185 GCC and 185
Clang tests, 553 executions with zero failures, errors or skips. Each suite includes the optional original
plant comparison; normal hosted builds omit those three archive-dependent tests.
Native plant contracts pass17,595 checks per compiler, including two adjacent
127-block columns removed recursively. Linux enables ASan, UBSan and leak
checks. All three hosts pass controller mirrors and 556 positive/2,011 negative
lifecycle-interval controls. Clang-format18 checks all 549 C/header files.
Earlier checkpoints below retain their original source and comparison scope.

### Committed plant checkpoint

At `2e9c6e0`, complete committed-source local suites and fresh original plant
comparisons pass with the results above. The separate
[hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/39918948340)
passes 182 MSVC, 184 GCC and 184 Clang tests, 550 total, without failures or
skips. All four checkout trees match the committed tree. The
[source-bound evidence](reference/plant-lifecycle.md#committed-checkpoint) records
tool versions, retained input/stream checks and the local-original distinction.

## Earlier Minecart inventory, NBT and storage validation

Full local suites pass all 180 MSVC, 182 GCC and 182 Clang tests, 544 total,
with zero failures, errors or skips. The C17 profiles use MSVC19.51.36260.0,
GCC13.3 and Clang18.1.3; Linux enables ASan, UBSan and leak checks. Each host
also passes controller mirrors and lifecycle intervals, including 556 positive
and 2,011 negative interval checks with zero failures. All 540 C/header files
pass clang-format18.

| Native case | Checks per host | Source cases |
| --- | ---: | ---: |
| `entity.minecart_inventory` | 598 | 40 |
| `entity.minecart_nbt` | 558 | 40 |
| `entity.minecart_storage` | 335 | 14 |
| `entity.minecart` | 7,270 | 164 |
| `world.minecart_detector` | 208 | 24 |

The storage driver separately passes 314 disk checks over six region files and
eight metadata files. The [inventory contract](entity/minecart-inventory.md) and
[native validation record](reference/minecart-inventory-nbt.md#native-validation)
separate semantic NBT, native preservation, genuine GAME reload and the staged
native failure control. A separate [original/MSVC finite comparison](reference/minecart-inventory-nbt.md#finite-inventory-and-semantic-nbt-comparison)
matches the complete declared inventory/semantic NBT projections on both sides
with zero mismatches: 24 traces, 155 actions, 334 snapshots and 23 planned source
faults per view. All 22 finite rules pass after four-view admission. This is
positioned null-World coverage; GCC/Clang comparison, optional native storage
policy and GAME disk equality remain outside this result. The historical
constructor comparison at `39edf12` retains its original inputs and projection.

### Earlier CMake D probe

The full suites retain thirteen tree inventories and use a 1,009-file source copy
based on public `3fb0881`. CMake D changed only the storage test's
Python REALPATH registration. A separate GCC one-test probe selects the real
interpreter through `/usr/bin/python3`; all 354 compile commands and 182 test
registrations match after source/build-root substitution. That probe is
separate from the three full-suite runs and adds no new committed or hosted
validation result.

### Hosted checkpoint and CMake E probes

Hosted `5ddb4f0` run `39855800472` passed 543 of 544 CTests. Windows passed
179/180, with the storage driver's redirected Python3.12.10 `python3.exe`
refused before native launch; GCC and Clang passed 182 each. All 540-file
formatting and Linux mirror/interval checks passed. Windows mirror/interval
checks were skipped after the failure.

CMake E has separate passing one-test probes: MSVC through a directory-junction
path to `C:\Python314\python.exe`, and sanitized GCC through the
`/usr/bin/python3` file symlink to `/usr/bin/python3.12`. Each passes 335 native
checks/14 cases plus 314 disk checks over six regions and eight metadata/session
owners. Windows joins all 354 compile commands and 180 test names/properties to
B after root substitution. GCC checks 354 configured commands, including 339
strict project commands, and 182 retained B test names/properties; its historical
B/C compile-command files were unavailable. Both probes retain stable 1,011-file
source/public-parent maps and fifteen frozen input trees. CMake E alone differs.

The [detailed record](reference/minecart-inventory-nbt.md#hosted-checkpoint-and-cmake-e-probes)
keeps those probes separate from the full B suites. The Windows junction probe
does not cover the hosted file-alias case. The CMake-only fix is committed at
`dd560492`. Neither probe establishes original Minecart equality.

### Corrected hosted checkpoint

The [hosted run](https://github.com/frankischilling/minecraft-c/actions/runs/39859975602)
at `dd560492` passes all 544 CTest executions: 180 MSVC19.44.35229.0,
182 GCC13.3.0 and 182 Clang18.1.3, with zero failures, errors or skips.
Storage passes on every host. Formatting checks all 540 C/header files;
all three hosts pass mirrors and 556 positive/2,011 negative lifecycle
interval controls. All four actual checkouts share the merge tree matching
that code commit, with all 1,011 source/blob pins stable. The
[closed checkpoint record](reference/minecart-inventory-nbt.md#corrected-hosted-checkpoint)
retains the full log/audit identities. This adds no new original-runtime
inventory, NBT or storage equality.

## Earlier power and rail checkpoint

Full native suites pass all 175 MSVC and all 177 tests on each GCC/Clang build, with zero skips.
Java standard-library numerical comparisons are enabled;
original-JAR comparison options remain off. Linux enables ASan, UBSan and leak
checks. The same per-test deadlines and output policies remain in force.

The [power case](world/power.md) passes 7,593 checks per host using two real GAME
Worlds and two loaded Chunk records. It covers all 69 kinds, metadata/side
matrices, ordered neighbors, conduction, complete redstone output/connectivity,
late namespace reads, guarded getters and nested failure frames. The separate
horizontal-direction case passes 359 checks, including all seven allocation
failure cuts and retained-array captures. Existing public solid support passes
4,359 checks. At the earlier `9f9d3a2` source checkpoint, a separate
executed-original comparison matches all 5,365 literal inputs per side against
the native MSVC observer: 75,110 whole snapshot-field comparisons, 5,365
completion classifications and 5,164 normally returned booleans per side.
The 201 target failures per side remain recorded with their booleans excluded;
Throwable/native errors are not equated. The
[finite evidence record](reference/power.md#validation-boundary) defines the
seven fields, source binding, hashes and remaining exclusions.

The [rail case](world/rails.md) passes 814 checks across144 literal constructed
cases per host. Two real GAME Worlds and two loaded Chunks exercise topology,
search, reached lifecycle callers, namespace order and retained partial writes.
Exact allocation checks account for actual persistent lighting records and
pointer capacity while requiring temporary rail ownership to retire. The
separate error-transport case passes 1,444 checks across 94 constructed cases,
covering explicit selections, current/deepest causes, PC0, unentered calls,
aliases and refused plans. The Snow regression passes 392 checks, including
a real null-Random rail-drop failure after both preceding Snow removals.
These are native contracts. Positive Minecart construction and detection now
have the separate validation above; ordinary positive rail drops and
executed-original rail equality remain unverified.

The [Class-query case](world/class-entities.md) passes 373 checks per host using
eight real Worlds and eight loaded Chunk records. It checks fresh result
identities, duplicate holds, R independence, class-before-bounds ordering,
nullable failure sites, partial cleanup, overlapping growth budgets and native
retain/lease overflow. The passive Class identity/ancestry case passes 13,819
checks while preserving the 24 registrations.

The [pressure-plate case](world/pressure-plates.md) passes 561 constructed checks
per host. Both Registry sides use eight actual GAME Worlds and four loaded
chunks each. The cases cover real Item/Falling membership and duplicates,
activation/release guards, float/int wrapping, independent category comparisons,
support loss, detailed acquisition failures and partial metadata/F/E effects.
The movement regression now passes 564 checks. No original pressure/Class runtime
comparison or running tick-loop acceptance follows.

The state-shape contract exercises all declared virtual bodies through actual
World/Chunk/Registry owners. Its cases include setter tuples, all six directions,
object identity versus numeric ID, late progress, partial stores, raw NaN bits,
lazy invalid-TileEntity cleanup and hold/pool preservation.

| Case | Checks per host |
| --- | ---: |
| `world.power` | 7,593 |
| `world.rails` | 814 across144 cases |
| `world.rail_errors` | 1,444 across 94 cases |
| `world.snow` | 392 |
| `block.horizontal_directions` | 359 |
| `world.solid_support` | 4,359 |
| `world.class_entities` | 373 |
| `entity.classes` | 13,819 |
| `world.pressure_plate` | 561 |
| `entity.bounds` | 4,751 |
| `world.piston_tick` | 575 |
| `world.piston_finalization` | 460 |
| `world.piston_tile_entities` | 296 |
| `world.piston_geometry` | 386 |
| `world.mutations` | 218 |
| `world.collision_boxes` | 732 |
| `entity.movement` | 564 |
| `world.movement_dependencies` | 202 |

Reports retain complete configured/executed CTest names, zero-skip JUnit results,
command arguments, actual child PIDs/exits, full stdout/stderr and before/after
source maps. Controller mirrors and lifecycle interval checks also pass. The
Windows run uses a sealed source copy; GCC and Clang use the same bytes on
the native Linux filesystem. All 977 tested files match their source map before
and after execution. The prior 961 public files remain unchanged throughout
validation; the 29-file code/test/driver overlay is then promoted byte-for-byte.
The tested source-map SHA-256 is
`1c6bf379c6f4d4cdaa742caf9ca12e7d4d494c1a7b478574e60b50318d7d55b4`.
This is a canonical file-map digest, not a Git commit or tree ID. Windows and
native Linux source bytes were also independently rehashed after closure.
Validation prose is added afterward; implementation, test and driver bytes
remain unchanged. All 515 C files and headers pass clang-format18. These are
public regression results, not complete original acceptance.

Earlier Linux runs using `/mnt/c` sources each hit the existing 180-second
deadlines in `tools.world_storage_reference`, `tools.chunk_storage_reference`,
`tools.level_reference` and `tools.callbacks_reference`. The exact copied-source storage guard completes
all 76 cases in 15.9 seconds. Fresh Linux source/build trees pass without changing
test limits. Failed mounted-source attempts and their complete streams remain
retained; they are not relabeled as successful runs.

The separate original tick family qualifies114 inputs and 228 snapshots per
side. At source `eab4533`, MSVC, GCC and Clang replays pass complete native
protocol qualification against the same original family. All 114 literal inputs
and normal-return versus failure classifications match per side on each compiler.
The eleven-field projection matches 5,016 primitive values per compiler across
228 snapshots per side. It includes the Piston's seven own fields and inherited
TileEntity x/y/z/invalid, with exact current/previous progress bits.

The earlier malformed MSVC streams, failed protocol audit and intact-record
diagnostic remain retained unchanged. The
[original observations](reference/piston.md#active-tick-input-family) keep their separate qualification scope.
The finite comparison excludes caller Context coordinates, World references or
aliases, complete Java/native error equivalence, World/Entity/Block graph equality,
original-runtime state-shape equivalence and whole-engine parity.

The following movement checkpoint predates tick and standalone-factory integration.

The [movement contracts](entity/movement.md) pass five focused cases on native
Windows MSVC and sanitized GCC/Clang:

| Case | Checks per host | Scope |
| --- | ---: | --- |
| `entity.movement` | 544 | Actual Item/Falling owners, axes/step, effects, contacts and failure prefixes |
| `world.movement_dependencies` | 202 | Actual area, rain, burning and Entity sound dependencies |
| `world.nearby_entities` | 606 | Existing nearby ownership regressions |
| `world.collision_boxes` | 732 | Existing mutable collision and shape regressions |
| `world.queries` | 6,114 | Existing shared acquiring-query regressions |

GCC's final World test passes a fresh recheck after explicit output-structure
initialization; production bytes are unchanged. Independent audits join retained
source snapshots, compiled products and all five captures per host, plus the
single-case recheck. All 476 C files and headers pass the requested format.
Full local suites were not run because retained builds exceeded available disk
space. Hosted CI runs the configured167 MSVC and 169 per Linux compiler cases;
that full-suite scope is distinct from these focused local results.

The [movement source map](reference/entity-movement.md) records native reproduction
commands and a separate original family: all 59,654 client records and only
24,109 intact, non-prefix server records qualify after disk exhaustion. Failed
receipts and missing historical before-pin objects remain explicit.

The [retained-original native replay](reference/entity-movement.md#retained-original-native-replay)
passes all 83,763 selected rows on each of MSVC and sanitized GCC/Clang: 59,654
client and 24,109 intact server rows, including 10,874/4,741 exact failure
prefixes. Each server process also executes11,639 unobserved state-only inputs
to preserve pool history. New captures retain every raw byte through gzip,
with raw/encoded hashes, decompression/CRC and natural-zero ownership closure.
Probe objects relink unchanged qualified core archives; a subsequent Python-only
fix has a separate unchanged-binary input binding. These results add no full
current local-suite run, complete original server/normal movement or whole-game
acceptance.

The following Piston checkpoint predates Entity movement integration.

The [Piston contracts](world/tile-entities/piston.md) pass on native Windows MSVC and
sanitized GCC/Clang. All 165/167/167 configured cases pass in focused and
complementary partitions, without skips and with numerical Java checks.
The new cases pass 295 Direction, 296 TileEntity and 144 geometry checks per host.
They exercise real class owners, ordered NBT, GAME save/readback, all six faces,
installed extending/retracting TileEntities, late failures and live pooled aliases.

The [interpolation replay](../tests/tools/world/tile_entities/compare_piston_interpolation.py)
compares 18,292 exact raw records per side/compiler. The separate
[geometry replay](../tests/tools/world/collision/compare_piston_geometry.py)
compares 10,986 exact successful payloads and 15 native failure prefixes per
side/compiler. Three reflection receiver-admission failures and 22 null-World
dependency failures remain explicit exclusions. Both tools consume the retained
completed original captures without launching another original JVM. Raw streams,
prior failures and the original geometry producer's final bookkeeping defect
remain retained. All replay children exit naturally and finish ownership cleanup.

All 464 C files and headers pass formatting. The [source map](reference/piston.md)
keeps original helper projections separate from constructed nonnull-World tests.
Active piston mechanics, complete original World traversal, Entity movement and
whole-game behavior remain unfinished.

The following collision checkpoint predates Piston integration.

The [collision contracts](world/collision/boxes.md) pass 732 checks per
compiler. All 162 MSVC and 164 GCC/Clang configured cases pass without skips,
with numerical Java checks enabled. Linux uses ASan/UBSan/leak checks and
strict floating-point compilation. Tests exercise real GAME owners, all
concrete getter families, multipart ordering, metadata and numeric edges,
below-floor fences, mutable views, detached pooled boxes, permanent-owner
release, late growth/retain failure and retirement of live results with a
foreign source K projection. Eight prepared region records remain on disk;
their slots and timestamps are checked, without claiming full persistence.

The public [getter comparison tool](../tests/tools/world/collision/compare_block_getters.py)
runs a fresh 2,200-row original capture, then compares the 623 successful rows
from its first 672-case getter prefix. Both sides and all three compiled probes
match all 19 record payload fields. Original null World is unused on selected
routes; native real GAME Worlds provide pool ownership. The 49 null-World
failures and remaining 1,528 corpus rows are retained exclusions. Only strict
LF/CRLF framing differs between hosts; coordinates, identities and counters
receive no normalization. Native nearby probes are freshly compared too.
That getter comparison excludes positive Piston geometry, original
nonnull-World metadata/traversal, complete contributions, movement and whole-game
behavior. The separate Piston module records its later verification scope.

The following nearby checkpoint predates collision integration.

The final LF-only correction to one test source was rebuilt and rerun on
all three compilers. Complete regression evidence remains in the preceding
full builds, whose runtime and probe source bytes are unchanged.

The [nearby contracts](world/collision/entities.md) pass 606 checks per compiler.
Fresh MSVC/GCC/Clang builds pass all 161/163/163 configured cases in focused and
complementary partitions, with numerical Java checks and no skips. Linux runs
use ASan, UBSan, leak checks and strict floating-point flags. Each host retains
754 native inputs, 254 dependency files, 225 selected products and 41 captures.

Tests cover actual GAME provider/cache acquisition, packed-key repeated Chunk
identity, slice and candidate order, duplicate holds, exclusion, mutable returned
views, capacity replacement, final Entity release during source clear, native
budget/retain failures and terminal ownership. Private nullable/hold-overflow
controls are labeled native invariants, rather than original gameplay evidence.

The public [comparison tool](../tests/tools/world/collision/compare_nearby.py)
compiles its adjacent reflection helper and runs untouched client/server JARs.
Each fresh original capture has 364 rows per side. The native replay selects
356: 353 successful rows compare exactly, while three nullable cases compare
the reached native failure PC and unchanged/partial destination prefix. Eight
malformed Java array/List cases are retained and explicitly excluded. Native
Registry bootstrap output is checked separately and all raw streams remain
retained. Independent qualification regenerates every input row and joins
process, tool, original JAR, source and compiled-product identities.

These experiments exercise actual Chunk gather projections. Original reflection
sets slice contents and bounds on real null-World constructed objects; native
setup uses real store-owned Chunks, construction/insertion and actual permanent
bounds. They do not compare World construction, provider traversal, complete
collision shapes, movement or whole-game state. The [source map](reference/nearby-entities.md)
records the method boundaries and reproduction command.

The following bounds checkpoint predates nearby integration.

The [bounds contracts](entity/bounds.md) pass 4,601 native checks per compiler.
Fresh final-source MSVC/GCC/Clang builds pass all 160/162/162 configured cases
in bounds-first and complementary partitions, without skips and with numerical
Java comparisons enabled. Linux uses ASan/UBSan/leak checks and strict FP.
Each graph verifies 749 source inputs, 254 dependency pins, 220 products and
40 captures, complete case rows and selected strict compile commands.

The public [original comparison tool](../tests/tools/entity/bounds/compare_bounds.py)
invokes the genuine pinned JAR bodies and the exact final native probes. All
17,388 client and 16,146 server rows match exactly on all three compilers.
An independent audit regenerates the complete corpus and checks every raw row,
command/stream outcome, selected tool and compiled-product join. No NaN
canonicalization or tolerance hides a mismatch. Earlier raw payload failures
remain unchanged; a narrow compatibility operation fixes two-NaN addition.
These are numerical/pool scenarios, without Entity movement, World collision,
ray/Vec3/HitResult/String or full-game qualification.

The requested clang-format settings use attached braces and separate definition
blocks. Applying them changes 308 files among 443 scanned C sources/headers;
the final check passes all 443. All earlier evidence remains retained.

The following snow checkpoint predates bounds integration.

The [snow contracts](world/snow.md) pass all 159 configured MSVC cases and 161
per sanitized GCC/Clang build, without skips and with numerical Java comparisons
enabled. Each fresh build runs the Snow case first, then the complementary
158/160/160 cases using its unchanged executables. Snow passes 380 checks per
host using both Registry sides, four GAME Worlds and sixteen serialized input
Chunks. It checks virtual opacity before a fresh material query, zero-quantity
RNG/ownership behavior, recursive removal and partial effects, light eleven
versus twelve, remote melting and integer boundaries. The stronger generated-
terrain regression passes 98,871 checks, including whole-controller completion,
actual snow and the final flag reset.

Fresh qualification checks all 742 selected source inputs, 254 dependency pins,
215 retained products and 40 captures per host, complete case rows and the
actual Snow process/stream/executable joins. Linux capture collection and a
separate fresh inventory/hash audit run on the native filesystem. Failed earlier
compile/test attempts and their evidence remain retained. All 438 C source/
header files pass clang-format18. These are native constructed scenarios;
saved Snow regions are fixture inputs, and no fresh original snow execution,
original/native replay or arbitrary recursive resource qualification follows.

The following falling checkpoint predates snow integration.

The [falling contracts](world/falling.md) pass all 158 configured MSVC cases
across two sequential partitions and nineteen affected cases on each Linux
GCC/Clang build with ASan/UBSan/leak checks. `entity.falling` passes 230 checks
and `world.falling` passes 300 per host, covering real owners, source ordering,
notifying descent, constructor/publication branches, queue failures and subtype
NBT/provenance. Ordinary gravel geometry passes 6,114 checks per host. Generated
terrain reaches the actual snow-neighbor failure at controller PC2886.

The Windows retry reused unchanged compiled executables after an earlier full
attempt hit disk exhaustion. It ran the six failed tool cases first, then the
complementary 152, retaining both complete streams. Earlier failures and
incomplete stdout after case132 remain historical evidence. The disk-full
period also left empty files in the first GCC captures. A fresh GCC verification
reused unchanged compiled outputs, flushed the filesystem and checked two
complete capture hash passes; the damaged run remains preserved. Each native run
binds the same 739 selected inputs; Windows verifies all 211 retained compiled
products, while each Linux build retains 85 selected products. Linux local runs
cover the affected inventory rather than all 160 configured cases. Formatting
passes all 436 C source/header files. No original falling replay, later Entity
movement/tick or full natural population qualification follows from these tests.

The following controller checkpoint predates falling integration.

The [Overworld controller checks](world/population/overworld.md) pass all 156 configured
MSVC cases and 158 on each sanitized GCC/Clang build, with zero skips and local
JDK comparisons enabled. The new prepared cache scenarios pass 2,219 checks per
host, plus 408 shared falling-flag checks. Both real class sides execute the full
schedule over four saved all-air chunks; the retained driver independently
inspects all eight final Chunk slots. The activation regression reaches the real
gravel-hook frontier and preserves earlier dirty writes without retry.
Full original continuation, all selectors/reentry, falling/snow descendants,
natural terrain and complete persistence remain unqualified. Formatting covers
432 C files/headers.

The following temperature checkpoint predates controller integration.

The [staged temperature checks](world/temperature.md) pass all 154 configured
MSVC cases and 156 per Linux GCC/Clang build, with zero skips and local JDK
comparisons enabled. Linux uses ASan/UBSan/leak checks and fresh byte-verified
native filesystem source/dependency copies. Each host retains 726 unchanged
selected inputs, 254 zlib pins, 194 products and 37 captures. The new
`world.temperature_runtime` case passes 371 checks per host over genuine World,
Dimension, array and allocator owners. Four retained original rectangular
value/auxiliary vectors supply successful numerical expectations; native quota,
raw-write sequencing and FP controls retain their separate scope. No fresh
original experiment or full population/controller qualification follows.

The following live-save checkpoint predates temperature integration.

The [live save integration](world/saving.md) passes all 144 configured MSVC and
146 GCC/Clang cases with zero skips and local JDK comparisons enabled. Linux
uses ASan/UBSan and leak checks with fresh byte-verified source/dependency copies.
Each host retains 678 unchanged selected inputs, 254 zlib pins, 163 products and
32 captures. Formatting passes all 388 C files/headers with clang-format18.
The new `world.saving` case passes 1,003 checks per host, including actual saved
arrays/records, provenance, session and late errors, retry freshness and explicit
native coordinator reload on the same World. It does not establish natural
dedicated startup, Entity persistence or original/native whole-save replay.

The preceding [live TileEntity contracts](world/tile-entities.md) add real Chest/Spawner owners, actual
NBT imports before normalization, Map/List holds, item drops, detailed acquisition
failures and joint native retirement. All 143 configured cases pass on Windows
MSVC and all 145 on each Ubuntu GCC/Clang build, with zero skips and local JDK
comparisons enabled. Linux uses ASan/UBSan and leak checks. Each host passes
468 TileEntity checks and 98,868 provider-activation checks, retaining 672 unchanged
selected source inputs, 254 external zlib pins, 161 products and 31 captures.
Linux source/dependency copies match before and after execution. Clang-format
18 checks all 383 C sources and headers. These native contracts do not complete
live Entity/TileEntity saving or original/native feature replay.

The preceding captured Registry-array and integrated tree/geology checkpoint passes all 142 configured public cases
on native Windows MSVC and all 144 on each sanitized GCC/Clang build, with zero
skips and local JDK comparisons enabled. Each host retains 661 unchanged selected
source inputs, 254 unchanged external zlib pins, 143 products and 30 new capture
directories. Linux runs use fresh byte-verified native source/dependency copies.
This configured public inventory remains smaller than complete local-original
and population acceptance.

The same runs pass 6,110 combined World query, predicate and feature checks,
including captured `Block.p` reference/element controls. Real resource callbacks
exercise cold active use, nested BUSY admission, captured-array reads while
initialization is entered, and retained first-cause retries after failure.
The Registry-only target performs 4,543 runtime literal/array checks. These
checks do not complete live TileEntity ownership, factories, Map/List joins or saving.

At the preceding tree/geology checkpoint,
the [tree](world/population/trees.md), [ore/clay](world/population/ore-clay.md)
and [lake/spring](world/population/lakes-springs.md) bodies are integrated into
`world.queries` before provider-capacity exhaustion. Focused MSVC and sanitized
GCC/Clang runs pass 6,062 combined query, predicate and feature checks, plus
370 membership and 984 ordered-collection checks. Each host retains 661 selected
source inputs and 254 external zlib source pins unchanged before/after. The
focused runs retain 10/21/21 products and one complete capture per host.

These scenarios inspect actual private tree Random/node state, complete lake
arrays, recursive spring ticks, full E/F inventories and source flag/Random
prefixes. The shared block getter now rejects a null current provider even on
cached hits; out-of-height air still precedes that receiver access. Two real
spring-presence publications remain in cache history. The explicit fixture
capacity accommodates them, then later trials exhaust that actual owner and
still verify the exact region inventory and empty capacity headers.

The focused result does not qualify the complete configured suite, original
feature equivalence, the host numeric backend or complete population. Exact
lake geometry, high lava-rim draw counts, unsupported gravel hooks and other
descendants remain explicit limits. See the [tree source map](reference/population-trees.md)
and [geology source map](reference/population-geology.md).

Separate original tree experiments complete ten canonical whole calls: five
forms on each original client/base-server side, seed0, actual height64 and true
source returns. Thirteen direct children exit naturally with zero status; 27
fresh compiled helper classes remain unchanged. All retained array-image bytes,
raw streams, ten JVM class-load/init logs and owned world-file inventories pass
an offline binding audit. These are prepared feature-API observations, not a
helper-free control or native replay. Their scheduler view captures E/F field
identities rather than full members and shared sequence; wider queue comparison
remains pending.

Separate [original geology API experiments](reference/population-geology.md)
retain eight canonical true returns across ore, clay, lake and spring on both
sides. Seven complete calls use one capture epoch; server spring uses a
separate capture-only encoder-limit successor. Their class/stream/array-image
and world-file bindings pass an offline audit. Earlier failed captures remain
retained. These observations do not supply native replay, helper-free controls,
dedicated construction or complete population qualification.

At the preceding plant checkpoint,
the [World-query, predicate and plant-feature contracts](world/population/plants.md)
pass 2,870 checks per host. All 142 configured public cases pass on native MSVC;
all 144 pass on each sanitized GCC/Clang build, including local JDK comparisons.
Run
`ctest --test-dir build -R "^(world.queries|world.entity_publication)$" --output-on-failure`.
Each host retains 651 unchanged selected inputs, 254 unchanged external zlib
source files, 140 products and 30 new capture directories. Linux uses fresh
source/dependency copies whose bytes match the working inputs before and after
execution. Selected executable pins include the compiler, build tools, Python,
Java and javac; they do not cover every backend, header or runtime library.
Tests require six byte-equal region baselines, eight occupied input records,
the exact eight-file inventory and two exact empty provider-capacity headers.
Plant cases include later-layer placement after earlier survival rejection,
ordinary false setters, preserved partial effects and a primed Gaussian cache.
Separate [original queries](reference/world-queries.md)
each record 44 calls and 170 raw Contexts; they supply no native replay or full
population qualification. A separate offline audit completes both positive
side checks and twenty semantic corruption refusals with 45 unchanged inputs.
The complete configured public suite does not cover the complete declared
local-original inventory or establish original/native feature equivalence.

At the preceding checkpoint, the
[Entity publication contracts](world/entities.md#validation-and-limits) passed
within all 66 selected cases on MSVC and sanitized GCC/Clang. Run
`ctest --test-dir build -R "^(world.entity_publication|world.fluids)$" --output-on-failure`.
Publication performs 730 checks per host. Fluid performs 529/528/528 checks in
that host order; actual World Random branches select additional assertions.
Each host retains the same 640 inputs and 57 products, with selected tool
executable pins before/after. Eight publication region files remain byte-equal
to actual saved baselines after refused writes and terminal teardown. The
sixteen-record fluid maintenance round trip precedes its real drop publication.
Separate [original publication observations](reference/entity-publication.md)
complete 21 calls, 44 snapshots and 88 Context records per side, with 12 framing
refusals and full payload/identity joins. They do not supply native replay,
dedicated/player coverage or complete population/save qualification.

At the preceding checkpoint, the
[fluid/support/literal contracts](world/fluids.md#reference-mapping-and-validation-limits)
pass within all 65 selected cases on MSVC and sanitized GCC/Clang. Run the new
cases with `ctest --test-dir build -R "^(world.fluids|world.solid_support|block.registry_runtime_literals)$" --output-on-failure`.
Fluid check counts are 487/487/486 in that host order; actual World Random
branches select additional assertions. Support passes 4,359 and literals 4,409.
Each host retains 634 selected inputs, 56 products and new capture deltas.
Fluid maintenance saves all sixteen records with actual GAME clocks and
independent disk reload; support verifies two actual saves and two whole-file
unchanged limit records. [Original support/presentation observations](reference/world-solid-support.md)
each complete 56 calls, with 132 Context descriptors and eight framing refusals.
They have no native replay or full fluid/population qualification. This is a
selected local run, not the complete local-original inventory.

At the preceding checkpoint, the [World scheduling contracts](world/scheduling.md#native-validation) pass 424
checks within all 60 selected cases on MSVC/GCC/Clang, with Linux ASan/UBSan and
leak detection. Reproduce with `ctest --test-dir build -R "^world.scheduling$"
--output-on-failure`. Real constructed client Worlds cover shared sequence state,
full keys, immediate dispatch, separate queue failures and ownership. All twelve
loaded known-empty records finish actual GAME save/unload maintenance with
timestamps inside the child execution interval. Each host retains 624 selected
inputs and 51 products. Separate original client/base-server experiments each
complete 18 calls and retain39 full contexts; all 18 framing controls reject per
side. The optional present-stone call was skipped on both sides. These original
captures have no native replay or complete gameplay/persistence qualification.

At the preceding checkpoint, the [World mutation contracts](world/mutations.md#native-validation) pass 218
checks within all 52 selected cases on MSVC/GCC/Clang, with Linux ASan/UBSan
and leak detection. Reproduce the new case with `ctest --test-dir build -R
"^world.mutations$" --output-on-failure`. It creates fresh owned worlds and
retains source, outputs and save files through the normal runtime driver.
Prepared arrays, a restored actual q element and nonowning null-array guards
are explicit controls; they do not establish whole population or new
original/native mutation parity. All 618 selected inputs and 44 products per
compiler are retained. Formatting passes 335 C/header files.

The [generated Chunk contracts](world/chunk-objects.md) pass 33,458 checks within
all 38 selected cases on MSVC/GCC/Clang, with Linux ASan/UBSan and leak detection.
They use actual constructed Worlds and store-owned Chunks. Tests cover stable
child/array identities, unchanged block transfer, real reserved-slot and byte
limits, reached registry failure, no-sky and queue partial effects, retired-World
guards, and live generated-to-loaded persistence. Negative q elements and
synthetic nonowning array guards are explicit native controls. All 596 measured
inputs match before/after and retained host copies, with 35 products per host;
formatting passes 313 C/header files. This is native integration and existing
fixture replay, without a new executed-original Chunk comparison or complete
GAME generation, propagation, population or save interoperability acceptance.

The [concrete World height and lighting contracts](world/runtime-lighting.md)
pass177 height and 2,000,382 queue checks within38 selected cases on MSVC,
GCC and Clang. Linux uses ASan/UBSan and leak detection. The queue unit performs
one million-and-first actual append, verifies the complete ordered bootstrap
and overflow transcript, and tests real nonempty pointer-array growth at a
limit that permits retained storage but rejects its allocation peak. Explicit
shared-A scalar controls remain distinct from natural recursion observations.
Height tests preserve disk-only absence, pending history, unsigned bytes,
packed-key sign behavior and asymmetric borders. All 596 code/tool/fixture
inputs match before/after and retained host copies, with 35 products per host.
Formatting passes 313 C/header files. Existing original Biome protocols replay
with synthetic and imported resources. These native client-World contracts
provide no new executed-original World comparison, forced queue stdout-failure
observation, full GAME generation, propagation or population acceptance.

The [WorldChunkManager contracts](world/biome-registry.md#worldprovider-and-worldchunkmanager)
pass 304 noise-backed WorldChunkManager and 386 fixed-manager checks within all 28 selected cases
on MSVC, GCC and Clang. Linux uses ASan/UBSan and leak detection. Tests cover
actual World construction, manager lifetime after World teardown, synchronous
numerical replacement during class initialization, cached publication and
source-ordered fixed-buffer failures. Direct, copy and load/create client
constructors preserve their full registry cause at300/315/398 and stop before
provider setup. All 581 measured inputs match retained host copies, with
28 products per host; formatting passes 298 C/header files. The existing
original graph and imported-resource replays also pass. No new original World,
provider/surface, population or complete persistence comparison follows.

The [Biome registry observations](reference/biome-registry.md) record actual
ordinary initialization on both originals in three JVM modes. Each side
supplies six graph snapshots, 3,824 raw-bit queries and all 4,096 table entries.
Public replay needs no original archives or JVM. All 26 selected cases pass on
MSVC, GCC and Clang, including 101,396 registry, 609 reference-sampling and
33,155 numerical checks. Full graph/query replay passes with synthetic and
imported resources, including ten corruption guards per side. Linux uses
ASan/UBSan and leak detection. All 575 code/tool/fixture inputs match retained
copies, with 26 products per host; formatting passes 292 C/header files.
The larger class owner changes allocation-budget search counts to 11,312,040
array, 103,163 Block and 531,361 Item checks; no assertion was removed.
Full World startup, generation, population and persistence remain unfinished.

The preceding [World registry binding](world/registry.md) passes 22 selected cases on
MSVC, GCC and Clang, with Linux ASan/UBSan and leak detection. This includes
150 new constructed World checks, the existing 4,397 GAME checks, and the
recorded Dimension, registry, recipe/Stack and statistic graph replays.
All 559 code/tool/fixture inputs match before/after and across retained host
copies; 22 products per host are retained. Formatting passes 284 C/header files.
The array unit now reports11,312,060 checks: the added native borrow counter
changes its allocation-budget search, while every selected assertion passes.
No new original World, fresh-generation or full population/persistence result
follows from these constructed cache baselines.

The preceding [recipe initialization](item/recipes.md) checkpoint passes 30 selected
Windows cases and 32 cases per Linux compiler, with Linux ASan/UBSan and leak
detection. Contracts report 2,872 recipe, 556 registry-Stack, 11,312,084 array,
32,892 achievement and 14,566 statistics checks; each explicit Linux locale
case adds one statistics check. Thirty actual original captures cover both
sides, five entry orders and three JVM modes. All ten numeric graphs, ten
catalogs and both numeric Stack projections match on MSVC/GCC/Clang using
imported and synthetic resources. Thirty-six historical observer replays remain
byte-equal. All 555 code/tool/fixture inputs agree before/after, across retained
host source copies and with that checkpoint's source; 32 build products per host are
retained. clang-format18 checks 280 C/header files. This selected run qualifies
the recorded initialization scenarios; full World startup, gameplay,
population and persistence acceptance remain unfinished.

At the preceding checkpoint, the [achievement addition](statistics/achievements.md) had eighteen successful
original stopped-prefix captures, unchanged eighteen-case legacy replay, and
MSVC/GCC/Clang comparisons of all six published graphs plus actual console bytes.
The three-mode JDK PrintStream capture reproduces through the public recorder.
All 26 selected Windows and 28 cases per Linux compiler pass. Contracts report
7,208 achievement and 7,598,064 array checks; fifteen Windows and seventeen
Linux stdout-handle controls pass. Linux uses ASan/UBSan and leak detection.
All 516 code/tool/fixture inputs match before/after and across retained host
copies. This selected run is not a full bootstrap, population or
gameplay-persistence result.

CTest separates public unit/tool tests from explicitly requested reference
comparisons. Public tests do not require Minecraft files, Java, a
display, assets, or an account. Missing private references are unavailable results.
The numerical and collection Java oracles use only the standard library and can
run in public CI without original game files. Original-class math, storage,
noise, climate and terrain comparisons remain local.

The preceding [statistic-array addition](statistics/registry.md) passes 23 selected
cases on native Windows MSVC and 25 on Linux GCC/Clang with ASan/UBSan and leak
detection. Its units report 14,564 statistic checks and 3,841,912 array checks;
each explicit Linux locale regression reports14,565 statistic checks.
All six numeric array/map/list graphs match actual original prefixes from 18
JDI captures. The [formatter](reference/string-format.md) matches 275 captured
cases, 109 typed error operands and all 1,114,112 uppercase code-point values.
Its unit has 613 checks. Integer-set allocator failure coverage passes
15,313,212 checks and retains the historical captured JDK histories.
The imported-resource consumers retain every earlier common-stat, Reader,
Properties, Translation, key and Block/Item comparison. All 495 code/tool/fixture
inputs match before/after and across the three hosts. This selected local run
does not replace the separately recorded complete local matrix. Complete
native bootstrap remains unfinished before recipe PC21 or achievement PC624.

The current [Reader](reference/reader.md) and [achievement-key](statistics/keys.md)
checkpoint passed 14 selected cases on MSVC/GCC/Clang with Linux sanitizers.
All 800 recorded reader owners, 7,136 actions and 19,594 projected rows match,
along with all 446 key entries and 453 lookups from both originals. Native
units report 134,207 reader, 4,299 key and 4,504 translation checks. The selected
run also retains the existing Properties and Block/Item comparisons. Check
counts from native allocation-budget searches reflect the current class-owner
storage size; their actual failure/publication assertions remain active.

The [joined Block](block/registry.md) and [Item](item/registry.md) construction
passes six selected cases on MSVC, GCC and Clang: both `registry_construction`
units, both `registry_base_observation` comparisons, `block.material` and
`core.java_random_profile`. Linux uses ASan/UBSan and leak checks. Item has
530,295 checks covering both entry orders, all 32,000 array cells, subtype and
tool identities, five real Random owners, unchanged retries and actual
allocation-budget publication boundaries. Block has102,659 checks, including
the retained class/PC of a nested failure after another class fails.
The finite original comparisons match all
[33,064 Item rows](reference/item-registry.md) and
[3,950 Block rows](reference/block-registry.md) per side. These are selected
runs; the complete local matrix below remains bound to its recorded source.
Full bootstrap and broader original equivalence remain unfinished.

The [quiet metadata addition](world/blocks.md) passes six selected cases on
MSVC, GCC and Clang, with Linux ASan/UBSan and leak
checks. These cover World construction/GAME, Overworld ChunkProvider construction,
chunk acquisition, packed nibbles and stored chunks. The GAME case now has
4,397 native checks, including actual stored and blank identities, bounds,
packed-key aliases, equal writes, retained acquisition failures and an
in-memory typed codec round trip. All 377 code/tool/fixture inputs remain
unchanged across these runs. No fresh complete-suite or new executed-original
claim is attached to this selected addition.

A following MSVC19.44 compatibility change scopes C4200 suppression to the
standard C17 flexible-array declaration and evaluates material-test conditions
through a local boolean. The material unit, SavedData unit/replay and two World
constructor cases pass on MSVC (0.61s), GCC (0.69s) and Clang (0.70s), with Linux
sanitizers. Counts remain 28,623 material, 196,823 ID, 5,548 prefix and 4,318 GAME
checks, plus 78 original-derived memory rows. All 377 source inputs remain
unchanged across these selected runs; formatting still passes 196 C/header
files. The complete local matrix below remains bound to its recorded source.

The [World construction checkpoint](world/construction.md) at `e227e57` passes all 97 public
cases on native MSVC (103.08s), Linux GCC (243.25s) and Linux
Clang (250.72s). Linux uses ASan/UBSan and leak checks; Windows uses
strict Debug without sanitizers. All 377 code/tool/fixture inputs remain
unchanged across the runs and retained copies. clang-format18 passes all
196 C/header files.

The five new native cases cover 5,548 prefix, 4,318 GAME World, 348 typed Info,
2,225 provider and 35 environment checks. The sixth new case compares all
48,782 original-derived Dimension rows per side, including 48,739 angles,
and executes 28 corruption guards and four native protocol refusals. This
finite standalone observation does not qualify whole-World startup, complete
population, all-route controls or the complete local-original inventory.

Earlier Linux qualification attempts hit outer deadlines in unchanged fixture
guards. Isolated region-live and callback rechecks passed in 27.83s and 87.99s;
timing localized much of the cost to repeated source-preservation reads on
the mounted workspace. Their CTest budgets are now 90s and 180s. Assertions,
fixtures and inner process deadlines stay unchanged. The accepted complete
matrix runs hosts sequentially, with two CTest workers per host; unsuccessful
attempts and diagnostic timings remain retained separately. These are local
results, without a hosted-CI or full original-World claim.

The preceding [SavedData ID checkpoint](reference/saved-data-ids.md) passes 25 selected
storage/runtime checks on native MSVC (66.32s), Linux GCC (139.64s) and Linux
Clang (139.38s), with Linux ASan/UBSan and leak checks. Its new unit passes
196,823 checks per compiler. The memory replay matches 78 original-derived
rows, rejects fourteen altered outputs and executes four protocol refusals.
All 352 code/tool/fixture inputs remain unchanged across these runs;
clang-format18 passes all 176 C/header files. The declared public inventory
was then 91; that selected run made no fresh complete-suite or hosted-CI
claim. Original disk captures and native disk contracts have distinct limits.

The preceding [WorldInfo binding checkpoint](reference/world-info-runtime.md)
passes all 89 public cases on native MSVC (126.50s), Linux GCC (274.28s) and
Linux Clang (272.83s). Linux uses ASan/UBSan and leak checks; Windows uses strict
Debug without sanitizers. Its new `world.runtime_info_bindings` case passes
173 checks, initially selected and again in each complete run. All 339
code/tool/fixture files stay unchanged across the runs. clang-format18 passes
all 172 C/header files. This matrix refreshes the existing Info unit and graph
replay, without adding a new original-game capture or hosted-CI result.

At the Entity construction checkpoint, all 85 public CTest cases passed on
native MSVC (114.62s), WSL GCC (244.09s) and WSL Clang (246.16s). Linux used
ASan/UBSan and leak checks; Windows used strict Debug without sanitizers.
After that matrix, test field macros were adjusted for stable clang-format18
output, retaining all 63 ordered selectors. The 1,276-check Entity unit was
rebuilt and passed again on all three compilers. No production body changed
between those runs. These runs exclude opt-in original-game comparisons;
the fresh original constructor capture and public scalar replay have their own
[evidence boundary](reference/entity-construction.md).

The earlier standalone WorldInfo checkpoint separately passed `world.info` (8,465 checks,
two ordered serialization clock brackets) and `world.info_observation` (750
stable original-derived rows and fourteen rejected verifier corruptions) on
MSVC/GCC/Clang. Linux uses sanitizers. After a GCC test-initializer warning,
the corrected unit was rebuilt and passed on all three compilers; the guarded
replay then passed separately on each. No production body changed between those
checkpoint runs. [WorldInfo evidence](reference/world-info.md) records source/capture limits.
That declared public inventory was 88, without a fresh complete 88-case claim.

The earlier millisecond-clock increment passed five selected clock/Random cases on the same three compilers,
including 251 new `platform.millis` checks and four ordered live OS brackets per
compiler. The [wall-clock record](reference/wall-clock.md) documents its source
binding and limits. This run does not refresh the complete 85-case checkpoint
above; that increment brought the declared public inventory to 86 cases.

| Check | Coverage | Limits |
| --- | --- | --- |
| `world.saved_data_ids` | 196,823 native checks per compiler: complete signed-Short cycle, copied nullable UTF-16 keys, stable counters, raw load/write, independent owners, stale sessions, caught errors, reached partial files and resource bounds | Constructed contracts; original HashMap disk order, forced allocator/stdio failures and actual World startup remain unfinished. Named values have separate tests below |
| `world.saved_data_map_value` | 800 constructed checks per compiler: actual side class, name/dirty/scalar cells, shared colors and record lifetime, exact tag types, signed scale, resize spills, partial failures and bounds | Native contracts; nondefault maps and failure cases have no fresh-original qualification |
| `world.saved_data_named` | 33,144 constructed checks per compiler: side-bound put/get, nullable String keys, aliases and first-identity removal, ordered dirty saves, caught partial loads and stable retained owners | Native manager contracts; source filename/stream/error prefixes, printed diagnostics, unrestricted ordering and Java allocation timing remain unqualified |
| `tools.population_named_data` | 24 Python tests with 132 rejection controls for complete original/native observations, fixture digests/source attribution, typed payloads and owner trajectories | Public validation controls; launches no game or native producer |
| `world.population_named_data_replay` | Fresh native seed23 World with one default MapData, two full saves, separate manager load/cache hit; complete original-derived cache, Info, owner, numerical, NBT and file projection | Minimal project resources; one default value and seed, no Java/JAR execution, nonempty Players, map updates/trackers, source I/O failures or restart |
| `reference.population_named_data` (local opt-in) | Fresh original/native default-map profile on both sides and all three local compilers; 24 boundaries, 72 copied Random records, 360 array descriptors, typed metadata/Chunk/MapData NBT and final disk rereads per side | Same held World and exact extracted resources; excludes broader manager/subtype behavior, nondefault maps, source failure policies, dedicated runtime and gameplay restart |
| `tools.population_dedicated` | Eighteen tests cover lossless packaging, provenance, compression, complete graph, used Random, dedicated fields, roles, paths, queue order, NBT and constructor inputs | Original-only offline invariants; source/classfile qualification remains inherited |
| `world.population_dedicated_replay` | Production dedicated probe, complete original correspondence, actual final file inventory and eight native corruption controls | One seed and seventeen-call schedule; minimal project-authored resources; no Java or archive execution |
| `reference.population_dedicated` (local opt-in) | Fresh original/JDI capture, archive-dependent source audit, measured constructor inputs, exact extracted resources and native comparison | Passes in the [clean MSVC/GCC/Clang checkpoint](reference/dedicated-world-construction.md#committed-checkpoint); one seed, 17 calls and 18 boundaries, with empty Entity/TileEntity/named-data/index collections |
| `world.saved_data_ids_replay` | 78 original-derived memory rows match on MSVC/GCC/Clang; fourteen altered-output guards and four real malformed-input child refusals pass per compiler | NULL-store history only; excludes String argument identity, original disk interoperability and complete manager behavior |
| `world.runtime_info_bindings` | 173 native checks: actual Info/context cell identity, independent copied scalars, failing callback visibility, retained lifetimes, per-Info wrapped region growth, real no-list metadata files and bounded record packaging | Constructed native contracts; no original World constructor/list save, new original handler interoperability, forced allocator/OS failure or general mutable NBT |
| `world.info` | 8,465 checks on MSVC/GCC/Clang: all fifteen fields, source-ordered failure prefixes, copied independent scalars, shared/nullable references, stale cached dimension, lifetime/budget rules, real-clock serializer and shared Player rename | Native/source contracts; no forced allocator/hold/OS failure, general mutable NBT, live-player-list serialization or World/store binding |
| `world.info_observation` | 750 stable rows from one unmodified original run per side match all three compilers; fourteen graph/order/value/refusal corruptions are rejected per compiler | Only 5/3 returned clock rows excluded; native status maps the recorded null-name exception category; no natural World startup or historical-VM claim |
| `block.material` | 28,623 checks for all 28 material result vectors, 14 palettes, 16 slots, stable/distinct identities, shared-alias mutation and independent native owners on MSVC/GCC/Clang; Linux sanitizers | Receiver and native ownership contracts; no full block registry, world or allocation-failure injection |
| `block.registry_construction` | 102,659 native checks for both 96-Block construction paths, retained base/subtype/static identities, shared-profile effects, lifetimes and six allocation-budget boundaries on MSVC/GCC/Clang; Linux sanitizers | Stops FAILED at unfinished statistics; no completed bootstrap, original subtype equivalence or World integration |
| `block.registry_base_observation` | All 3,950 recorded-original base-field/array/reference rows per side match MSVC/GCC/Clang; Linux sanitizers | Finite explicit Block entry stopped by debugger before Item PC3398; excludes subtype/JDK/clock state, initialization phase, full bootstrap and World integration |
| `item.registry_construction` | 530,295 native checks for both entry orders, all 106 named Items and 32,000 cells, subtype/tool/armor/dye state, conditional fire setup, five actual Random owners, retry snapshots and real allocation-budget prefixes on MSVC/GCC/Clang; Linux sanitizers | Explicit unfinished statistics/resource edges; native resource controls do not reproduce Java OOM, and subtype fields are source-derived unit expectations |
| `item.registry_base_observation` | All 33,064 recorded-original base-field/static/array/String rows per side match MSVC/GCC/Clang; Linux sanitizers | Actual nested Item2664 with outer Block3398; excludes phase, subtype/class metadata, JDK/clock/profile state and completed bootstrap |
| `block.material_observation` | 116 captured original client/server rows match exactly on MSVC/GCC/Clang, alongside the material unit in a separate two-case run; [provenance and reproduction](reference/materials.md) | Public replay of one fresh JVM run per original side; no world/bootstrap or historical-VM claim |
| `item.stack` | 93 native construction/read-prefix, identity, provenance, overlay, budget and independent-document checks; Linux GCC/Clang with sanitizers and Windows MSVC without sanitizers | No original or gameplay/container comparison |
| `entity.construction` | 1,276 native checks per compiler for both sources/overloads, all field defaults, owned children, real profile continuation, stack holds, ID wrap, strict FP and fifteen allocation boundaries per source | Native constructor/lifetime contracts; cold first-draw count, JVM resource equivalence and world insertion remain unqualified |
| `entity.item_formula_observation` | Ten cases replay 34 inferred original inputs against 50 directly observed phase/yaw/motion fields through the actual production scalar seam, plus three CLI refusals | Scalar formula replay only; no injected constructor entropy or whole-field parity; [provenance](reference/entity-construction.md) |
| `world.runtime_profile-and-entity-bindings` | 104 checks per compiler using real stores/profiles/runtimes; nullable binding, typed diagnostics, RAW profile mismatch and READY/failed persistent world holds | Existing loaded-world foundation; no original World constructor order, collection insertion, registry or TileEntity behavior |
| `world.scheduled_membership` | 329 native full-key collision, duplicate identity, held-alias, time-wrap, growth-budget and output-preservation checks; Linux GCC/Clang with sanitizers and Windows MSVC without sanitizers | Membership layer only; no world scheduler, original comparison or forced allocator failure |
| `world.scheduling` | 424 checks using actual client Worlds, shared sequence owners, full keys, immediate ticks, RAW Info, separate F/E failure effects and twelve actual maintenance saves; MSVC/GCC/Clang with Linux sanitizers | Client native contracts; separate original observations have no native replay; tick draining, nonempty tick descendants and scheduled persistence remain unfinished |
| `world.scheduled_ordered` | 940 native identity, successor-hold, deletion-history, mutable-key, limit and output-preservation checks on GCC/Clang/MSVC | Finite collection contracts; no world drain/reentry or forced allocator/hold failure |
| `world.scheduled_ordered_replay` | All 13,584 captured JDK public-API steps match GCC/Clang/MSVC; immutable expected trace and provenance are checked | Captured Temurin17 profile with project-owned comparable records; no original game classes, Java6 or whole-world qualification |
| `tools.scheduled_ordered_protocol` | 101 constructed native protocol cases pass on GCC/Clang/MSVC, covering numeric/ID bounds, line endings, control bytes, the 160-byte line limit and exact failure output | Probe boundary only; no JDK/assets, operation-limit stress or world behavior |
| `core.java_gaussian_replay` | All 14,013 immutable JDK result/full-owner-state events match GCC/Clang with sanitizers and native MSVC; includes seeded Gaussian histories and positive-finite strict log/sqrt | Captured Windows Temurin17 profile; no constructor entropy, clocks, original game classes or exhaustive input claim |
| `core.java_gaussian` | 85 captured-result/cache contracts pass on GCC/Clang/MSVC, including stale bits after reseed, signed zero, no-draw hits, owner copies and strict-math boundaries | Explicit seeds and admitted FP environment only; no constructor entropy or arbitrary math-input claim |
| `tools.java_gaussian_protocol` | 157 exact native cases pass on GCC/Clang/MSVC: seed/ID/bound limits, malformed math, line endings/control bytes, 160/161-byte boundaries, full cache snapshots and exact rejection prefixes | No operation-limit stress, changed-FP experiment, JDK or original-game execution |
| `platform.nanotime` | 172 Windows / 173 Linux checks pass on MSVC/GCC/Clang: exact conversions, native OS brackets, unchanged outputs/clock storage and controlled unsupported MXCSR states | Native clock contracts; no original nanoTime/QPC conversion or timing-performance proof |
| `platform.millis` | 251 checks pass on MSVC/GCC/Clang: signed epoch/unit conversions, checked ranges, output guards, six FP-control variants and four ordered real OS brackets per compiler | Native wall-clock contracts and pinned upstream source; no forced OS failure, installed-library bridge or World-constructor qualification |
| `platform.nanotime_conversion` | 17,769 checks over 4,866 actual Java scalar vectors pass on all three compilers | Java operator formula and explicit native range policy; no clock sampled by the Java helper |
| `core.java_random_profile` | 191 native ownership, budget, failure-latch, constructor-commit, cold-holder contention, atomic Math and FP checks pass on all three compilers | Native contracts; no original-game startup or cross-language concurrent scheduling proof |
| `core.java_random_constructor_observation` | 18 checks pass on MSVC/GCC/Clang for recorded constructor inputs through the production tail and plain Random continuations | No production clock sample, shared-uniquifier advance or atomic Math-holder replay |
| `world.overworld_generator` | 99082 public checks for composed generation, fresh lifecycle flags, borrowed ownership, unpublished identities, mutable materials, repeated results, populated-cache resets, coordinate/resource preflight and allocation-failure preservation | Finite ordinary Overworld generator; no cache acquisition, population or propagation |
| `world.chunk_acquire` | 3945 constructed checks recorded in development for load/generate/fallback, gates, pending membership, publication, activation, population gates, recursion, local leases and partial failures | Lifecycle additions pass the complete exact-source suites; injected effects remain separate from genuine gameplay reachability |
| `core.java_int_set` / `world.chunk_pending` | 6913747 / 35495 constructed checks for bounded history, tree bins, removal and mediated pending mutations | Modern-JDK history domain; no historical Java6 claim |
| `core.java_int_set_replay` / `world.chunk_pending_replay` | Seven captured JDK histories, 574 operations, 588 complete responses and seven rejection controls per replay | Actual public Integer/HashSet APIs; game unload selection has separate original evidence |
| `world.chunk_lifecycle` | 12371 constructed checks for eligibility, 24/25 cutoff, live/reentrant traversal, detachment, 100/101 unloads, failures and leases | Development count; callback bodies are explicit external contracts |
| `world.runtime_*` / `world.lifecycle_protocol` | Fresh native owned worlds, retirement/capacity recovery, generated retention, session errors and 67705 protocol checks | Constructed values; native fatal storage policy and empty runtime records are explicit restrictions |
| `world.lifecycle_callbacks_replay` | Three original-derived finite cases, 61 callback pairs, full arrays/headers, 39 response mutations and seven native input rejections | Original raw decoder output is imported; Boat/Sign bodies and world deferred cleanup are external |
| `reference.lifecycle_*` (local opt-in) | Ten fresh paired original/control profiles with strict class-file/clock/provenance validation and native comparison; nonempty native activation refusal also preserves copied files | All ten profiles pass in the qualified Windows v10/GCC v9/Clang v9 suites; see [exact-source ledger](reference/lifecycle.md#exact-source-lifecycle-checkpoint) |
| `tools.acquire_reference` | 23 original-protocol and execution guards covering complete events, object ownership, intermediate cache contents, query order, Random states and unavailable/failure classification | Java-free fixed three-context protocol corpus |
| `tools.acquire_fixture` | Five lossless corpus, provenance, compression, MCA1 import and original-only export guards | Retained original expectations; no original execution |
| `tools.acquire_interop` | Three continuous C inputs, 20 operations, five generated chunks and 5120 exact queries; malformed binary rejection | Actual retained-provider composition with fresh-world load misses; no population body or disk decoder |
| `reference.chunk_acquire` (local opt-in) | At 9a50ac6, genuine persistent client and dedicated-owner constructors, retained providers, loader misses, 20 operations, 5120 query pairs, 252 lifecycle events, 40 inventories and three complete untouched controls pass on MSVC/GCC/Clang | Finite seed23 constructor/API corpus; successful-load and natural population callback comparisons remain separate |
| `tools.callbacks_reference` | 24 Java-free execution and original-protocol guards, including setup-only unavailable proofs, full events/state/owners, loaded-time and population boundaries | Retained four-context original evidence; no original execution |
| `tools.callbacks_fixture` | Ten bounded fixture, provenance, preparation, complete MCC1/expected projection and strict JSON guards | Original-only expectations; fingerprint-only public method proofs |
| `tools.callbacks_interop` | Four genuine continuous inputs, 12 operations and 16 external callbacks, plus four constructed cases and 28 malformed/state/owner guards | C computes coordinator transitions; observed external effects within the cache/world boundary are explicitly replayed |
| `reference.chunk_callbacks` (local opt-in) | Genuine successful loads and natural population in persistent base worlds; 394 lifecycle events, 24 inventories, preserved saved baselines and four complete untouched controls | At 28a55b5, all three local toolchains and independent acceptance audit pass; no C decoder or terrain-feature body implementation |
| `storage.region`, `tools.region_inspect`, `tools.region_capture`, `tools.region_live`, `tools.region_probe` | Read-only storage/CLI, historical replay guards, 17 live-protocol guards and real Unicode stdin paths | Local record inspection; no world schema, global addressing or writes |
| `reference.region` (local opt-in) | All 49 queries per side with fresh copies, exact controls, complete metadata and bounded diagnostic differences; exact 092301ae MSVC/GCC/Clang checks and independent audit pass | Eight compatible cases and 41 explicit malformed/diagnostic departures; no original error-parity claim |
| `tools.overworld_reference` | Production helper schema, source/provenance, prerequisite and preservation guards | Synthetic checks; no original methods run |
| `tools.overworld_interop` | Lossless retained original baselines and complete sequential C generation replay | Fixed four-seed corpus; eight continuous nine-call inputs pass |
| `reference.overworld_generation` (local opt-in) | All four seeds and nine calls per side match in three pairings on MSVC/GCC/Clang at a08c120; complete local/world state, 73728 ordered query pairs, 1224 stage events, 144 inventories and eight untouched controls per build | Fresh finite headless base-world contexts; unpublished normal entry within the finite cave-scheduler domain; no dedicated-server cache lifecycle or population |
| `world.chunk_finish` | 3259 constructed checks for packed cache aliases, publication visibility, unsigned heights, original admission, query order, dirty effects and rejected-call preservation | Valid nonnull cache state; no loader, generator or population lifecycle |
| `tools.finish_reference` | Corpus, packed-key, wrapped-query, boundary and fixture omission guards | Synthetic helper checks; no original methods run |
| `tools.finish_interop` | Twelve captured original inputs, 24576 exact query records and 48 complete data/queue stages | Six fixed fresh-world cases with two passes; no propagation or complete cache lifecycle |
| `reference.chunk_finish` (local opt-in) | Actual original entry/exit traces, complete retained local/cache/queue snapshots and untouched controls, independently compared in three pairings | Finite headless marker inventories; normal finishing on the fixed corpus only |
| `world.light_queue` | 72 observed merges, complete live queues across 43 requests per original side, storage/alias/failure contracts and the million-entry abort | C queue storage after admission; no C world admission or propagation |
| `tools.light_reference` | Five parser, ordering, rejected-request preservation and old-JDK prerequisite guards | No original methods run |
| `reference.light_queue` (local opt-in) | Actual original merge methods and world queue overloads, complete ordered queues, unchanged world/cache state and actual million-entry abort | Replays each observed baseline/admission result; full world finishing remains open |
| `core.java` | 146 fixed arithmetic/cast/Random edge and captured-oracle checks | No game simulation or game random-consumption ordering |
| `core.math` | 903 checks: all observed lookup/floor cases, complete-table fingerprint, 37 exact entries, repeated initialization and immutable reads | Float table and cast/compare floor only; sampled scalar inputs, measured native backends |
| `core.mutf8` | 596848 checks, including every UTF-16 unit, accepted byte forms, malformed input and unchanged outputs | Payload codec only; NBT and packet framing are distinct |
| `storage.nbt` | 394978 checks for all original tag types, boundaries, retained state, ownership, budgets, errors and deterministic mutations | Raw tags only; no world schema or compression |
| `storage.compression` | 2351 checks for gzip/zlib round trips, headers/trailers, ownership, byte/allocation/member limits and mutations, including failed large-output growth | Memory containers only; no region/world files |
| `storage.level` | 1055 checks for exact metadata types/defaults, UTF-16 ownership, explicit clocks, opaque fields and bounded failure preservation | Metadata codec; filesystem behavior is separate |
| `storage.region_writer` | 431 runtime checks and two compile-time assertions for owned image allocation/reuse, exact-boundary sector counts, retained bytes, growth and failure atomicity | Memory images only; no native file replacement or clock source |
| `world.stored_chunk` | 67681 checks for stable state/array ownership, fixed schema shape, transient defaults, normalization and opaque edit guards | No entity/TileEntity factories, registration or subtype simulation |
| `world.noise` | 4850 checks: seeded permutation/state, independently traced original scalar/bulk/octave observations, zero sizes/layers and unchanged invalid-call outputs | Perlin/octave primitives only; no complete terrain or simplex biome noise |
| `world.simplex` | 5005 checks: observed constants/state/grids, mixed constructor ordering, original numerical boundaries, independent/default octave factors and unchanged rejected-call state/output | 2D simplex primitives only; no biome climate/classification or complete terrain |
| `world.biome` | 33155 checks: all 4096 observed table cells, 212 float and 79 double cases, climate vectors, buffer growth/suffixes, staged allocation rollback and unchanged rejected-call state | Climate/classification module; no world startup, terrain or complete biome behavior |
| `world.biome_registry` | Actual shared objects, field/list/Class identities, literal selectors, cold/warm and retained failure contracts | Class bootstrap and ordinary helpers; no World binding or gameplay |
| `world.biome_reference_sampling` | Cold, warm, partial channel/class failure, array reuse and whole-call lifetime contracts | Direct square sampler with native bounds; no World generation or surface join |
| `world.biome_runtime` | 304 checks: constructed Worlds, same-registry binding, actual cache and pointer results, callback replacement, retained failures, all three client constructor cause frames and manager lifetime | Native integration and existing climate fixtures; no new original World observation or generation |
| `world.fixed_biome_runtime` | 386 checks: both sides and fixed kinds, cold l/m setup, rectangle/empty/suffix effects, natural allocation/fill failures, aliases and registry retirement | Native/source contracts; no fabricated recursive null-e state or Java OOM/GC timing |
| `world.temperature_runtime` | 371 checks: retained original temperature/auxiliary bits, actual noise-backed/fixed owners, null/empty/reuse/growth, suffixes, manager/root retirement, real late c/output quota effects and FP ordering | Concrete method and native ownership controls; no fresh original OOME, provider w/controller, snow or natural population qualification |
| `world.overworld_population` | 2,219 prepared native checks: real complete cache-triggered schedule on both class sides, full all-air Chunk images and eight saved slots, w/ledger identity, cold resource failure, cache hits, leases and aliases after provider retirement | Native controller/ownership scenarios; full original RNG continuation, all selectors/reentry, falling/snow descendants and natural terrain remain unqualified |
| `block.registry_falling` | 408 checks over actual declaring-class initialization, shared flag access, complete first/cached causes and genuine entered-resource BUSY calls on both sides | Shared flag contract; later FallingSand Entity ticks and physics remain unfinished |
| `world.biome_registry_observation` | Complete original graph/query streams, explicit byte/table controls and corruption guards | Finite Biome bootstrap and methods; no Java Throwable identity or full World startup |
| `world.terrain` | 535745 checks: three full original-captured density/base fixtures, constructor state, retained suffixes, interpolation ordering and unchanged rejected-call output | Density and base blocks only; complete terrain requires later passes |
| `world.surface` | 1114102 checks: seven complete paired-original fixtures, direct/reseed contexts, independent Random schedules, sea/material/bedrock/sandstone controls and failure preservation | Overworld surface pass only; constructed controls are separate from original fields |
| `world.caves` | 2021832 checks: ten complete paired-original fixtures and 30 captured passes, reseeding, fresh cache initialization, owner isolation, suffix/table preservation and C argument/coordinate controls | Overworld cave pass; protected geometry controls have separate evidence |
| `world.caves_geometry` | 2917405 checks: 44 paired-original protected cases with full buffers and Random continuations, raw bits, draw-count inference, suffixes, canaries and independent owners | Private valid room/path domain only; no public scheduler coverage |
| `world.chunk_data` | 101534 checks for fresh/repeated initialization, unchanged rejected outputs, capacity suffixes, packed-coordinate bounds and extreme-opacity preservation | C ownership/argument contracts; original local-state comparisons are separate |
| `world.chunk_nibbles` | 414 checks against 16 observed setters, complete retained packed bytes and two capacity variants | Packed-array access and preservation; no chunk lifecycle |
| `world.chunk_reference_data` | 335 checks across five paired-original fixtures, 20 stages, 100 complete arrays and ten rebuilds | Local voxel state only; full finishing world effects are separate |
| `tools.noise_reference` | 4 generated prerequisite/report/path/symlink/hard-link regressions | No original classes run; filesystem link cases skip only if unsupported |
| `tools.simplex_reference` | 5 generated prerequisite/hash/report/path/link regressions | No original classes run; link cases skip only if unsupported |
| `tools.biome_reference` | 5 generated prerequisite/hash/report/path/link regressions | No original classes run; link cases skip only if unsupported |
| `tools.density_reference` | 6 generated prerequisite/hash/report/path/link and mismatch-before-unavailable regressions | No original classes run; link cases skip only if unsupported |
| `tools.surface_reference` | 6 generated prerequisite/hash/report/path/link and failure-precedence regressions | No JVM/C/original process runs; link cases skip only if unsupported |
| `tools.math_reference` | 10 generated prerequisite/hash/report/path/alias/link, parser and failure-precedence regressions | No JVM/C/original process runs; link cases skip only if unsupported |
| `tools.caves_reference` | 24 schema/table/report/path/link, live-rotation and failure-precedence guards, including strict final inventories and renamed-script rejection | No JVM/C/original process runs; link cases skip only if unsupported |
| `tools.caves_geometry_reference` | 18 schema/pattern/continuation/table/report/path/link and failure-precedence guards, including renamed-script rejection | No JVM/C/original process runs; link cases skip only if unsupported |
| `tools.nibbles_reference` | 18 source/protocol/array/path/prerequisite and failure-precedence guards, including aliased temporary directories | Synthetic protocol checks; original methods are not executed |
| `tools.chunk_data_reference` | 14 schema, array, cache/queue growth, preservation, path, source-attribution, compiler-option, completed-measurement and composed live-child/limit guards | Synthetic protocol checks and an owned Python child; original methods are not executed |
| `tools.compression_interop` | 127 exact payload/framing records between C and Python gzip/zlib, including all optional header field combinations | Container interoperability, not original gameplay |
| `tools.level_reference` | 32 guard methods, 80 original-derived codec comparisons and 6 separate C preservation-policy checks | Frozen original observations; fresh handler/native-world acceptance is separate |
| `tools.region_write_reference` / `tools.region_write_interop` | 30 guard methods and four complete original-derived image profiles with 34 write attempts | Raw images and explicit observed clock inputs; no original GC timing or failed-I/O parity |
| `tools.chunk_storage_reference` | 34 guard methods and 268 C records: 196 original-derived comparisons/departures plus 72 preservation/refusal checks | Fixed-shape supported records; opaque retained data is not live entity simulation |
| `tools.regions_reference` / `tools.regions_interop` | Four guard methods and seven native filesystem scenarios, including 16 malformed/bounded protocol controls | Nine global mappings are original-derived; remaining scenarios check constructed C contracts |
| `tools.world_store_interop` | Seven scenario groups using 52 paired-original metadata inputs, 56 paired chunk imports and constructed session/rollover/acquisition controls | Native contract checks; separate copied-world and exact-source acceptance passes at 9ad690d |
| `tools.world_storage_reference` | 74 Java-free constructed disk, full-state, clock, opaque-data and capture-lifecycle guards | Validation of the comparison harness; fresh original execution is separate |
| `tools.import_assets` | 16 generated-fixture tests for copy/manifest, missing/hash/path/link/size/overwrite checks | No original assets in fixtures; canonical sound contents unverified |
| `reference.java_semantics` (opt-in) | 135768 exact C versus Java records, including float bit patterns | Current installed JVM primitives; not original-client/server game-state parity |
| `reference.java_int_set` (opt-in) | Seven standard-library Integer/HashSet histories compared with native collection and pending-set replay | Selected modern JDK behavior; no historical Java6 claim |
| `reference.math` (local opt-in) | All 65536 raw table entries and 366 scalar calls in three independent pairings; table preservation controls | Original math methods only; no world setup, cave geometry or full input-space claim |
| `reference.nbt` (local opt-in) | Per original side: 194 reads, 40 original writes, 12 packet controls, 157 original-to-C and 435 original re-reads | Selected JDK; 4 malformed negative-list departures and 20 order-only differences recorded separately |
| `reference.compression` (local opt-in) | 80 containers, 22 C encodes; per side 181 baseline records, 65 original gzip reads, 8 original writes, 35 original-to-C and 38 C-to-reference transfers | 36 explicit malformed-container departure records; no copied-world compatibility claim |
| `reference.noise` (local opt-in) | Per side 783 requests, 140218 exact double values, 399872 permutation entries and 3132 following Random longs; three separate pair comparisons | Scoped procedural noise; no chunks, population or lighting |
| `reference.simplex` (local opt-in) | Per side 812 requests, 204923 exact double values, 348160 permutation entries and 3248 following Random longs; actual short/extended overload and factor/suffix controls | Scoped 2D numerical methods; consumer-like inputs do not establish biome results |
| `reference.biome` (local opt-in) | Actual catalogue/table, direct float and quantized double selectors, processed temperature and biome grids with stateful buffer sequences | Explicit-seed numerical fixture; no executed world constructors or terrain |
| `reference.density` (local opt-in) | 150 exact snapshots per side, 82 original density/scratch recomputation checks; all constructor, climate, density and base state across three pairings | Overworld only; no surface, caves, population or complete chunk parity |
| `reference.surface` (local opt-in) | 290 exact snapshots per side, 105 original state/material/density/suffix controls and 20 apply-field controls | Measured base/surface contexts; no complete chunk/cave/finishing compatibility claim |
| `reference.caves` (local opt-in) | Ten complete cases, 30 calls and 50 snapshots per participant; all state, blocks and Random observations in three pairings | Three pairings pass on MSVC/GCC/Clang at the recorded source; no complete chunk claim |
| `reference.caves_geometry` (local opt-in) | 44 separately labeled room/path controls, full input/output buffers, Random continuations, table and suffix controls; shared-draw consumption inferred by unique continuation matching | Three pairings pass on MSVC/GCC/Clang at the recorded source; valid private geometry domain only |
| `reference.nibbles` (local opt-in) | Original constructors, two complete getter sweeps and 16 setter snapshots compared independently in three pairings | Valid local packed-array access; explicit C invalid-argument behavior has separate tests |
| `reference.chunk_data` (local opt-in) | Five fresh/repeated input pairs, complete local arrays/heights, opacity and retained-object controls | Genuine original cache/queue diagnostics are retained separately; no C world lifecycle or propagation claim |
| `reference.level` (local opt-in) | Actual original info codecs and metadata handlers, exact types, fallback, clocks, rotation and session observations | Pure codec comparison passes at 9ad690d; native world-owner acceptance is separately recorded in storage evidence |
| `reference.region_write` (local opt-in) | Actual original region image writes, full images, allocation/growth and independently bounded timestamp fields | Global filename/cache observations do not prove original global read/write local-slot mapping |
| `reference.chunk_storage` (local opt-in) | Actual original raw chunk codecs, region loaders and serializers in genuine worlds, with complete arrays and typed opaque data | C activation of nonempty entity/TileEntity data remains refused |
| `reference.world_storage` (local opt-in) | Original-created copied worlds through C and C-created containers through both originals, fresh C reloads, both storage dimensions and nonempty Boat/Sign passthrough | Accepted finite copied-world comparison at 9ad690d; no gameplay dimension transition, C entity activation or full save scheduling |
| Format check | `.clang-format` applied to current project C source and headers | Style only |
| Original JAR inspector (local) | SHA-1/SHA-256, bounded archive/class-header/CRC metadata | Not cryptographic signature trust or JVM verification |
| Original server smoke (local) | Fresh-world loopback offline startup/save/stop | No client joins or C server implementation |

Enable both Java checks with `-DMC_ENABLE_JAVA_REFERENCE_TESTS=ON`; this profile
requires JDK17 or newer. If requested and no suitable JDK is discoverable,
configuration fails clearly. If a prerequisite disappears before execution,
the probe reports `UNAVAILABLE`, exit77,
which CTest marks skipped. Inspect skips separately from passing comparisons.
The standalone numerical helper also returns77 for missing tools or its C
executable, and returns1 for execution errors or mismatches. It only normalizes
platform text newlines; numeric records and floating bit patterns must agree exactly.

The separate debugger identity regression uses JDK17+ with `jdk.jdi` and synthetic
target objects. It needs no original archives or assets:

```sh
python tests/tools/cache/check_controller_mirrors.py --work-dir build/controller-mirrors
```

It exercises the lifecycle controller's actual serialization and identity-marker
methods across debugger collection, including objects observed before their
helper labels arrive. Passing requires completed debugger disposal of separate
control mirrors, stable recorded identities, bounded mirror retention and
duplicate-label rejection. Each run retains its reports and protocol trace in a
fresh capture directory. CI runs this command separately from CTest; missing
tools, inconclusive collection and mismatches fail the command.

The lifecycle interval regression needs only Python and no original assets:

```sh
python tests/tools/cache/check_lifecycle_intervals.py
```

It compiles the validator's actual interval checks and verifies their operation,
role and profile bindings. The observed dedicated101-chunk profile permits a
600-second helper interval, matching its controller budget. Other profiles and
control, preparation and constructor intervals retain their 180-second bound.
The check also rejects events outside their own sampled interval. CI runs it
separately from CTest; full original capture validation remains required.

NBT comparisons require JDK11 or newer and both pinned supplied JARs. Enable
`MC_ENABLE_NBT_REFERENCE_TESTS` and set `MC_REFERENCE_CLIENT_JAR`,
`MC_REFERENCE_SERVER_JAR` and `MC_REFERENCE_TESTED_COMMIT` to the exact source
commit used to build the C probe. Missing, mismatched or unsupported prerequisites
produce exit77 and skipped status, not parity success. The manifest records
an omitted commit as unrecorded. Comparison execution errors return 1. Reports
replace old running/unavailable/fail results; output paths containing inputs or
sources are refused. See [the original-class procedure](reference/nbt.md).

Compression comparisons use the same supplied-JAR paths, JDK11 requirement and
commit field. Enable `MC_ENABLE_COMPRESSION_REFERENCE_TESTS` separately. The
[compression procedure](reference/compression.md) records original wrapper
behavior and distinguishes NBT success from full container validation. Public
cross-reader tests use only generated fixtures and Python's standard library.

Noise comparisons use `MC_ENABLE_NOISE_REFERENCE_TESTS`, both pinned JARs and
the same exact-source commit/JDK settings. Requests exercise actual original
sampler methods through a project-owned reflective probe. The helper compares
finite double bits and state without tolerances; missing references return77.
See [noise evidence](reference/noise.md) for method anchors and remaining scope.

Simplex comparisons separately use `MC_ENABLE_SIMPLEX_REFERENCE_TESTS` with the
same supplied-JAR/JDK/commit settings. They invoke actual original grid overloads,
record initialized constants and compare exact state/results without a finite-bit
tolerance. Mixed Perlin/simplex prefixes test subsequent Random consumption.
See [simplex evidence](reference/simplex.md) and its [interface](world/simplex.md).

Climate/biome comparisons use `MC_ENABLE_BIOME_REFERENCE_TESTS` and the same
supplied-JAR/JDK/commit settings. The fixture invokes actual original protected
manager constructors and original seeded octave objects, then untouched valid
sampling methods. It records exact numerical arrays, object labels and buffer
retention/alias state. Class initialization diagnostics are retained separately
from protocol output. Client-only raw temperature is compared separately from
the shared client/server cases. See [biome evidence](reference/biome.md) and
[ownership and limits](world/biome.md).

Overworld density/base comparisons use `MC_ENABLE_DENSITY_REFERENCE_TESTS` with
those same supplied-JAR/JDK/commit settings. The helper constructs real untouched
original world contexts in fresh ignored directories, then fresh Overworld generators.
It refreshes each original manager's16?16 processed climate before sampling.
Full constructor state, retained spans, exact double bits and base bytes must
agree between C/client, C/server and client/server. The internal original base
pass density is checked against the separately observed density. See
[density evidence](reference/density.md) and the [terrain interface](world/terrain.md).

Overworld surface comparisons use `MC_ENABLE_SURFACE_REFERENCE_TESTS` with the
same private inputs and source settings. They distinguish actual constructor
continuation from mutable live Random, compare prepared chunk-reseed contexts,
and check current material attributes, complete fields/blocks and suffixes.
Genuine server constructor setup can itself generate chunks; measured calls
use a fresh generator afterward. See [surface evidence](reference/surface.md)
and [ownership/operations](world/surface.md).

Overworld cave comparisons use `MC_ENABLE_CAVES_REFERENCE_TESTS` with both supplied
JARs, a JDK containing `java`, `javac` and `javap`, and the exact-source commit
field. The natural helper prepares genuine climate/base/surface inputs and
invokes the actual public scheduler three times per case. The C probe emits
its complete table bits; the helper measures their digest before comparing
snapshots. Missing setup is unavailable, while differences, incomplete controls
and measured-stage timeouts fail. See [cave evidence](reference/caves.md) and
the [interface contract](world/caves.md).

The same option enables `reference.caves_geometry`, which creates no worlds and
tests protected room/path calls on separately labeled owned buffer patterns.
These cover eligible and retained block bytes, interior/shell water, lava and
addressed-Y boundaries, grass repair, rooms and inferred branching. Complete
buffers and observed Random continuations compare independently in all three
pairings. Public helper tests reject renamed executing scripts before report
creation so recorded source attribution identifies the helper actually run.

Packed-array and chunk comparisons use `MC_ENABLE_NIBBLES_REFERENCE_TESTS`
and `MC_ENABLE_CHUNK_REFERENCE_TESTS` respectively, with both supplied JARs,
JDK11+ and the exact source commit used for the C probes. The chunk corpus
includes air/stone transitions, asymmetric boundary/material controls and
two frozen original post-cave buffers. It records complete world-height/cache
and queued-light diagnostics without draining lighting. Read the additional
input requirements and commands in [chunk reproduction](reference/chunk.md).

Use `ctest --test-dir build -L public --output-on-failure` for public tests.
Use `ctest --test-dir build -L reference --output-on-failure` for enabled Java
checks. For multi-configuration Windows builds add `-C Debug`.
`BUILD_TESTING=OFF` builds the C libraries and pinned zlib without Python or Java discovery.

`MC_ENABLE_STORAGE_REFERENCE_TESTS` enables the four persistence comparisons
above with JDK17+, both pinned supplied JARs and the exact-source commit field.
The public storage checks replay original-only fixtures and constructed C
policies without Java. Read [storage evidence](reference/storage.md) for raw
producer attribution, full-state comparison boundaries and deliberate malformed
input restrictions. Fresh reference worlds and copied-world experiments stay
under owned ignored directories; no personal world is used as writable input.

Storage checkpoint `9ad690d83592f127b9bb39d7233e8eef06fd0029` passes all 71
selected tests without skips on native MSVC and WSL GCC/Clang, with Linux
ASan/UBSan. Independent audits bind source/tools/executables/build inputs,
original captures and supported world-state/control/byte-preservation results.
Hosted checks pass 59 public/numerical tests per compiler and formatting for
111 C/header files. See the [exact checkpoint](reference/storage.md#exact-source-storage-checkpoint)
for timings, all twelve new capture hashes, audit hashes and finite limits.

Full normal finishing uses `MC_ENABLE_FINISH_REFERENCE_TESTS`, JDK17+ with
`jdk.jdi`, both supplied JARs and the exact source commit field. The controller
observes actual world-height entries and matching return values during two
consecutive passes. Four suspended marker inventories check thread roles and
original-loader frames; these are finite headless observations. Each traced
run must match a separate untouched control byte-for-byte across complete
snapshots. See [finishing evidence](reference/finishing.md) for the corpus,
loopback debugger, captured state and remaining cache/propagation work.

Complete unpublished Overworld generation uses `MC_ENABLE_GENERATION_REFERENCE_TESTS`
and the same JDK17+/`jdk.jdi`, supplied-JAR and exact-source settings. Its C target
is `mc_overworld_generation_probe`; the opt-in test is `reference.overworld_generation`.
The verified corpus retains one fresh generator through nine ordered calls for
each seed23, 24, 26 and 51, including repeated, negative, packed-key-alias,
world-border and accepted cave-domain endpoint coordinates. It compares complete
data, queues, climate/scratch, all 82 terrain layers and separate Random
continuations, plus1024 ordered height queries per call. Each original traced
run needs a byte-equal untouched control. See [generation evidence](reference/generation.md)
and the [generation contract](world/generation.md) for exact capture hashes,
source attribution and observation bounds. The measured server context is base
world `dj`/cache `jb`; actual `MinecraftServer` construction uses `dp`/`he`.
The current results do not cover a running dedicated server's cache lifecycle.

At source `a08c12056a06261ed01d9f66999459f7ce9543b4`, the suite contains 35
public tests, or 36 with the numerical Java oracle. The selected original
finishing, light queue, chunk, nibble and Overworld generation comparisons bring
that configuration to 41 tests. These are exact-checkpoint counts; later
cache/region additions on the active branch need their own validation.

## Shared Random profile reproduction

The [profile reference](reference/random-profile.md) records the native contracts,
public fixtures, exact capture hashes and commands for both scalar conversion
and instrumented constructor capture. The native targets use committed data
without Java or original game files. All four new targets pass within the
complete 80-case public suite on native MSVC strict Debug and Linux GCC/Clang
with ASan/UBSan and leak checks. Windows runs use no sanitizers. This checkpoint
does not include opt-in original-game comparisons.

Both capture scripts require the pinned Windows Temurin17.0.17 installation
and fresh output directories. Scalar capture compares three complete JVM-mode
outputs; constructor capture records one instrumented `-Xint` execution whose
clock samples change under debugger pauses. Its full nanoTime returns are not
raw QPC measurements. Game constructor history and production population/world
wiring remain separate work.

## Lifecycle reproduction and qualification

The public tests exercise Integer-set and mediated pending history, live
acquisition/save/detach/unload contracts, native runtime ownership and the
original-only nonempty callback fixture. Constructed failures/reentry and JDK-only
histories remain distinct from genuine game observations. Boat/Sign callback
replay imports observed decoder data and callback effects while C computes
coordinator transitions. Native activation of those nonempty records must refuse
without changing copied files.

Set `MC_ENABLE_LIFECYCLE_REFERENCE_TESTS=ON`, both supplied JAR paths,
`Java_JAVA_EXECUTABLE`, `Java_JAVAC_EXECUTABLE` from the same supported JDK17/21
installation, and `MC_REFERENCE_TESTED_COMMIT`. Build the test targets and run:

```sh
ctest --test-dir <build> -C Debug -R '^reference.lifecycle_' --output-on-failure
```

Ten serial profiles use fresh preparation/observed/control worlds and strict
original class-file, graph, clock, process and file checks before native
comparison. Missing prerequisites return77 and count as unavailable/skipped.
Public `world.lifecycle_callbacks_replay` needs no Java or original archives.
`MC_ENABLE_JAVA_REFERENCE_TESTS=ON` separately enables the JDK-only numerical
and Integer-set checks.

At `46546d8322de52beb6c3a51f30e827c0260d2b30`, complete Windows v10, GCC v9
and Clang v9 suites each passed 92 tests with zero failures/skips, in 1940.77s,
2969.23s and 2961.75s respectively. Independent source/semantic audits, storage
rechecks and all 22 capture roots per platform also pass. The finite qualification
includes Linux ASan/UBSan and unchanged measured sources, tools and executables.
The [lifecycle ledger](reference/lifecycle.md#exact-source-lifecycle-checkpoint)
binds actual CTest rows, manifests, inputs, native build/executable bytes,
sanitizer flags, independent audits and hosted results to the source.

Dedicated `unload101` alone has a600-second controller/660-second exporter
allowance. Other observed profiles retain300/360 seconds, with unchanged
180-second control/preparation process limits. Complete evidence and every other
bound remain required. A timeout is failed observation, never native parity.

The controller now retains each serialized JDI object mirror through the session,
with a32768-mirror bound. The standalone regression above passed both marker and
pre-label observation cases on Windows JDK17 and Linux JDK21, including proved
disposal of128 separate control mirrors and capacity/duplicate-label checks.
The preceding v7 matrix remains excluded: Windows passed 92 tests; GCC passed 91
and failed 1; Clang passed 90, failed 1 and skipped 1. Its failures are recorded in
the [v7 history](reference/lifecycle.md#excluded-v7-attempt). The v8 matrix also
remains excluded: Windows passed 92 tests; GCC and Clang each passed 91 and failed
1, with zero skips. Their Linux dedicated101 helper epochs exceeded the old
validator cap before C comparison. Retained semantic and native development
diagnostics pass without qualifying those failed captures. See the
[v8 history](reference/lifecycle.md#excluded-v8-attempt). Windows v9 at the current
source is also excluded: 91 passed, 1 skipped and none failed. The original
chunk-data setup queue exceeded its observation bound before measurement. The
[Windows v9 history](reference/lifecycle.md#excluded-windows-v9-attempt) records
that refusal. The fresh complete Windows v10 suite supplies every selected row
and capture independently.

The interval regression above failed both actual checks on the retained Linux
operands before the fix, then passed 556 positive and 2011 negative cases on
native Windows and Linux. Its clock-policy checks do not replace fresh
original/control captures or independent exact-source audits.


## Local environments

Expanded source `28a55b52c001c4c114a11ca7df844fc1f286d328` passes all 56
selected tests without skips on native MSVC19.51 and WSL GCC13.3/Clang18.1,
with Linux ASan/UBSan. The suite has 47 public tests, the numerical Java oracle
and eight original comparisons. Independent audit verifies168 actual passed
rows, complete callback projections/controls, exact callback source objects,
source attribution for all 24 original manifests and the archived logs.
[Hosted checks](https://github.com/frankischilling/minecraft-c/actions/runs/39089309334)
pass 48 tests per compiler and formatting for 89 C/header files. The
[callback evidence](reference/cache-callbacks.md#exact-source-platform-checkpoint)
records manifest/audit hashes, timings and the excluded initial Windows
setup-unavailable attempt before its complete zero-skip retry.

Expanded acquisition source `9a50ac67997082c89dbc43cf4274fba1427c1565` passes
all 52 selected tests without skips on native MSVC19.51 and WSL
GCC13.3/Clang18.1, with Linux ASan/UBSan. Each suite runs 44 public tests, the
numerical Java oracle and seven selected original comparisons. Independent audit
verifies all 53 project sources, 63 stable inputs, nine helper classes, complete
records and all 156 passed test rows across the three builds.
[Hosted checks](https://github.com/frankischilling/minecraft-c/actions/runs/39085300876)
pass 45 tests per compiler and formatting for 88 C/header files. See the
[cache evidence](reference/cache.md#exact-source-platform-checkpoint) for exact
manifest hashes and observation bounds. The separate
[callback expansion](reference/cache-callbacks.md) adds three public tests and
one original comparison, yielding the separately accepted 56-test checkpoint above.

Overworld composition source `a08c12056a06261ed01d9f66999459f7ce9543b4` passes
all 41 configured tests without skips on native MSVC19.51 and WSL
GCC13.3/Clang18.1, with ASan/UBSan on both Linux builds. The generator unit
passes 99073 checks; all nine public schema/continuation/stage/preservation
guards and retained-fixture replay pass. Each build compares all four seeds in
C/client, C/server and client/server pairings, retaining eight byte-equal
untouched controls, 72 generations, 73728 queries, 1224 stages and 144 complete
marker inventories. Windows uses Temurin17.0.17 and WSL OpenJDK21.0.12.

Independent audit verifies all 47 project source files against the exact Git
objects, 57 unchanged attributed inputs, eight unchanged helper classes and
every retained record/control/world-file hash per build. Actual 41-test logs,
zero CTest exits and all selected original pass manifests establish the
no-skip result. [Generation evidence](reference/generation.md#exact-source-platform-checkpoint)
records the three manifest hashes and audit fingerprint.
[Hosted checks](https://github.com/frankischilling/minecraft-c/actions/runs/39079200002)
pass all 36 public/numerical tests per compiler and formatting for 79 C/header
files. These results apply to a08; later branch changes require separate evidence.

Finishing source `a18615f0d9d90758f0ea95b0218cec97733d2adf` passes all 37
configured tests on native MSVC19.51 and WSL GCC13.3/Clang18.1 without skips.
The Linux builds enable ASan/UBSan. Each suite runs 32 public tests, the numerical
Java oracle and four actual-original comparisons: finishing, queues, chunks and
nibbles. Original finishing uses Temurin17 on Windows and OpenJDK21 on WSL.
All six cases match in three independent pairings; all untouched controls and
marker inventories pass. See [exact finishing results](reference/finishing.md)
for source audits and manifest hashes. Native public CI passes all 33 configured
tests per compiler plus formatting for 75 C/header files on the final branch
source and runtime integration.

Chunk source `67c928db7c0d87e599f16228833b0234fba4bc24` passes all 30 configured
tests on native Windows/MSVC and WSL GCC/Clang without skips: 27 public tests,
the standard Java numerical oracle and two original chunk comparisons. Both
WSL builds enable ASan/UBSan. All six original manifests identify that source,
pass with empty error/unavailable lists and retain matching file fingerprints.
Fresh observations use Temurin17 on both platforms.

All five fresh/repeated chunk cases and complete packed-array observations
match separately between C/client, C/server and client/server. The fixture
audit compares 800 complete arrays to retained original records, including all
three fresh runs. The report audit verifies 660 fingerprints and the tested
source snapshot. See [chunk evidence](reference/chunk.md) for hashes and scope.

Chunk contract, nibble and full-fixture units pass101534, 414 and 335 checks.
The chunk-data helper has12 public guards, including renamed-source and
injected-compiler-option regressions. The nibble helper has18 after adding a
temporary-directory alias regression. Canonicalizing the synthetic fixture
root fixes the Windows short-path mismatch; both successful and unavailable
captures preserve their expected results. All 18 guards pass on native
Python3.14 and WSL Python3.12, with Windows short paths also checked directly.
The C and comparison sources are unchanged from the recorded original runs.
Clang-format18 checks 61 C/header files. Public CI runs 28 tests per compiler,
without private JARs or world captures. Integration results belong in
[status](status.md).

Previous Overworld cave increment:

Overworld cave source `a507f59d756acf2d035ac7d4ea2da7171f60ad2f` passes all 33
configured tests on native MSVC and WSL GCC/Clang without skips: 22 public
tests, the standard Java numerical comparison and ten original comparisons.
All 30 original manifests identify that source and pass with empty errors.
Natural ten-case and protected 44-case records match independently between
C/client, C/server and client/server, including full arrays, Random continuation,
measured tables, preserved generator state, classes, inputs and artifacts.
Independent review also verifies the source Git objects and 634 current file
hashes across the six new reports. See [cave evidence](reference/caves.md).

The natural/protected units pass 2021631/2917405 checks and both helper suites
pass 18 guards per toolchain. Isolated native MSVC AddressSanitizer runs also
pass. Clang-format18 checks 50 C/header files; the native testing-disabled build
produces the three libraries without Python or Java discovery. Public CI runs
23 tests per compiler; integration results belong in [status](status.md).

Previous float lookup/floor increment:

Float lookup/floor source `d6665e7f3e1b57c16e9e12c14983abd2ba227441` passes all 27
configured tests on native Windows/MSVC and WSL GCC/Clang without skips:
eighteen public tests, the numerical Java oracle and eight original comparisons.
All 24 original manifests identify this source and pass with empty errors;
every probe hash matches. Fresh math comparisons match all 65536 table entries
and 366 scalar calls independently for C/client, C/server and client/server,
including actual initialized original tables on Temurin17 and OpenJDK21.

Public math tests pass 903 checks and all ten helper guards run without skips.
The alias regression reaches the completed comparison through a directory
alias, covering the fixture-path failure exposed by Windows CI. Runtime code
and fixed numerical data are unchanged; all 27 tests were repeated at this source.
The complete-table fingerprint, 37 selected entries, 132 float pairs and 102
floor cases were independently traced to both original-only captures. Source
Git-blob, executable, class, artifact and input-preservation checks agree.
Clang-format18 checks 41 C/header files; all three libraries build with testing
off and no Python/Java discovery. Public CI runs nineteen tests per compiler
without private files; exact-head and integration results belong in
[status](status.md). These results cover the documented numerical prerequisite.

Previous surface increment:

Overworld surface source `f7ac19ebed8a14c499bd233c2dcf3fb0f2502360` passes all 24
configured CTests on native Windows/MSVC and WSL GCC/Clang without skips:
sixteen public tests, the numerical Java oracle and seven original comparisons.
All 21 original manifests identify this source and pass with empty errors;
every current probe hash matches its report. Surface's 290 snapshots match
independently in all three pairings, including complete fields, blocks,
materials, climate, constructor state and live Random continuation. All
equivalence, preservation, suffix and retained-apply controls agree.

Public surface tests pass1114102 checks and all six helper guards, including
filesystem links and completed-mismatch precedence, run without skips. Seven
fixed fixtures are traced to paired untouched originals; constructed C controls
separately exercise state-machine boundaries. Clang-format18 checks 36 C/header
files. The three libraries build with testing off and no Python/Java discovery.
Public CI runs seventeen tests per compiler without private files; current
results and integration state are recorded in [status](status.md).

Previous density/base increment:

Overworld density/base implementation source `1817417e8891e93ed5dbc205c9d1f6d8e6436a8d` passed
all 21 configured tests on native Windows/MSVC and WSL GCC/Clang without skips:
fourteen public checks, the numerical Java oracle and six original comparisons.
All eighteen original manifests identify that source, pass status and empty
errors, with matching executable hashes. Density's150 snapshots match in all
three pairings, including 341732 binary64 values, 1427456 permutation entries,
600 continuation longs, 4358904 block bytes and 31744 biome identities per side.
All state/equivalence/preservation/suffix controls and 82 original q/scratch
checks agree. Public tests include 535745 terrain checks and six density helper
regressions; filesystem link cases ran without skips. Public CI runs fifteen
checks per compiler without private files; exact-head results are recorded in
[status](status.md). The three runtime libraries also build with testing off.

Previous climate/biome increment:

Climate/biome implementation source `6607b3650410bac2707276dd07769cda85215a6a`
passed all 18 configured tests on native Windows/MSVC and WSL GCC/Clang without
skips: twelve public checks, the numerical Java oracle and five original
storage/noise/climate comparisons. All fifteen original manifests identify that
source and pass with empty errors. Biome checks match 2879 common snapshots in
three pairings and 32 separate client-only snapshots; all table, field-preservation,
repeat, temperature-path and point/cache controls agree. Public helper link
cases ran without skips on all three toolchains. Native public CI runs thirteen
tests without private references. The three libraries also build with testing off.

Previous simplex increment:
Simplex implementation source `ec92cbf3774b4be154d6c2894324b6fe33ebceac` passed
all 15 configured tests on the same native Windows/MSVC and WSL GCC/Clang
toolchains below, without skips: ten public checks, the numerical Java oracle
and four original storage/noise comparisons. All twelve original manifests pin
that source and pass with empty errors. Five simplex helper regressions ran on
each platform without skips. That increment's public CI ran eleven tests without private
references. The three C libraries also build with testing off.

Previous Perlin implementation source `1188da0f126db8d623a45d801638d645df054c76` passed all
12 configured CTests without skips on the same three toolchains below: eight
public checks, the numerical Java comparison and three original NBT/compression/
noise comparisons. All nine original-comparison manifests record that commit,
pass status and empty errors. Public CI runs nine tests without private game
files; see [status](status.md) for CI and integration results at the tested commits.
All four helper regression tests ran on each local platform without skips.
The three runtime libraries also build with testing off and no Python/Java discovery.

Observed on 2026-10-17, Intel Core i9-10900F, x86-64:

| Environment | Toolchain and configuration | Result before integration |
| --- | --- | --- |
| Native Windows10 Home 10.0.19045 | Visual Studio 18 Community, MSVC19.51.36260.0, CMake4.2.3, Ninja, Debug, `/W4 /WX /fp:strict`, Python3.14.3 | All 33 CTests pass at the cave source, with explicit Temurin17 |
| Ubuntu WSL2, Linux6.6.87.2, Ubuntu24.04 userspace | GCC13.3.0, CMake3.28.3, Ninja, Debug, ASan/UBSan, strict diagnostics, Python 3.12.3 | All 33 CTests pass at the cave source with JDK21 |
| Same Linux environment | Clang18.1.3, same diagnostics/sanitizers | All 33 CTests pass at the cave source with JDK21 |

Current exact-source Windows checks explicitly select Temurin17.0.17; Linux
selects Ubuntu OpenJDK21.0.12. The numerical foundation also passed with the
installed Windows Oracle JDK21.0.10. The Temurin17 numerical comparison passes
135768 records with vector SHA-256
`6e267821b006c8219a806e69ac82f8d46bd208c24ebdfcaf02af89d8d6139c82`.
This agreement does not substitute for historical game execution.
Native GitHub runner results and the exact integrated commit are recorded in
[status.md](status.md). WSL is reported separately from native Linux CI.

`.github/workflows/ci.yml` builds/tests with GCC and Clang on Ubuntu24.04 and MSVC
on Windows2022, plus a format job. The workflow fetches no private JARs/assets or
launcher data. It has read-only repository permissions and produces no releases.
The actions use verified official release commit IDs. Checkout credentials are
not persisted. Storage statically links zlib; retain its
[license notice](dependencies.md) with future packages.

## Private reference checks

Follow [binary setup](reference/binaries.md), [resource import](reference/resources.md),
and [launch smoke](reference/launch.md), plus [NBT comparisons](reference/nbt.md).
Compression comparisons are described [separately](reference/compression.md).
Keep complete disassemblies, generated
vectors, logs, imported assets and worlds in ignored directories. Record
`git rev-parse HEAD` alongside local results. A local result without a commit
identifier must not be treated as a result for a later source revision.

Copy reference worlds before writable tests. The smoke helper creates a fresh
directory and refuses existing ones. Retain its generated world as a baseline,
make a separate copy for each later scenario, and restore from the untouched
baseline. Finite copied-world storage round trips now pass at the
[storage checkpoint](reference/storage.md#exact-source-storage-checkpoint).
Complete running-game restart behavior, dimension transitions, inventory/entity/
TileEntity simulation and recovery beyond checked host errors remain unimplemented.

No matched graphics/audio comparison, interactive rewrite play, extended session,
four-way multiplayer matrix, state-drift or performance measurement has occurred.
No performance target or additional platform support follows from these tests.

## Zombie damage qualification

Windows MSVC Debug and Linux Clang 18 Debug with ASan/UBSan each pass the twelve
Zombie damage profiles: 2,179 native checks, 3,544 selected original typed
checks, 3,861 identity relations and 84 separate-process stream checks. Eight
comparator, three original-manifest and four build-record corruptions are
rejected per host. The original observations remain unchanged; these native
runs compare with the retained original capture and do not rerun its JVM.

The fresh Linux build also passes five affected CTests: damage, Mob ticks,
Monster attack, Entity environment and movement. Its build uses Clang18 and
sanitizer instrumentation; the recorded five-test run takes 65.30 seconds.
The [damage guide](entity/living-damage.md) describes the returned outcomes,
failure prefixes and remaining gameplay limits.

The 103-target Windows build passes all 135 selected client regressions in
421.71 seconds, without failures, disabled tests or skips. Build and test input
maps stay identical. A separate later loaded-Zombie run passes 4,918 checks,
four World/HUD frames and checked cleanup in 24.75 seconds. The earlier
focus-release failure remains retained; the successful run changes no Timer,
Player, placement or random inputs. The later CTest registration and prose
updates do not change the qualified runtime bodies.

At the preceding damage checkpoint, the new `client.world_selection_zombie`
registration was an unfinished graphical regression, not an additional passing
test. The first post-registration run
fails at focus release (`Minecraft.i:16`); a separate exclusive run reaches
unsupported hurt-overlay depth testing (`n.a:516`, `glDepthFunc(GL_EQUAL)`).
The damage CTest still passes. These failures remain recorded alongside the
separate successful loaded run. No full 136-test pass or reliable loaded-Zombie
regression was claimed. The subsequent overlay qualification above records
progress beyond that depth failure and the currently reached fire-rendering
child. Canvas/focus and extended loaded-world execution remain unfinished.

## Mutation-fixture preparation

The population persistence and named-data corruption controls retain one encoded
copy of their already validated original JSON tree. Every mutation decodes a
fresh tree. Game identities remain explicit reference IDs; Python container
sharing is not part of the observation format. Original collectors, complete
projection/validation and existing rejection assertions are unchanged.

On the same Windows Python host with both suites launched together, persistence
falls from 20 tests in 56.153 seconds to 21 in 40.767 seconds. Named-data falls
from 24 tests in 48.815 seconds to 25 in 41.487 seconds. Both final suites pass
without failures or skips. Each adds a repeated-toggle control and a complete
baseline-integrity check. These measurements cover local test preparation and
execution; hosted job duration and gameplay performance require separate runs.

## Hosted runner storage

The [GCC job for `213538b1`](https://github.com/frankischilling/minecraft-c/actions/runs/41755562670/job/126330728295)
spends 191 seconds in Android cleanup and 60 seconds in configuration, measured
between GitHub's step timestamps. Tests take 507.21 seconds; compiler-cache hits
are 1,678/1,736 (96.66%). The Linux workflow now overlaps the same bounded
Android deletion with configuration and joins both before build or archive
caching. Configuration failure still waits for cleanup; cleanup failure also
fails the step. Four controls execute the actual shell body with isolated
external commands: success, each individual failure and simultaneous failure.
All prove overlap, completion of both children and the expected exit status.
The actual hosted deletion and whole-job speed remain separately qualified by
the new hosted run; no speedup is inferred from the controls.

The [Torch run at `37a91a1b`](https://github.com/frankischilling/minecraft-c/actions/runs/41705768425)
reached a Clang linker failure with `No space left on device`, before test
execution. Its compiler cache was bounded at 512 MB; this was an executable
storage failure rather than an unbounded cache restore.

The Linux job removes only `/usr/local/lib/android`, the unused Android SDK/NDK
listed in the [hosted image inventory](https://github.com/actions/runner-images/blob/main/images/ubuntu/Ubuntu2404-Readme.md#android).
It reports disk capacity around that cleanup and build/cache sizes after every
attempted build. The native C/C++ toolchains, Java 17, `-g1`, ASan/UBSan and full
test selection remain in use. This runner provisioning change has separate
hosted validation from the completed local runtime suites above.

The later cleanup omits the recursive Android size probe. In the preceding
[GCC job](https://github.com/frankischilling/minecraft-c/actions/runs/41729721951/job/126243608241),
the first `df` filesystem row and `du` result are 65.92 seconds apart; the
[Clang job](https://github.com/frankischilling/minecraft-c/actions/runs/41729721951/job/126243608269)
records 102.24 seconds. The following deletion/output intervals are 21.26 and
36.00 seconds. These adjacent log-output intervals include command overhead;
they are not per-command CPU measurements. Cleanup and both capacity reports
remain, along with the same compiler, sanitizer and test coverage. A new
whole-job speed comparison has not been established.

## World execution file guards

The World query controller validates every declared source file before and after
each child. Within one guard call, `protected()` now hashes each source once,
checks that hash against its binding, and reuses the validated value in the
returned map. Executable, helper, metadata and DLL paths outside that source set
are still hashed separately. Every guard call starts fresh; there is no cache
across calls. Source files must remain exclusive to the test run.

Four local Windows measurements on the same 5,858-file composition return
identical 5,860-path maps. Mean guard time falls from 4.6294 to 2.5890 seconds;
reads fall from 11,717 to 5,860. Normal and optimized Python each pass 34 isolated
file-tamper checks. This measures the guard, not hosted test duration or FPS.
The map now contains the validated read rather than a second, unchecked read.
Neither version provides an atomic filesystem snapshot or detects every
transient concurrent write. Independent pre/post calls still detect persistent
changes. Arbitrary files outside the declared source set are not enumerated.

The [hosted run for `3ea96305`](https://github.com/frankischilling/minecraft-c/actions/runs/42620910071)
fails eight nested/activation/kernel controls on each platform: Windows runs
867 tests, GCC and Clang each run 926. Formatting passes. Local reproductions
stop before native launch because both controllers still bind the previous
ownership helper. The kernel bundle also retains previous Entity execution
and publication source pins. Their selected current bindings now name the
actual adopted files; historical fixture and dependency identities remain
unchanged. Existing protocol, source guards and failure assertions still apply.
Failed-run uploads also retain these controllers' reports and bounded native
captures, alongside the existing test log and sleeping-NBT evidence.

After a coherent five-target Windows MSVC Release rebuild, all twelve affected
CTest entries pass in 39.56 seconds: eight actual native controls with 807 checks
and four normal/optimized Python controls. Retained captures, current-source
guards and applicable literal-input guards pass. This local result does not
replace the failed hosted run or qualify a new hosted head.

## Remaining flower-family neighbors during Player wake

Dead Bush, Crops and both Mushrooms now use retained wake execution. The
[original packet](../tests/reference/entity/remaining_plants_wake/README.md)
contains 25 predeclared prepared calls from each of two fresh unchanged-original
JDK17 VMs. The complete streams agree; source/helper/archive/class identities
remain unchanged during capture. No original game class or getter is replaced.

The native controller runs all 25 profiles and five missing-Math controls.
Standard profiles match 1,940 selected values: Player/cell state, complete
Chunk-plane hashes, World/Player/Math Random streams, Item Stack and raw
position/motion/phase/yaw, plus ordered publication and cell callbacks. Two
no-Item controls also match 106 original values. Three missing-Math failures
retain completed Item construction and its four profile-Math doubles before
World insertion. Every mode checks unchanged observed state and raw planes
through native close, cleanup and owner retirement. Original Item Random
entropy and Java exception stacks remain unpaired.

Nineteen owned survival modes additionally cover Mushroom cold light failures,
retained descendants, Y boundaries, the brightness threshold and live opacity
array reads. Ten additional real Arrow-hit modes cover Dead Bush removal,
Crops publication/removal and four-Item output, and Mushroom support/light loss.
Their interrupted paths keep health 20 and the committed prefix through five
unwind observations; normal hits wake before damage. These native Arrow
controls do not inherit the original prepared-call comparison.

On Windows MSVC Release, all 43 affected CTests pass in 14.23 seconds. This
selection includes both normal/optimized packet and native-reader corruption
controls. The initial run retained one fixture failure: no-Item Dead Bush
removal incorrectly required no observer receipt. The corrected assertion
requires a receipt exactly when the removal observer throws. A separate packet
self-test incorrectly counted eight World Random draws before the second Crop
publication; the unchanged original and independent LCG establish nine,
including the rejected Seed trial. Both failures remain in local evidence.

These results qualify finite client components. Natural encounters, full
plant growth/tick execution, graphical sleeping-Player damage, original
pixels/audio, sustained play and an FPS gain remain unqualified.

The full Windows MSVC Release suite passes all 1,229 tests in 486.07 seconds,
with 1,229 unique JUnit cases and no failures, skips or unrun cases. All 6,126
frozen source files remain unchanged through that run. The affected Linux
Clang Debug selection passes 43/43 in 18.87 seconds with ASan, UBSan and leak
detection. Both hosts match all 2,046 selected original values described above.
A separate strict GCC13 `-O2` compile passes all three changed native fixture
units without diagnostics. A subsequent fixture formatting change adds one
indentation space and changes no C tokens.

An isolated Linux build using only the preceding neighbor dispatcher fails
all 25 new prepared profiles, each at the expected completed-wake assertion,
without sanitizer errors. Restoring the candidate passes the affected suite.
The read-only WSL distribution cannot hold a new persistent build; a temporary
filesystem supplies the isolated source/build. Source/product hashes, native
captures, baseline failures and test logs are retained before its removal.

Fresh monitor-2 Bed and Arrow/Pig scenes pass 1,497 and 381 checks respectively.
Both preserve 2,401 source/product inputs and 413 imported resources through
the run. Independent NBT readback, all six inspected captures and complete
window cleanup pass. These are bounded native scenes, not original graphical
damage-wake comparisons or performance measurements.


## Cactus and Reeds during Player wake

The [original packet](../tests/reference/entity/upright_plants_wake/README.md)
records 21 predeclared prepared calls from each of two fresh unchanged-original
JDK17 VMs. Complete streams agree. Actual Cactus/Reeds, Player, World, Chunk,
Material, fluid and scheduler classes run unchanged. The observer passively
reads scheduler class initialization without initializing or resetting it.

Windows native replay pairs 2,628 selected original values. Four missing-Math
controls include a supported no-Item branch matching another 70 values. Replay
checks all five Chunk planes, complete three-cell columns, Player state,
seeded World/Player/Math streams, ordered Items with raw position/motion/phase/
yaw, callbacks, Water cells, World.o and exact scheduled class/queue state.
Each separate native process receives the original before-state initialization
flag and sequence as explicit prepared class-state inputs. The native fixture
uses the same single loaded central Chunk; no relative sequence or queue
normalization is applied. Original Item entropy, Java stacks and natural
constructor ordering remain outside native pairing.

Both kinds preserve recursive three-cell removal. Publication exceptions at
the first or second Item and lower/middle removal exceptions retain distinct
prefixes. Still Water directly below the Bed converts to flowing Water, emits
its actual range callback while World.o is true and requests two scheduled
records. Its range-observer exception retains the first request and converted
cell, leaves World.o true and never reaches the second request or Player wake.
Absent radius Chunks leave the queues empty while the actual class sequence
advances. North-adjacent Water also changes the real Bed exit position; replay
preserves that pose difference.

Thirty-nine owned survival modes include Cactus/Reeds cold material failures,
retained descendants, mixed source/native failures, successful getter refusal,
nullable Material, short circuits and unchanged borrowed canonical state.
Six additional actual Arrow hits cover both kinds' normal, publication-error
and removal-error paths. They preserve complete Random and committed prefixes
through five unwind observations; these Arrow cases have separate native
integration scope. Normal and optimized receipt controls each reject 110
malformed remaining-plant receipts, alongside the earlier 37 family controls.

Standalone retained scheduler/setter controls cover absent and present radius,
due time, sequence consumption for duplicates, separate F/E failure prefixes,
Info short circuits, immediate mismatch and the reached virtual-tick frontier.
The same five-argument Chunk setter preserves both metadata stores and exact
hook/light/height/column order. Native cases cover nonzero metadata, identical
same-ID metadata, an unmasked value that still produces a source change, and
Still Water conversion retaining level 3. These controls have no independent
original runtime comparison. Owned Lava mixing at its first material query and
immediate scheduled virtual ticks remain explicit unfinished joins.

The first native runs retained real Sand-neighbor and Water-conversion refusals.
Their actual scheduler, quiet setter, added-hook and range paths now share
retained execution. A further review caught the owned quiet path selecting the
four-argument Chunk body for metadata writes. The complete five-argument body
and its distinct descriptor/capture sites now run instead; metadata checks
cover the demonstrated difference. No profile was replaced or skipped to
avoid these reached effects. Natural growth/ticks, unrestricted encounters,
graphical sleeping damage, original pixels/audio, sustained play and FPS
remain unqualified.


The full Windows MSVC Release suite passes 1,241/1,241 tests in 472.26 seconds.
JUnit contains 1,241 unique cases with no failure, error, skip or unrun case.
All 6,142 frozen source files stay unchanged during that run. The focused Linux
Clang Debug selection passes 107/107 cases in 44.52 seconds with ASan, UBSan and
leak detection. Both hosts match all 2,698 selected original values above.
The Linux selection includes earlier wake families, actual Arrow hits, shared
mutation/height, scheduling, fluid and falling regressions; it is not a complete
Linux suite. In an isolated build, the preceding upright-neighbor branches
fail all 21 new original-paired profiles without sanitizer errors. Restoring
the candidate passes the focused suite.

Strict GCC13 -O2 compilation passes the three new/expanded fixture units with
all warnings enabled. The first strict attempt caught an imported scheduling
fixture typedef named child shadowing a lower helper local. Renaming that
fixture type preserves runtime statements and all diagnostics. Failed captures
and compiler output remain retained. Current source bindings and pinned
formatting pass for 2,386 C files/fragments. Later publication edits affect
prose and its current bindings only; historical range/unit encoding repairs
preserve the recorded values.

Fresh monitor-2 Bed and Arrow/Pig scenes pass 1,500 and 413 native checks.
Independent NBT readback, six inspected frames and complete window cleanup pass.
Each scene preserves 2,404 source/product inputs and 413 imported resources.
The temporary Linux source/build is removed after retaining exact source and
product hashes, native captures, baseline failures and test logs. These scenes
and component comparisons do not establish natural graphical damage wake,
original audiovisual equality, sustained play or an FPS improvement.

## Lava mixing during Player wake

The [original packet](../tests/reference/entity/lava_wake/README.md) declares
29 prepared calls through actual sleeping Player damage and World neighbor
dispatch. Two fresh unchanged-original JDK17 VMs produce identical complete
streams. The Java-free model checks each callback prefix, source stack,
World/Math Random checkpoint, rounded sound pitch, particle position, all five
Chunk plane hashes, height stores, light-region merging and scheduled-class
state. Original classes and getters are neither replaced nor recompiled.

Metadata zero selects Obsidian, one through four select Cobblestone, and five
or fifteen retain hot Lava. Cases cover all five Water directions, no contact,
Still Water, and genuine cell, height/range, sound and particle exceptions.
High-level Still Lava can fizz once before conversion and again in Flowing
Lava's addition body. Early and late range exceptions distinguish the height
callback from the later conversion callback and preserve the actual reached
metadata, light queue, suppression flag and scheduler prefix.

The native fixture emits selected Player state, World/Player/Math Random,
all five complete Chunk planes, Lava/Water cells, light queue and scheduled
state before damage and after return, native close, cleanup and retirement.
The controller compares the declared before-state and reached after-state
directly with original observations. Duplicate fields in independent transport
records must agree before projection. Diagnostic cleanup does not change the
observed game state or repeat callbacks.

Five separate native controls cover FP refusal at the first fizz float,
an open child World at the first sound or fourth particle, and absent
MathHelper tables on normal and range-error paths. The descendant controls
prove raw Source success with native refusal, a blocked first close, one exact
child pop and successful parent cleanup. Java Math still draws from its actual
profile when Minecraft's unrelated trig owner is absent. Original packet
corruption tests have six groups; native-reader tests have eight. Both pass
with ordinary Python and `-O`.

Native comparison omits Java stack frames, Player motion and AABB fields,
object identities, damage-history/armor flags, statistics and other unexposed
fields. Original scheduled-class initialization and sequence are explicit
prepared native inputs. The missing scheduling-radius Chunks leave both
scheduled sets empty; sequence consumption and interrupted requests are still
compared exactly. These cases do not qualify natural class construction,
scheduled ticks, light propagation, natural encounters, graphical sleeping
damage, original audiovisual equality or FPS.

Windows MSVC Release passes all 1,246 configured CTests in 461.60 seconds,
without failures, errors, skips, duplicate names or unrun cases. All 6,154
frozen source inputs stay unchanged during that run. The focused Linux Clang18
Debug selection passes 112 tests in 61.19 seconds with address, undefined
behavior and leak sanitizers. All 6,552 copied files stay unchanged; twelve
product hashes and complete captures/logs are retained. This is not a current full Linux
suite. Strict GCC13 `-O2` compilation passes the new fixture and the changed
World mutation, fluid and presentation units with all configured diagnostics.

Each native host matches 9,811 selected original scalars across the 29 profiles.
The two supported absent-MathHelper controls match another 748 values. FP and
sound/fourth-particle descendant controls verify their stopped prefixes through
separate native predicates. Restoring the preceding fluid body makes all 29
declared Lava scenarios fail without sanitizer errors; restoring the candidate
passes the full focused selection. The baseline retains other current modules
and uses each scenario's genuine prepared inputs.

Fresh monitor-2 Bed and Arrow/Pig scenes pass independent NBT save readback,
six inspected frames and complete window cleanup. Both retain all 2,404
source/product inputs and 413 assets unchanged. These graphical checks use
the same runtime code as the full suite; they do not qualify original Lava
graphics/audio or graphical sleeping damage. Pinned formatting passes 2,387 C
files/fragments. Source bindings pass 14,952 entries plus five live bundles.
The temporary Linux source/build is removed after retaining receipts. Only
result prose and its current bindings change after the full Windows run;
runtime code, native fixtures and the sealed original packet remain byte-identical.

## Fire source bodies

The [Fire packet](../tests/reference/world/fire/README.md) records 71 declared
calls to unchanged client Fire bodies and their reached children. Two fresh
JDK17 VMs produce identical complete streams. The independent Java-free model
checks actual placement, addition, neighbor/tick, Lava ignition, Portal frame
creation and TNT priming, including real callback exceptions, null source
fields and the complete selected failure prefixes. No original getter, class
or method is replaced.

Most profiles use four genuine loaded Chunks. The normal random-work profile
constructs and publishes one actual LocalPlayer at `(-.5,64,32.5)`, then visits
the full 361-Chunk footprint through `World.l`: 28,880 samples and exactly one
Fire tick. All four or 361 complete five-plane inventories are compared before
and after, alongside both Fire arrays, World/Math Random and Gaussian cache,
weather, World time/flags, light regions, scheduled queues, class state,
selected Player/TNT fields and ordered callbacks. Original scheduled and
Entity class initialization/counters are explicit native inputs before Player
allocation and prequeue work. Observed IDs and ordinals are not normalized.

The current MSVC native replay passes all 71 original profiles and compares
88,077 selected scalars. All ten replay inputs remain unchanged. Three
World-tick interruption cases check actual retained callback receipts: early
retirement returns BUSY without changing the hold count, caller retirement
leaves the external occurrence, and final retirement consumes it once. Two of
these cases interrupt TNT publication and Entity sound after the World time
advance and scheduled-record removal; the retained Source exception stops the
caller before random Chunk work. These receipt checks apply to the existing
retained World scheduler, while ordinary Fire diagnostics borrow their producer
graph.

Scheduled `World.F` needed a real linked-bin ordering correction: insertions
append and growth preserves each low/high chain's relative order. The
[scheduled-membership fixture](../tests/reference/java/scheduled_membership_fixtures.json)
and [replay](../scripts/reference/java/compare_scheduled_membership.py) keep this
check separate from Fire projection. Collision-tree/identity-dependent F order
is unqualified. The separate [World Set observation](../tests/reference/java/world_set_order_fixtures.json)
uses the actual 361-Chunk `World.P` domain; its existing Integer Set runtime
and older goldens require no change.

The [runtime contract](world/fire.md) describes ordinary client Fire, Portal,
Stairs delegation and synchronous TNT priming. Canonical owned mutation paths,
server behavior, delayed TNT fuse/explosion/NBT/rendering/collision work,
Portal travel, Flint and Steel use, natural encounters, original audiovisual
equality and FPS remain separate. Native projection omits Java stack objects,
unused default Entity Random entropy, cold IN initialization and unexposed
fields. The component replay alone does not establish a full regression-suite
or Linux result.

The focused Clang18 Debug run passes 80 tests in 105.28 seconds with address,
undefined-behavior and leak sanitizers. Its source snapshot remains unchanged;
71 original/native profiles match the same 88,077 selected scalars and three
receipt controls as Windows. Detailed captures, source/product hashes and test
logs are retained before temporary source and build cleanup. Strict GCC13 `-O2`
compilation passes the 24 changed C units, with a separate strict compilation
and sanitized run for the revised plant lifecycle fixture.

The first broad MSVC Release run executes all 1,256 cases: 1,255 pass, with all
6,188 input files unchanged. The one failure expects the former Fire neighbor
frontier during Cactus growth. Its replacement checks completed client growth,
unsupported Fire removal and the exact Sand request reached by the notifying
age reset: `(10,79,9)`, ID 12, due time plus three, one sequence increment and
the same record owner in both scheduled sets. The server retains its existing
`JE:74 -> PT:0` failure prefix. The revised test passes on Windows and sanitized
Linux, preserving Entity count, Random streams, World flag and quiescent holds.

The final Windows MSVC Release rerun passes all 1,256 tests in 364.40 seconds,
without failures, errors, skips, duplicate names or unrun cases. All 6,189
source inputs stay unchanged through that run. Result prose and current source
bindings are updated afterward; runtime code, fixtures and the sealed original
packet remain unchanged.

The isolated preceding dispatcher control completes all 71 native processes
with exact prepared inputs. None matches the original outcome: 68 fail effect
comparison and three fail retained-receipt validation. Six declared ordinary
successes specifically stop at the old Fire entry. Process crashes do not count
as successful negative controls.

An audit of [query-control scheduling](performance/query-controls.md) releases
an unnecessary shared lock for 56 independently owned fixtures. All 56 pass
with eight jobs in 52.54 seconds; the locked cases consumed 462.03 summed
seconds within the preceding broad run. Commands, assertions, timeouts and
immutable-input guards remain unchanged.

Fresh monitor-2 graphical qualification remains incomplete. One Bed opportunity
reaches genuine dawn but fails its final terrain/HUD predicate; another fails
the placement hit check. An Arrow/Pig opportunity records Chrome as foreground
instead of the game. A separate private diagnostic Bed run completes sleep,
wake, save and cleanup, with every dawn predicate true and three inspected
frames; its normal runner still rejects the intentional diagnostic stderr.
Wake rotations differ between opportunities, and the original failed predicate
was not recorded. These captures establish no runtime cause or general input,
focus, graphical or FPS acceptance. Acceptance predicates were kept intact.

## Redstone Ore activation and decay

The [Ore packet](../tests/reference/world/redstone_ore/README.md) records 67
declared calls to unchanged client methods. Two fresh original VMs produce
identical complete stdout and stderr, with 63 original class pins and 13
unchanged helper products. The adapter constructs genuine Worlds, Chunks,
Players and controllers and installs a real observer. It does not replace
original classes or methods. The independent model checks the original Random
draws, float operations and first failed prefix.

The compiled MSVC replay passes all 67 profiles and compares 19,187 selected
scalars. Coverage includes direct left click, walking, right click, display,
active and inactive decay, scheduled World dispatch, one Player's random work,
initial OS mining and OB right use. The OB continuation reaches genuine Item4
placement after Ore returns false. OS keeps the cached old ID for its fresh
`Block.m` lookup at bytecode 87. These caller cases include particle, cell,
range and Item sound interruptions.

Before and after observations cover all five planes in every prepared Chunk,
ordered callbacks with raw floating parameters, World and Math Random, light
requests, scheduled class sequence and entries, Player and controller fields,
stack count and the selected Item use statistic. The random-work case includes
all 361 Chunks. Actual class counters and statistic values continue across
original rows; fresh native processes receive those before values explicitly.

Typed controls cover null World, captured World Random, provider, live Ore
statics and the WorldAccess List, plus the unused null tick Random argument.
Inactive tick and display returns retain their actual nullable-argument order.
Null-list failures retain the positive `List.size:9` witness through both
particle dispatch and height/cell notification. Stored Step source kinds and
their nested children establish the reached cause without inferring an
exception from operation text or a generic status.

Fifteen retained-receipt controls check the actual selected callback producer.
Early producer retirement returns BUSY with both holds intact; retiring the
placement or enclosing caller leaves the external hold, and final retirement
consumes that occurrence once. The native reader's ten test groups pass in
normal Python and with `-O`, including corrupted transport, state, source
witness, caller continuation and cleanup records.

The original App uses the genuine headless `kq` constructor under the existing
native-link guard. Native pairing prepares App method inputs explicitly and
does not qualify its constructor, GUI, statistics persistence or audio
initialization. The [runtime contract](world/redstone-ore.md) covers ordinary
client shared bodies. Server decay, general mining destruction's borrowed
errors and null cell/range interface-element classification remain separate
work.

The complete Windows MSVC Release build and all 1,261 CTests pass. The suite
takes 528.75 seconds with four jobs and leaves all 6,206 frozen source
inputs unchanged. All 15 selected Linux Clang Debug tests pass in 184.19 seconds
with ASan, UBSan and leak detection. Both native hosts match all 67 profiles,
19,187 selected scalars and 15 receipt controls. Strict GCC13 compilation
covers 12 changed C units, and pinned formatting checks 2,404 C files and
fragments. Linux captures and source/product receipts are archived before
removing the isolated temporary build; this is a focused Linux qualification.

A selective predecessor control restores the preceding mining and tick files
and the right-activation function, retaining current common helpers so the new
fixture can link. All 67 processes complete with exact original before state.
The 32 eligible old-dispatch cases fail the original comparison: 23 at effect
comparison and nine at public parsing. Fourteen normal original cases reach
their actual old frontier. All seven retained walking/display controls still
match, including five known normal returns. The 28 new direct-left cases are
excluded from predecessor claims. Crashes and mismatched preparation do not
count as negative controls.

Three fresh private failure-only Bed diagnostics pass on physical monitor 2,
with 2,258, 2,508 and 2,471 checks, empty stderr, genuine dawn, save and cleanup.
The normal runner and acceptance predicates remain unchanged; the private
observer stores bounded scalar history and emits it only after a failure.
No failure history was emitted. All three saved wake rotations remain 0/41,
whereas the earlier failed opportunity recorded approximately 112.5/67.35.
The original failing predicate was not recaptured. Observer timing remains a
caveat; these prepared-route results establish neither a runtime fix nor
general input/focus, original graphical equality or FPS qualification.

## Flint and Steel use

The [Flint and Steel packet](../tests/reference/item/flint_and_steel/README.md)
declares 104 unchanged-original calls through direct YE, the real IZ wrapper
and OB continuation. Two fresh sequential JDK17 VMs produce identical complete
streams: 1,130,052 stdout bytes and 406 stderr bytes per VM, with 64 original
class bindings, 13 unchanged authored helper products and all four preservation
guards passing. Six original model/corruption groups pass normally and with
Python optimization.

The compiled MSVC replay matches all 104 profiles and 34,159 selected original
scalars. It compares all five planes of every loaded Chunk, complete scheduled
and light requests, ordered callbacks, World/Math/Item Random, the original
prepared Item Random owner, full Stack fields, selected Player/caller fields,
and complete sorted total/unsent statistic maps with their dirty flag.

Profiles cover six face offsets, invalid faces, Java integer wrapping and the
asymmetric X/Z bounds. They distinguish occupied wear, ordinary false setters,
unsupported Fire, remote World input, both Portal orientations, callback
interruptions, nullable operands and captured air versus a later Stone write.
Sound callbacks mutate genuine fields or call the real setter. Late Fire,
Stack ID and statistic reads retain their actual order; no getter or original
class is replaced.

Seven separate retained-receipt controls check the actual selected callback
producer and exception class. Early producer retirement remains BUSY with two
holds; retiring the enclosing caller leaves the external hold, and final
producer retirement consumes it once. Ten native reader groups pass normally
and with `-O`. They reject transport-clean plane, map, Stack, Random, event-order,
source-witness and cleanup changes. A configured but unreached second Portal
range callback correctly produces no receipt. Structurally valid native stops
remain rejected by original comparison.

The reader builds one serialized fixture per mode and decodes a fresh copy for
each corruption. The after, retired and cleanup rows each keep their own copy
of the same expected state. All 104 valid fixture streams remained byte-for-byte
equal. In two Windows runs per mode, median elapsed time fell from 27.27 to
10.58 seconds in normal Python and from 27.06 to 11.03 seconds with `-O`.

One null IZ receiver fails at the authored probe invocation before any original
IZ method enters. Its genuine exception and zero effects are paired; the
native facade's internal boundary PC is explicitly unpaired for that one mode.
Direct YE null Stack instead reaches the actual durability invocation at 130
after prior effects. Native pairing also leaves App/statistics construction,
statistic files, Java Map iteration order, inactive Entity constructor entropy
and Java Throwable messages/stacks outside its comparison. The original-only
reader separately checks its captured source diagnostics.

The complete MSVC Release build and all 1,266 Windows CTests pass in 529.65
seconds with four jobs, no skips and all 6,226 frozen source inputs
unchanged. All 13 selected Clang Debug tests pass in 116.65 seconds with ASan,
UBSan and leak detection. Both native hosts match all 104 profiles, 34,159
selected scalars and seven receipt controls. Strict GCC13 compilation covers
six changed C units, and pinned formatting checks 2,407 C files and fragments.
Detailed Linux captures, executable/source hashes and the predecessor evidence
are archived before the isolated temporary build is removed. This is a focused
Linux qualification.

Existing farming, redstone, dye, Ore and controller placement regressions pass.
The earlier Item-placement control's obsolete YE frontier fails on the new
implementation; its replacement checks the exact YE60 null-World failure,
completed face adjustment, absent children and unchanged zero-count Stack.

A selective predecessor restores the authentic preceding execute dispatcher,
retaining current common helpers and the new direct YE entry. All 104 native
processes complete with exact original before state and empty stderr. The 39
eligible IZ/OB cases stop at the actual old YE0 frontier and fail the unchanged
original comparison; 65 retained positives still match, including 60 direct
YE calls and five pre-body cases. Candidate captures and an exact executable
snapshot are independently revalidated. Invalid processes or preparation
never count as negative evidence, and this does not claim a whole preceding
runtime replay.

## Native frame baseline

The separate [frame record](performance/client-frame-baseline.md) retains one
fresh Windows interval: 374 complete frames in 10.0085 seconds, 37.37 FPS,
20.83 ms frame-time p50 and 63.34 ms p95. It advances 194 World ticks with
normal random/display work, valid foreground and retained camera pose. Its
source/library hashes, host scope and timing limits are independent of the
Item-use comparison. It establishes no before/after improvement or original
whole-scene equality.
## Quiet-setter acquisition diagnostics

The [finite performance record](performance/quiet-setter-acquisition.md) retains
all 64 measured processes and 448 raw samples. Both products share one workload
object and an identical thirty-library tail; actual COFF ownership identifies
the separately compiled World mutation objects. Ten fresh cold/no-op/provider/
callback-failure controls and eight normal mutation/query/ring observations
pass. The original failed qualification remains failed; a four-case matched-path
discriminator isolates its path-length confound. No favorable subset replaces it.

The promoted runtime passes the three focused Windows mutation/query/ring tests.
Both optional public benchmark targets compile and link under strict MSVC
Release settings. The quiet-setter runner passes two fresh semantic smokes,
covering both setter forms, 8/256 resident Chunks and depths 0/1. Its fifteen
synthetic reader and retained-failure methods pass normally and with Python
optimization, including native CRLF hash continuity and simultaneous process/
authored-file failures. Those synthetic cases launch no benchmark process.
The portable source uses reviewed include/entry bindings and reversible
clang-format 18.1.3 formatting; its 776-byte timed span remains unchanged.

The complete strict MSVC Release build passes, followed by all 1,270 default
Windows tests in 525.01 seconds with four jobs. There are no failures, errors,
skips or duplicate/missing test names, and all 6,238 frozen inputs remain
unchanged. Three focused Clang18 Debug mutation/query/ring tests pass in 19.16
seconds with ASan, UBSan and leak detection; the World mutation unit also
passes strict GCC13 compilation. The Linux snapshot preserves the same 6,238
files. Its complete evidence archive is retained; a later read-only check
finds the temporary build root absent.

Result annotations and documentation/provenance fingerprints were updated
after these completed opportunities; runtime and harness files retain their
tested bytes. No gameplay FPS or new original-program parity result follows
from the fixed-work no-op benchmark.

## Loaded MobSpawner preview

The [Spawner path](client/spawner-rendering.md) connects DK publication, typed N
traversal, LL/AG and the existing coordinates Pig renderer. Native CPU controls
cover publication/removal, multiple Chunks, bounded ledger reuse, retained
partial failures, culling, lookup and cache prefixes. The
[named factory packet](testing/named-entity-factory.md) separates original
observations from native ownership/failure checks. On Windows, run
`tests/client/test_spawner_frame.py --executable EXE --assets ASSETS --artifacts PRIVATE`
for the monitor-2 saved-world scene. It requires sixteen full frames across
ordinary save/reselection, one cached Pig rebound to the new World, positive
initial model compilation, unchanged selected inputs/assets and checked cleanup.
The captured PNGs and saves remain private. No original-pixel, sustained-play
or FPS qualification follows from this fixture.

## Population fixture path checks

The four population fixture readers precompile their drive and UNC patterns.
They check for a colon before testing drive paths and `file:/` URLs, and
check for two consecutive backslashes before invoking the UNC regex. A
differential test checks 5,484 strings per reader against the previous path
rules, including the leading-slash policy of each reader. Further cases cover
nested keys and values, valid JSON shapes and the existing depth boundary.

The medians below come from two alternating before/after Windows rounds.
Each round used the same test files and fixture bytes, with four concurrent
workers and fresh processes. All 76 tests passed. These are local suite
times. Hosted end-to-end timing requires a comparable completed CI run.

| Suite | Tests | Previous | Guarded |
| --- | ---: | ---: | ---: |
| Natural population | 13 | 24.78 s | 9.22 s |
| Population persistence | 24 | 37.51 s | 29.92 s |
| Population named data | 28 | 33.09 s | 25.83 s |
| World save | 11 | 22.56 s | 17.39 s |

### Comparison diagnostics

The comparison visitor builds the path only after finding a difference. It
still checks JSON types, visits keys and array elements in the same order and
reports the same first difference. All 76 Python controls passed, and 18,888
additional comparisons produced identical diagnostics against the previous
visitor.

Six alternating Windows pairs compared the same four decoded persistence
records. Median comparison time fell from 0.598 to 0.381 seconds. This
measurement covers the visitor and excludes fixture decoding and native
replay.

## Terrain and lighting failure evidence

The Linux and Windows jobs keep the full receipt and native capture files
from failed terrain and lighting tests in the `terrain-failures` directory
of the failed native test artifact. The console report shows bounded excerpts.
To collect the same files from a local build, run
`python -B scripts/development/report_terrain_tests.py --build build --retain-failures`.
