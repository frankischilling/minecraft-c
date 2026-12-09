# Flowing and still fluids

The concrete flowing and still fluid bodies now execute through the actual Block
addition, neighbor and tick dispatch in
[fluids.c](../../src/world/runtime/mutation/fluids.c). This is partial synchronous
gameplay support. Selected Block quantity/item/damage bodies, drop construction
and [actual Entity publication](entities.md) execute. Moving-piston TileEntity
lookup and untyped WorldAccess receivers remain dependencies where reached.
Ordinary client ignition now enters the actual [Fire and Portal bodies](fire.md).
Population and
complete original/native fluid parity are not established by these bodies alone.

## Source behavior

Each real flowing Block retains its constructor-created `a`, `b` and `c` scratch.
Water and lava use different receivers; Worlds sharing a Registry share those
receivers. Route search captures array references at the original operations and
reloads live entries between recursive calls and spills. It does not replace
scratch with per-call arrays or choose a single route when costs tie.

Raw level reads material before metadata. Source regeneration preserves the
repeated above/below queries and the original center-metadata read. Direction
order is -X, +X, -Z, +Z. Downward writes use the distinct source setters and do not
acquire the horizontal spill's drop behavior. Horizontal spill reacquires the
displaced Block and its metadata before invoking its final drop wrapper.

Flow-to-still conversion quietly replaces ID/metadata, then performs range and
cell observation. Still-to-flow conversion stores `World.o=true`, quietly
replaces, observes and schedules, then stores false only after normal return.
It does not restore an earlier flag on failure. Actual nested addition can
schedule before that conversion's explicit schedule call. Future scheduled ticks
are retained, without inventing a later drain.

The caller's tick Random is distinct from `World.r`. Lava slowdown and still-lava
ignition use the supplied Random. Nested immediate scheduling uses the actual
World Random. Fizz separately reloads that Random for its two float draws, then
uses the shared application Math stream for sixteen double draws. The sound
literal resolves before those float draws; each particle literal resolves before
its two Math draws. Float operations preserve their original rounding points.

Lava contact checks water in -Z, +Z, -X, +X, +Y order and short-circuits. Contact
can fizz even when metadata does not select a replacement. Still-lava ignition
retains the original cumulative coordinate walk and six neighbor material tests.
Ordinary client ignition preserves reached Fire addition, Portal creation and
their recursive effects. Other unfinished concrete handlers fail explicitly
after their earlier effects; owned Fire execution remains a separate boundary.

## World dependencies and ownership

[Solid support](../../include/mc/world/runtime/blocks.h) captures Registry `m`
before acquiring the block, indexes the captured array, accepts a NULL Block as
false, then calls material `h` and the selected Block predicate. It does not use
opacity or a final block-ID property table. Slabs read their live subtype flag.

[Sound and particle calls](../../include/mc/world/runtime/presentation.h) walk the
actual WorldAccess list. An empty list completes without dereferencing the
nullable borrowed String, touching Registry state or consuming Random. Nonempty
untyped WorldAccess dispatch remains an explicit dependency. These calls do not
implement rendering or audio engines.

Runtime literals use the existing Registry String pool and allocation ledger.
Resolving them neither initializes Block classes nor imposes a READY gate.
Errors describe the reached runtime allocation, without stale constructor or
initializer attribution.

[Entity class bindings](../../include/mc/world/runtime/entities.h) retain the
exact application's matching side/profile owner before the first World
allocation. Binding does not initialize classes or reset IDs, Math or Random.
The class owner cannot be destroyed while a WorldClasses binding holds it.
Entity publication now uses the actual World.b and Chunk slice owners. Nonempty
Entity persistence remains an explicit refusal.

Calls hold the exact World through synchronous reentry. Failure retains reached
bytes, flags, scratch, scheduling and random effects. Flat diagnostics keep the
current concrete caller and deepest reached hook origin; they do not impose a
gameplay recursion limit or claim a complete recursive stack trace.

Fluid children and the scheduler use checked heap workspaces for their complete
diagnostics. Large diagnostic values in synchronous fluid ancestors caused a
Windows stack overflow during dedicated population. Each call now retains its
diagnostic until its children return, copies any failure, then frees the
workspace. The fix neither enlarges the host stack nor limits gameplay
recursion.

## Reference mapping and validation limits

Authority is the unchanged [client and server binaries](../reference/binaries.md).
The two sides have matching operation order for the following concrete bodies:

| Operation | Client | Server |
| --- | --- | --- |
| Flowing tick and addition | `om.a`, `om.c` | `jc.a`, `jc.c` |
| Flow-to-still conversion | `om.j` | `jc.i` |
| Still tick, neighbor and conversion | `nx.a`, `nx.b`, `nx.j` | `is.a`, `is.b`, `is.i` |
| Common mixing and fizz | `rp.j`, `rp.i` | `kv.i`, `kv.h` |
| World solid support | `fd.h(III)Z` | `dj.e(III)Z` |

