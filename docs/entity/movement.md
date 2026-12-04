# Entity movement

The [movement interface](../../include/mc/entity/movement/movement.h) implements
the base movement body for READY Item, Falling Sand, moving particle, LocalPlayer,
and represented Mob owners. It uses their existing coordinates, watcher, Random,
counted World binding and permanent bounds. The
[source map](../reference/entity-movement.md) distinguishes complete source bodies,
original observations and native verification.

## Movement order

No-clip translates the same permanent bounds and recomputes position, returning
before any World access. A genuine null World is compatible with this branch;
native READY, canonical-kind, owner and strict-FP admission still apply.

Ordinary movement first decays smoothing and consumes an existing web flag,
including its velocity stores. It then obtains an actual pooled copy. Grounded
sneaking trims X and Z separately through the real watcher and collision query.
The main collision sweep clips Y, then X, then Z, translating the same permanent
box after each axis. The source cancellation flag can zero all remaining local
deltas without undoing an earlier translation.

A step trial copies the flat result, restores the initial box and performs a
second real query. Its downward clip uses the current float step height. A flat
horizontal distance greater than or equal to the trial restores the flat result,
including ties. Kept-step smoothing uses Java integer truncation of minY rather
than mathematical floor.

Final coordinates and collision flags precede the actual fall callback; changed
axis velocities reset only after that callback returns. Item and Falling Sand
return false from their walking predicate. The mover evaluates that predicate
through the actual virtual dispatch. Loaded-area and Block contact traversal
then precede wet, burning, damage, fire-counter and extinguishing behavior.

Extinguishing resolves the actual code literal before two Entity Random draws.
The Entity-based World sound call precedes the final fire-counter reset. A late
failure preserves the draws and every earlier field effect. The World receiver
is reloaded at each source call rather than captured once for the whole move.

## Identity and ownership

Movement retains the actual Entity, pooled initial/flat boxes and returned
[collision List views](../world/collision/boxes.md) through their final uses.
Each clipping loop reloads the current List size and selected element. A second
query can clear and refill the same K identity while an earlier view remains
held. Explicit pool reset can overwrite a held pooled box. Holds protect
lifetime; they do not freeze values or collection contents.

All private holds and views release on success and failure. Release does not
reset the pool, clear K, restore source fields, publish/remove an Entity or save
a Chunk. The actual permanent bounds remain the Entity's existing object.

Errors preserve the outer movement PC and independent bounds, collision,
Block-read, World, contact, effect and Registry children. Constructor diagnostics
remain untouched. Successful movement reports its actual return PC88 or PC2028;
effects and World queries have their own documented success frames.

## Effects and World dependencies

The [effects interface](../../include/mc/entity/movement/effects.h) reads the
actual typed watcher Map/Byte, signed flag shifts and sneak bit. Missing records
and unsupported native typed projections fail at reached operations. These
native controls do not establish general Java Object or wrong-cast equivalence.

Fall-state preserves accumulation and resets distance after the landing
callback returns. A mount forwards the fall to its held passenger before
applying its own damage and landing sound. Invalid passenger links report
a relationship failure. Item damage sets attacked,
subtracts health with Java wrapping and sets dead when reached. Falling's base
damage sets attacked without Item health changes. Item's fire override bypasses
the base immunity test; Falling inherits it. These effects do not remove World
or Chunk occurrences or create drops.

The [World dependency interface](../../include/mc/world/runtime/movement.h)
uses actual nonloading provider presence, interpolated rain strength, acquiring
sky/top queries, current WorldProvider point-Biome ownership and current Fire/Lava
statics. Even an all-air burning scan reaches its ordered class/static reads.
The distinct Entity-sound overload returns from a real empty WorldAccess List
before reading the Entity or doing its argument arithmetic. Typed nonempty
WorldAccess dispatch is implemented; concrete audio receivers remain unfinished.
Acquiring shared queries reject an
unsupported current provider binding instead of running an older context.

[Block contact dispatch](../../include/mc/world/runtime/contact.h) follows actual
canonical inheritance. The 63 native kinds inheriting the base body genuinely
return without work. Portal relationship guards, soul-sand X/Z products, cactus
damage and web's next-move flag use their actual bodies. Pressure and detector
contacts execute their real remote/metadata guards. The
[wooden pressure helper](../world/pressure-plates.md) queries actual published
entities and performs ordered activation, notifications and scheduling. Stone
and Player Class queries and the detector's positive helper remain explicit
reached dependencies. No empty Class query or substitute Entity supplies them.

## Native limits

