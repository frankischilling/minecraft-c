# Scheduled update state

The [entry API](../../include/mc/world/schedule/entry.h) owns one stable scheduled
record: full signed X/Y/Z/block values, signed due time and a signed sequence.
Construction allocates before consuming the shared sequence, advances that
sequence with Java long wrapping, then stores its old value in the record. The
GAME World class owner shares the lazily initialized sequence across its Worlds;
constructing another World does not reset it.

Equality uses all four key integers. The original wrapped hash is
`((((x * 128) * 1024) + z * 128) + y) * 256 + block`; collisions remain distinct
keys. Comparison uses signed due time and then signed sequence, without
subtraction or an extra coordinate tie breaker.

The [membership API](../../include/mc/world/schedule/membership.h) retains the
same record owners. Duplicate insertion preserves the existing owner and returns
false, including at its configured entry limit. An equal distinct query can
remove an entry; removal releases the stored membership hold. Other holds remain
valid. Checked growth stages new storage and the candidate hold before publishing
changes, and its allocation ceiling covers overlapping old/new bucket arrays.

Uniform time shifting changes the actual retained records with wrapped long
addition. It neither rebuilds ordering nor changes membership. The audited
membership snapshot exposes bucket traversal without callbacks. New records
append to linked bins; growth preserves their low/high split order. This matches
the recorded JDK17 linked-bin histories, including the two Fire requests that
exposed the former reversed order. Collision-tree and identity-dependent order
remain unqualified.

The [ordered owner](../../include/mc/world/schedule/ordered.h) preserves the
captured library profile's red-black tree history. Insertion and removal search
from the historical root using current time/sequence fields. Insertion keeps the
stored identity on a comparison-zero hit; a path miss can insert another node holding the
same record. Each node owns a separate hold. Structural-first lookup follows
left links and returns an independent hold without comparing or removing.

After wrapped time changes, removal can miss even the record returned by first.
The tree remains in that state. Two-child deletion transfers the successor's
existing hold and retires the matched hold without allocating or retaining.
Empty first has a distinct exceptional status. Explicit native node/byte limits
preserve outputs and collection state on failed admission; they do not model
every original VM allocation failure.

World admission, immediate updates, tick draining, callbacks and persistence
remain outside these collection APIs.

Both collection owners expose allocation-free snapshots into caller-provided
pointer arrays. E follows structural in-order occurrences, including repeated
identities after mutable-key insertion; it does not sort or repair the tree.
F visits every current native bucket entry. Short buffers and invalid arguments
preserve the output array and written count. Empty snapshots accept a null
array with zero capacity, including after a populated owner is emptied.

Snapshot pointers are borrowed. Removing their owning entries can release the
record even while the collection itself remains alive. A caller needing later
access must retain the actual record separately. Snapshot reads acquire no
holds and change no fields, bytes, owner counts or collection history.

## World insertion

The [GAME scheduling entry](../../include/mc/world/runtime/scheduling.h) implements
client `fd.c(IIIII)V` and base-server `dj.c(IIIII)V`. Dedicated `dp` inherits this
method; its same-named shadow fields are not the base E/F owners. This mapping
does not qualify a dedicated-server runtime or its provider startup.

The operation constructs a fresh `qy`/`ki` record before testing current World.a
or the nonloading radius-eight presence box. Ordinary absence, duplicate keys and
immediate no-ops still consume the shared sequence. Signed coordinate arithmetic
wraps before the region test; it does not add a block-access border preflight.

With a false immediate flag, presence success permits insertion. Positive block
IDs first receive current Info time plus the signed delay with long wrapping.
Nonpositive IDs retain default due time zero without reading Info. F.contains,
F.add and E.add use the same record at separate source boundaries. An equal key
keeps the old owner/time/sequence even when the new delay differs. Ordinary false
from either add is discarded; failed E insertion retains successful F insertion.

With a true immediate flag, the operation instead acquires the actual current
block, compares its full ID, requires it positive, captures live Block.m and
invokes the selected tick with current World.r. It does not read delay, Info or
E/F on this branch. The fresh record remains held through synchronous calls.
Base/inherited empty tick bodies return normally, including with a null Random
that is never dereferenced. Reached concrete bodies without an implementation
fail explicitly at their actual entry. [Flowing and still bodies](fluids.md)
now execute through the same dispatch. This does not complete fluid/falling,
plant, fire, drop, entity or other synchronous gameplay descendants.

The presence body is shared with log/leaf removal. It visits chunk X then Z,
reloading current provider v for each nonacquiring contains call. Its early Y
rejection and empty/reversed ranges remain distinct from normal block bounds.
Neither insertion nor this helper drains queues or performs a later tick.

The native diagnostic exposes the separate scheduled-class initialization latch
and next sequence without active use. The World and local record remain held
through resource callbacks and nested calls. Failure reports separate World,
presence/provider, collection, Registry and concrete-tick frames and preserves
all reached effects. Native admission leaves earlier World diagnostics intact.