The native solid-support test constructs real client and base-server GAME Worlds,
uses loaded populated records, checks genuine Registry initialization reentry,
live predicates and failure order, and performs actual maintenance with disk
reload. Its four region records include two whole-file unchanged limit fixtures.
Those are constructed native contracts. They do not establish original World
equivalence, all fluid branches, nonempty WorldAccess receivers or full population acceptance.

Separate [original support and presentation observations](../reference/world-solid-support.md)
completed 56 subject calls per side, including nine genuine prepared World cases.
Their exported Contexts contain array fingerprints. They have no native replay
or complete fluid/population qualification claim.

The public fluid regression includes an enclosed column with 125 empty cells
below a water source, crossing four Chunk footprints at its walls. Client and
base-server GAME Worlds each execute exactly 624 synchronous schedule requests,
fill the column with the expected still-water metadata and leave both deferred
sets unchanged. It also checks World Random and Math state and balanced calls
and leases.

MSVC Release previously reserved 5,464 bytes of local stack for each immediate
tick. Initializing the retained Block read in place reduces that reservation to
424 bytes. The column overflows the baseline build's 1 MiB Windows stack.
It completes with the same checks on the baseline with an 8 MiB stack and on
the updated build with 1 MiB. A separate startup with 1,089 generated Chunks
reproduced the same overflow on the default baseline stack. The updated build
and the baseline with 8 MiB produce byte-identical Chunk snapshots and complete
3,938 lighting drains with the same constructor inputs.

In twelve alternating MSVC Release pairs pinned to the same logical CPU, both
builds used 8 MiB stacks for timing. The Client's median time for the column
cascade was 15.37 ms before and 13.80 ms after. The median paired change was
−15.0%, with ten faster pairs. The interval covers the synchronous schedule
call in this fixture.

A separate
[dedicated population comparison](../reference/dedicated-world-construction.md)
passes its finite 17-call development profile; committed-code, platform and
public replay qualification remain open.

At the preceding fluid checkpoint, all 65 selected cases pass on MSVC and Linux GCC/Clang, with Linux address,
undefined-behavior and leak checks. Each host retains the same 634 selected
inputs and 56 products. The fluid test performs 487 checks on MSVC/GCC and 486
on Clang; conditional assertions follow genuine World Random draws. It covers
source/below flow, routes, regeneration, still/flow conversion, immediate reentry,
mixing, supplied versus World Random, actual drop/ignition failure prefixes and
natural scheduler/cache limits on both sides. All sixteen loaded records receive
actual GAME save clocks and LastUpdate 1000 through 1003, then reload through a
separate disk owner.

Solid support passes 4,359 checks and runtime literals pass 4,409. Existing
Entity construction, scheduling and mutation cases pass 1,276, 424 and 218.
Literal cases exercise real entered callbacks, immutable allocation limits,
retained prefixes and fresh diagnostics after a genuine initializer failure.
These are selected native runs, not the complete local-original inventory or
all concrete drop-body executions.

Independent paired source reviews cover fluid bodies, Entity binding and all
69 Block kinds across five drop roles. Base/crop paths now call the actual World
publication method at PCs 119/160 and retain its nested failure frame. The fluid
test verifies a real displaced flower publication after the genuine empty-Entity
maintenance round trip; flow continues and nonempty serialization refuses to
overwrite the saved region. Moving-piston lookup still stops at PC 14. The
[publication contract](entities.md) describes the separate native ownership and
terminal disposal limits.

## Owned Lava mixing during Player wake

Lava neighbors reached by retained Player wake use the same mixing and fizz
bodies as ordinary Block calls. The material child retains its actual scalar
query, acquisition, raw status and native continuation independently. Its
successful nullable Material result is compared with the live Water Material;
queries stop at the first contact in north, south, west, east, above order.

Level zero replaces Lava with the live Obsidian Block ID. Levels one through
four select Cobblestone. Higher levels still fizz without that replacement.
The notifying ID setter retains actual Chunk work, height observers and
recursive neighbors. Fizz keeps the original Lava receiver after the cell
changes. A Still Lava level above four can fizz again when its quiet conversion
enters the Flowing Lava addition body. Those two sounds and sixteen particles
remain distinct, with their original Random draws and callback order.

Each sound or particle captures a fresh occurrence of its evaluated World
before later arguments. The sound resolves its String before two separate
`World.r` float draws. Each particle resolves its String before two shared
Java Math double draws. Java Math uses the matching application Random profile;
it does not require Minecraft's unrelated MathHelper trig tables. The existing
WorldAccess loops retain actual failing producers and reload the live list
after ordinary success.

Source callback exceptions preserve completed block, light-queue, Random and
observer effects. Native FP admission and an outstanding child World scope
stop continuation through their own channel. Checked native cleanup closes
only recorded operands and does not repeat callbacks or argument evaluation.
The failure view points to the actual retained presentation diagnostic rather
than reconstructing it from an enclosing mutation error.

The [original packet](../../tests/reference/entity/lava_wake/README.md) and
[test record](../testing.md#lava-mixing-during-player-wake) define the
finite qualification. Scheduled ticks, light propagation, natural damage
encounters, original rendering/audio equality and general FPS need separate
evidence.