`mc_entity_move` accepts an optional `mc_entity_move_limits`. A null limits
pointer selects 1,048,576 work units. Units count ledge collision attempts,
indexed clipping iterations and contact cells. Exhaustion returns LIMIT at the
pending source operation with its completed prefix; it never reports truncated
work as successful movement. This is a native bounded-execution policy rather
than original Java behavior. Allocation and descendant query limits remain
separate; this is not a total simulation-work or elapsed-time bound.

The implementation requires strict x86-64 binary32/binary64 evaluation. Inputs
are not clamped to finite values, and source association, narrowing, signed zero
and wrapped integer behavior remain significant. Numerical source review and
original observations do not themselves qualify every compiled composition.

## Movement diagnostic cost

Living travel runs its movement body in the private frame it already
owns. The public entry still publishes its diagnostic on return. Both
entries share the same movement code, including the return PC, work
counts, reached child diagnostics, and cleanup. The native fixture
compares no-clip, ordinary movement, and a pending clip failure on the
same restored Entity and bounds.

Movement, travel, World, and effect initializers leave each initialized
child to write its own fields and sentinels. A successful World movement
query initializes the returned diagnostic directly. Burning scans keep
their private scalar frame across successful cells. A failure on the
second cell retains its coordinates and World/Chunk read PCs, with earlier
effects and the Boolean output preserved.

Two paired heavy-cave profiles recorded about 16,425 movement calls per
run. Median movement time per World tick fell from 5.25–5.36 to 2.28 ms.
Each baseline initialized its movement record about 33,450 times per run.
The candidate initialized it 17,025 times. Median initializer time fell
from 2.59–2.66 to 0.72 ms per tick. The measured spans overlap.

Two separate pairs per scene ran 10 seconds of Far gameplay at 854×480 on
DISPLAY2. Ordered actor state and scheduler work matched over 200 shared
World ticks in each scene, covering 16,425 and 3,780 actor dispatches.

| Cave | Median FPS, before → after | Median p99 frame ms, before → after |
| --- | ---: | ---: |
| Heavy | 44.27 → 52.98 | 39.50 → 33.54 |
| Lighter | 61.50 → 62.55 | 26.53 → 25.65 |

The typed Watcher Byte read keeps its admission result and lookup
diagnostic in small local values. It publishes the full diagnostic
directly to the caller when requested. The getter keeps the Entity hold
through the lookup, preserves its failure PC and leaves the Byte output
untouched on failure.

In Windows Release, an isolated benchmark alternated a client Item and
a server Falling Sand Entity. Each of four fresh processes per variant
timed 12 batches of 300,000 reads in each diagnostic mode. Median time
per read fell from 1.581 to 0.947 µs with a diagnostic, and from 0.957 µs
to 14.3 ns without one. The Byte sums, holds and Random state matched.

## Verification scope

Focused MSVC, GCC and Clang receipts pass five cases: `entity.movement` with 544
checks, `world.movement_dependencies` with 202, `world.nearby_entities` with 606,
`world.collision_boxes` with 732 and `world.queries` with 6,114. Linux enables
ASan/UBSan/leak checks. These finite
constructed contracts cover actual GAME owners, collision order, step/tie
behavior, web delay, effects, late failures, native limits, mutable aliases and
retirement. All 476 C files and headers pass the requested clang-format18 style.
The final World test also passes a fresh GCC recheck after explicit test-output
initialization; production bytes are unchanged. Full local suites were not run
because retained builds exceeded available disk space. The configured native
inventory is 167 MSVC and 169 per Linux compiler; hosted CI runs that complete
inventory separately.

The [native replay](../../tests/tools/entity/movement/compare_movement.py) passes
all 59,654 qualified client rows and 24,109 intact server rows on MSVC, GCC and
Clang. Each server process executes the complete 35,748-input prefix, including
11,639 state-only rows, to preserve real pool history. All snapshot bits, pool
tails, aliases and intermediate sequence snapshots compare exactly. The only
row-field differences are independently guarded native-failure spelling and
the disclosed native field-preparation provenance. Constructor Math entropy
remains independently retained.

These probes relink byte-identical qualified core archives with unchanged
production/fixture inputs. A later Python-only bootstrap fix has a separate
input binding to the unchanged C objects and binaries; it is not a new C build.
This replay does not add a full current local-suite result. The original server
family remains incomplete, with its disk/receipt/provenance limits retained.
The source map records [reproduction and exact scope](../reference/entity-movement.md#retained-original-native-replay).
Completed original normal movement and nonnull-World traversal remain unqualified.

Other Entity kinds, walking-positive descendants, active Item/Falling ticks,
landing/drop behavior, detector helpers, concrete audio WorldAccess receivers,
unowned passenger recursion and whole-game acceptance remain
unfinished. Implementing movement does not complete those gameplay routes.