Ordinary Falling Block and fluid hooks pass their own schedule diagnostic to
the World scheduler. Each call keeps that storage through its descendants and
reads it only after a failure. The scheduler initializes the supplied frame
and publishes the same reached diagnostics in place. The public API still
returns a canonical diagnostic on success.

Initialization clears the outer fields separately from the nested Block-tick
diagnostic, which has its own canonical initializer. Two matched DISPLAY2
pairs agreed on 160 World ticks each, with 60,074 and 63,263 ore writes and
43 and 44 matching live Chunk digests, respectively. Median sampled Gravel
addition fell from 30.20 to 22.61 ms. Measured ore placement fell from 177.68
to 169.63 ms. The remaining four runs followed different World state paths
and were excluded from the timing comparison.

F/E retain their separate entry and allocation limits. Checked record allocation
also applies to discarded requests and locals held through reentry. The World
constructor's direct-byte counter is not a combined dynamic scheduler budget.
These policies do not reproduce Java allocation/exception timing or introduce a
global recursion/work limit. Explicit [native retirement](construction.md) keeps
E/F inspectable, including an F-only prefix, until final free releases only their
owned holds. It does not repair queues or execute pending game work.

World tick processing, queue persistence and complete original/native scheduling
comparison remain unfinished. The source bodies above establish ordering; they
are separate from the collection replay and finite native contracts below.

## Retained scheduling during Player wake

The retained client entry shares the ordinary `fd.c(IIIII)V` body with an
explicit caller-owned execution frame. It borrows the canonical result without
resetting it, retains an interrupted record and lower query, and checks the
actual evaluated World scope. Successful retirement releases the local record;
failure preserves completed sequence and queue effects for checked cleanup.

The [Cactus/Reeds wake path](plants.md#owned-cactus-and-reeds-neighbors-during-player-wake)
reaches deferred scheduling through Sand neighbors and the Water conversion
beneath a Bed. Each request constructs a real record before checking radius
presence. The prepared footprint lacks that radius, so F and E remain empty
while the shared class sequence advances. Sand requests one record after the
bottom plant's cell callback returns. The Water path requests one during
Flowing Water addition and another after the range callback. A throwing range
observer preserves the first request and `World.o=true`; it prevents the second
request and flag restoration.

The [original packet](../../tests/reference/entity/upright_plants_wake/README.md)
contains 21 prepared calls from each of two fresh unchanged-original VMs.
Passive observations retain the actual `qy` initialization state and sequence,
both E/F memberships and the reached World flag. Sequence starts at zero before
first initialization and ends at eight. Each native replay receives its
profile's exact original pre-call class state as an explicit prepared input;
it does not normalize a native result or establish natural constructor order.
Windows pairs this state within the 2,628 selected original values and retains
the distinct range-exception prefix through cleanup. The
[test record](../testing.md#cactus-and-reeds-during-player-wake) records the four
additional ownership controls and broader validation status.

The retained immediate branch still stops at its selected virtual Block tick,
`fd.c:142`. Broader tick execution requires its own retained caller. Owned Lava
mixing now has its separate [Player wake qualification](fluids.md#owned-lava-mixing-during-player-wake). These explicit
boundaries do not qualify nonempty deferred sets, general fluid ticks, Lava,
queue drainage, persistence or complete natural scheduling behavior. The
ordinary entry and earlier collection results below retain their own scopes.

## Scheduled drain during World tick

World ticks use their existing diagnostic record for the scheduled drain.
The standalone drain still builds a private record and copies it to the
caller after the operation returns. A later tick has its own record, so it can
run while an earlier failed tick remains retained. The active-call guards and
failure receipt ownership cover both paths.

The drain reads the live Block registry entry directly when the Registry is
ready and idle. Cold, entered, null-array, and out-of-range cases still run
the checked Registry operations. Each scheduled callback reads its record and
the current World Random before dispatch.

Eight alternating Windows Release pairs used the same workload object and
replaced only the simulation library. Median time per World tick moved from
8.78 to 7.49 µs with an empty queue and from 1.647 to 1.614 ms with 192 due
wooden pressure plates. The dense runs matched callback counts and order,
released metadata, World time, empty queues, and owner counts. These timings
cover the World tick while the fixture has no Players.

Four focused tests passed on Windows and under Linux ASan and UBSan. They cover
scheduled queue limits, pressure-plate callbacks, and the earlier failure
record retained across a later successful tick.

## Native validation

`world.scheduling` passes 424 checks on native Windows MSVC and Linux GCC/Clang,
with Linux address, leak and undefined-behavior sanitizers. All 60 selected cases
pass on each compiler, including the existing GAME construction, mutation,
Registry, collection and persistence contracts. Each host retains the same 624
selected inputs and its 51 actual products.

The new case uses seven genuinely constructed client Worlds, three class owners,
real Registry bindings and twelve loaded known-empty records. It checks lazy
shared sequence state, duplicates, full IDs/coordinates, signed time wrapping,
ordinary absence, reversed presence ranges, immediate empty ticks with null
Random, reached Registry/concrete-tick failures, separate F/E limits, F-only
failure effects and retained ownership through retirement. A temporary actual
RAW Info owner checks that scheduling reads the time field without a constructor
phase gate. Synthetic sequence wrap and explicit receiver-field controls remain
native experiments; they are not original-game observations.

Final maintenance saves all twelve records using the actual GAME clock, verifies
their region timestamps against the child execution interval and unloads the
actual owners. This covers the test's known-empty loaded route. It does not
qualify scheduled-state serialization or complete save interoperability.

Reproduce with `ctest --test-dir build -R "^world.scheduling$" --output-on-failure`.
The normal driver retains inputs, outputs and fresh owned save files. Runtime
cases in this new unit use client Worlds; paired source establishes the
base-server mapping, without a new native server scheduling qualification.

## Original observations

The project-owned [observer](../../tests/reference/world/SchedulingObservation.java)
uses the unchanged [mutation observer's](../../tests/reference/world/MutationObservation.java)
genuine World construction and context reader. Separate fresh client and base
server experiments each completed 18 direct scheduling calls with natural zero
exit. Each retained transcript contains 39 complete context objects, full E/F
iteration and record identities, actual outcomes and flag-restoration receipts.
All 18 framing controls reject per side. The initial static sequence remains
unobserved until a real scheduling call returns normally.

Both observed queues finish with eight records. Duplicate scheduling retains the
old record while consuming another sequence value. Wrapped presence ranges
admit full coordinate and block-ID keys; absent and immediate no-op calls still
consume sequence values. These are observations of the recorded calls, rather
than a universal scheduling result. The optional present-stone tick was skipped
on both sides because neither genuine setup supplied a suitable footprint.

No original class, queue, time or Random state is replaced. Explicit a/o/B inputs
are restored after recording the source effects. Constructor internals and
inspector effects outside the measured World state remain uninstrumented. These
captures have no native replay, helper-free control equivalence, dedicated route,
population, tick-draining or save-interoperability claim. See the
[reference evidence and reproduction](../reference/state-records.md).

## Collection validation

`world.scheduled_membership` exercises 385 native contracts for collisions,
identity, wrapping, separate holds, growth limits and unchanged failure outputs.
`world.scheduled_ordered` adds 984 native checks for identity, limits, successor
holds, deletion histories, mutable-key search paths and full borrowed snapshots.
Both suites pass on
Linux GCC 13.3 and Clang 18.1 with address, leak and undefined-behavior checks,
and native Windows MSVC 19.51 without sanitizers.

The ordered replay matches 13,584 captured JDK public-API steps on those three
compilers. Its project-owned Java records compare the source-proven time/sequence
pair; it uses no original game classes. This qualifies the finite collection
profile, while original/world scheduler comparisons remain pending. See the
[source evidence and fixture provenance](../reference/state-records.md).

### Linked-bin membership and Player-chunk traversal

The project-owned scheduled-membership Java observer records 140 complete
public-API responses. Native normal and optimized readers compare each response,
including duplicate/equal-distinct owners, remove/reinsert histories, wrapped
keys and growth through 13, 25 and 49 entries. Nine corruption controls reject
altered responses. The original Fire packet separately observes actual World
E/F sets; these collection-only experiments do not substitute for that evidence.

The Player-chunk observer records 1,083 complete responses and six full
checkpoints. Existing native integer-set traversal matches them without a
runtime change. The real Fire random-tick profile visits 361 Player-centered
Chunks and executes 28,880 samples. A 289-Chunk spawn domain has a different
first entry and must not be used to infer that random-tick order.

Both collection fixtures use the recorded JDK17 library profile. Raw Comparable
scheduled records do not make equal-hash collision-tree ordering deterministic;
the finite linked-bin result does not qualify arbitrary identity-based tree
histories. See [Fire source bodies](fire.md) for the reached gameplay comparison.

### Scheduled key hashing

Membership computes the existing coordinate and Block hash with unsigned
32-bit shifts and additions. Those operations preserve the wrapped
integer value, including collisions and negative keys. Equality
continues to check the full coordinates and Block ID.

Eight alternating Windows Release pairs timed the fixed hash loop and
the first 1,000 removals from two authored 1,001-record queues. The queue
fixtures isolate scheduler work with entries at Y = −100. The direct
hash median moved from 7.23 to 1.30 ns per key. Paired elapsed medians for
the sequential-key and mixed-key drains fell by 5.54% and 5.65%,
respectively. Both drains kept the same removal counts, surviving
record, collection order and ownership state.

The numerical comparison matched all 327,680 extreme and seeded key
tuples against the previous wrapped arithmetic. Both implementations also
passed the same membership, ordered-set and World scheduler controls.
