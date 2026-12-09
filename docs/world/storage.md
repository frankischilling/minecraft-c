# World storage ownership

`mc_persistence` composes the shared C world and storage libraries. It has no
Java, graphics, audio or socket dependency. The world-store implementation is
connected to the acquisition coordinator. Native MSVC/GCC/Clang copied-world
and exact-source acceptance passes for the finite foundation scenarios at
`9ad690d83592f127b9bb39d7233e8eef06fd0029`. See the
[checkpoint evidence](../reference/storage.md#exact-source-storage-checkpoint).

The separate [SavedData manager](saved-data.md) owns ID counters, named MapData
values and ordered save occurrences. Its path-based entry copies
`data/idcounts.dat` and uses that data directory for named files. ID writes
directly overwrite raw NBT; dirty named values directly overwrite gzip under their own
name. Both routes have separate caught-error and partial-file contracts,
without a session check or metadata rotation. The
[named comparison](../reference/population-named-data.md) retains the finite
default-map scope; original filename and stream-failure behavior, trackers and
gameplay restart remain unqualified or unfinished.

[Minecart inventory and storage](../entity/minecart-inventory.md) now has a
separate native contract for semantic NBT, per-occurrence provenance and genuine
GAME load/save/reload. Its [native validation](../reference/minecart-inventory-nbt.md#native-validation)
keeps the staged native failure control separate from the full loader route.
Existing Item/Falling storage evidence retains its recorded scope and source
binding. Original/native Minecart inventory, NBT and storage equality remains
pending; optional unknown-field preservation is native policy.

The eleven client Overworld [Mob NBT hooks](../entity/mob-nbt.md) now connect to
actual source World factory/import and fresh semantic saves. Their separate
native World reload and counted Wolf owner controls do not extend the historical
Item/Falling/Minecart checkpoint or supply a legacy Mob unknown-field overlay.

## Source SaveHandler and World ownership

The selected client load uses the source SaveFormat's actual
[`mx/fm` SaveHandler](save-handler.md). Its class context shares the existing File
and Logging namespaces and the bound `rj` region namespace. The source handler
retains its actual world, players and data File identities and the constructor's session-lock
output prefix. Its legacy root is NULL. Path-based Store operations refuse this
owner; callers use the typed source interfaces instead.

The [retained client load call](../../src/client/world/load_world.h) keeps the
selected folder and display-name `mc_world_info_name` identities. The folder
goes directly to SaveFormat and the display name directly to the World
constructor. File construction uses the existing UTF-16 File namespace; these
arguments are not converted to UTF-8 and reconstructed. Opening the handler
still creates the reached directories and replaces `session.lock`, including
when the players-directory boolean is false.

In the load/create constructor, the World acquires its own source Store
occurrence before publishing `w264`. Its `hc` constructor acquires another at
`a39`. The World publishes `z276` only after SavedData returns, then invokes
the same handler's metadata method at 281 and publishes its actual nullable
Info at 286. A loaded Info receives the same supplied display-name identity at
the source setter at 390. That setter updates the Info's name in memory;
metadata persistence remains a separate source call. Its scalar cells and
retained Data remain independent of the metadata input's later native cleanup.
Native READY describes completion of the represented World constructor; it does
not establish a completed client
entry or rendering attachment.

Source metadata uses actual FileInputStream, GZIPInputStream, DataInputStream
and NBT owners. A missing primary file selects `level.dat_old`. An exception
while reading an existing primary does not authorize a backup read: the source
call stops at its reached diagnostic dependency with the original cause and
input prefix retained. The World keeps complete typed source errors by value,
including SavedData and loader construction/retirement errors. It retains an
unpublished failed SavedData candidate separately from `World.z`. The normal
source loader owns the actual `ld`/directory File and shares the same Store and
region namespace. Failed calls do not publish a ready World or retry source
construction on that identity.

Native cleanup retains the App, Settings, class namespaces and handler while
their children can still use them. It retires the actual terrain/Loading calls,
clears only this call's captured failed Player candidate, and ends its owned
Player/view/input occurrences before releasing the World. Foreign retained
Loading or SaveFormat failures keep their original caller's cleanup rights.
An external Player or movement-input occurrence can keep this load call and its
App dependencies alive with BUSY. Native cleanup never releases an unknown
borrowed Player or treats App.h and App.i as one occurrence.

World cleanup first retires the joint Entity/TileEntity containers, then its
concrete pending/cache descriptors and registered contexts. Store Chunk records,
including failed stages, retire individually under their existing lease and
reference checks. Final World free retires its pending/published `hc` and `ld`
before releasing the source `w` occurrence. A later BUSY can follow an earlier
consumed child; the same World, remaining slots and typed cleanup errors stay
available for retry. The load call retires its own handler occurrence after
World free. SaveHandler teardown leaves directories and the session file in
place and does not save, roll back files, flush the shared region cache or replay
a source close, unload or constructor.

The `regions.h` transport and path-based metadata contracts below retain their
separate scope. Their whole-file buffers and copied paths do not replace the
source owners. Both transports feed the canonical staged GAME owner described
later. The source-constructor controls cover input and cleanup prefixes;
complete terrain preparation and original client entry remain outside those
controls.

## Stable chunks

[`storage/chunk.h`](../../include/mc/world/storage/chunk.h) owns the runtime
state, five fixed arrays and original NBT document at stable addresses. Cache
maps and insertion lists borrow that state. Retire every such reference before
freeing its owner; replacement does not make an older list entry safe to free.

Decode requires `Level` and `Blocks`, exact known types, 32,768 block bytes,
three packed arrays of 16,384 bytes each and 256 height bytes. Rejecting missing/short/oversized
arrays is an explicit C malformed-input restriction. Original getters return
empty arrays and do not trigger the apparent null-repair branches. C never
invents finishing or rebuilt lighting to conceal that difference.

Passive stored coordinates come from Level even when they disagree with the requested slot.
LastUpdate is ignored. Minimum, active, dirty, never-save and last-save time
begin at zero; a later successful acquisition stamps live world time. Frozen
registry normalization is a separate block-only operation, with no height,
light or dirty mutation.

In the passive storage path, Entity/TileEntity compounds and unknown root/Level children remain opaque. Building
an independent result writes explicit LastUpdate and known current state.
Nonempty opaque lists permit only unchanged arrays,
coordinates and population state. Other edits fail. Normalization of unknown
block IDs can therefore make an opaque record unwritable; the source remains
available instead of being silently replaced. Opaque retention does not run
factories, register world objects or establish subtype persistence.

Actual [live Entity publication](entities.md) is separate from opaque NBT.
Writers refuse nonempty concrete Chunk lists before resetting q or writing a
region. Terminal native disposal does not make those Chunks serializable after
their Entity lists are cleared. No Entity save format or copied-world Entity
interoperability follows from the current insertion methods.

### Block ID normalization

Normalization validates all 256 registry entries before touching the Chunk.
When retained IDs fill one range from zero, x86-64 compares 16 Block bytes
at a time against the highest retained ID and clears bytes above it. Sparse
maps still use the individual entries. An identity map needs no writes, and
an all-zero map clears the Block plane in one fill. The stored-Chunk test
checks every byte value against eight cutoffs, including 127 and 128.

Each profile loaded 289 authored saved Chunks through the World and
ChunkProvider, using twelve alternating Release pairs per platform on a
Core i9-10900F. The worlds contain empty Chunks, layers of valid Block IDs,
or the same layers with sparse unknown Block IDs. All five Chunk planes,
cache counts, retirement and input files apart from the new session lock
matched. The table shows median elapsed milliseconds and median paired
elapsed reductions.

| Saved Chunks | Windows MSVC | Reduction | WSL GCC | Reduction |
| --- | ---: | ---: | ---: | ---: |
| Empty | 55.08 → 51.91 ms | 6.0% | 51.41 → 49.19 ms | 4.3% |
| Layered | 47.49 → 44.29 ms | 8.0% | 42.56 → 40.07 ms | 6.2% |
| Mixed IDs | 47.04 → 44.79 ms | 6.0% | 42.34 → 39.86 ms | 6.4% |

Unchanged-build paired elapsed differences ranged from −0.3% to +1.8%.
In a separate Windows test, normalizing 128 resident Chunks filled with
every byte value took 0.46 million thread cycles with the contiguous map
and 3.99 million before the change. The sparse-map lookup stayed within
repeat variation. Streaming NBT parsing still accounted for about 35.5 ms
of a separate 54.5 ms Windows empty-Chunk profile. These timings cover CPU
loads with cached files. Frame time and FPS still need measurement.

## Native region transport

[`regions.h`](../../include/mc/world/storage/regions.h) maps full signed chunk
coordinates to `region/r.<x>>5>.<z>>5>.mcr`, using each coordinate's low five bits
for the local slot. One explicit owner can serve several dimension roots.
Cache keys retain stable lexical paths, without canonicalization. Callers must
avoid aliases and concurrent external writers.

A live hit retains its image. A miss at 256 entries clears the whole cache;
C strong ownership replaces the original GC-dependent SoftReferences. Reads
can create a missing region directory and fresh header, as the original
read/write route does. Existing malformed files are never repaired by reading.
The diagnostic reader may still select a valid record from a partly malformed
file. Unsafe whole images cannot be rewritten.

Read returns an independently owned decompressed buffer. Write compresses raw
bytes as zlib, applies the image allocator and stages a sibling file before
checked replacement. Existing temporary-file collisions are never overwritten.
Failure does not publish the changed cached image. Cleanup touches only a file
created by that operation. Growth includes unconsumed new-header bytes and is
returned/reset after a successful write.

Native helpers validate bounded UTF-8 paths, use wide Windows APIs, check file
types, lengths and close results, and preserve outputs on failure. They provide
no containment, symlink exclusion or concurrent-writer protection. Network UNC
behavior has not been validated. No fsync, crash-safe recovery or power-loss
durability is claimed.

## Path-based World-store ownership

[`store.h`](../../include/mc/world/storage/store.h) owns metadata and retained
chunks while borrowing the shared region owner. It creates data/optional-player
directories and the eight-byte session token. The constructor boolean controls
players-directory creation, not read-only access. Opening always replaces the
session token, including when that boolean is false. Session checks compare
only the first eight bytes and allow trailing data; they are not OS locks.
Metadata and chunk writes check the token before changing their target files.

Metadata loading tries `level.dat` then `level.dat_old`; `_new` is ignored.
Missing Data defaults successfully. Resource failures stop rather than hiding
behind a backup. Both missing files return `MISSING`; invalid files return an
error instead of implicitly starting a new world. Failed loads retain the
previous metadata owner and borrowed views.

Legacy `save_info` forces the McRegion version 19132 in an independent result and writes
the supplied clock as LastPlayed. The retained info's loaded LastPlayed field
does not change. The complete gzip `_new` file precedes checked current/old
rotation. A failed step stops with recovery files retained; it is not a crash
transaction. Opaque Player and unknown fields survive. Player replacement,
removal or introduction is refused at this seam. This intermediate preservation
is stronger than the original fresh serializer and empty-player-list behavior.

The separate typed `save_world_info` path retains the Info's version and uses
its actual no-list serializer and internal wall clock. It accepts that owner's
Player without the legacy pointer guard or a new Dimension read. Session
admission precedes serialization as extra native store policy; the original
one-argument handler has no internal check. Shared gzip/rotation code replaces
only the store persistence view after success. Live Info fields/references stay
independent; reached Player rename survives later codec or file failure.
The [binding record](../reference/world-info-runtime.md) explains the distinct
World/list-save gap.

Dimension 0 uses the world root; -1 uses DIM-1. Storage loads apply a copied
registry map. The generic acquisition adapter permits generation only for missing
records, refuses unreadable data and refuses opaque activation. GAME uses a
separate staged protocol described below. The coordinator owns cache publication,
activation and loaded time stamping; unknown-NBT serialization remains separate
from [live TileEntity ownership](tile-entities.md).
Explicit chunk writes update live SizeOnDisk after commit; save eligibility,
dirty reset, last-save stamps and save/unload scheduling remain caller-owned.
The typed runtime variant instead adds growth only to its supplied READY Info,
without requiring store metadata or changing the legacy store counter. Shared
storage does not broadcast growth to another World's Info.

Each load retains a new stable chunk identity, even for a previously loaded
slot. The default owner limit is 512 chunks, including retained failed stages.
Individual retirement checks exact identity leases and registered references.
Freeing a store requires retiring every cache/list reference first; it does not
save chunks, remove the lock file or clear the borrowed region cache. The
copied registry map must contain only zero or each entry's original index.

Metadata gzip, chunk NBT and the shared region transport have separate limits.
The store's compression limits apply to metadata, while chunk compression uses
the borrowed region owner's limits. These bounded operations do not form one
process-wide allocation budget.

## Staged GAME loading

The internal GAME decoder preserves fixed-shape transport admission while
deferring Entity/TileEntity list semantics. Its actual Chunk starts with q=false.
The Store attaches the same decoded owner and concrete header to its canonical
ownership chain before exposing a stage and one coordinator lease. Native
state/data/array identities remain stable through imports and normalization.

Simulation traverses Entities first through the actual bound Entity namespace
and Item constructor/read. Every normal factory return sets q=true277, including
an unknown-name NULL. Nonnull results enter the same held Chunk directly at289,
then receive independent Entity/Stack provenance. A native ordered journal
records only those completed results. Unsupported constructors and later read,
insertion or provenance failures preserve the reached prefix. Only normal
completion of every Entity allows Chest/Spawner TileEntity factories and local import. Only after
both loops return does the Store normalize those same block bytes and publish
ordinary load success. A wrong-location result stops at the unfinished Region
diagnostic after first imports, preserving them before normalization or a second
builder. Generic decode/load and the old known-empty native route retain their
separate contracts.

The journal is tied to the exact decoded root/List owner and source count.
Known records are consumed; unknown normal-NULL records remain opaque in that
Store only. During GAME save, current semantic records fill consumed baseline
positions in stream order, surplus consumed positions disappear, extra current
records append and unknown records retain relative order. No retained known
payload replaces live state. This is an intermediate native preservation policy;
the original fresh writer discards unknown fields. The journal's own bounded
allocation and the retained document keep separate native budgets.

Every attached failed stage remains owned, capacity-counted and enumerable.
Failure balances only the coordinator lease and disables source continuation.
It preserves source fields, earlier Map/Stack/class effects and independent
external leases. Incomplete stages refuse saving before session or serialization
effects. Pending or failed imports require joint terminal container retirement
before individual owner retirement, even when source active is false. Completed
chunks retain ordinary retirement after unload, subject to their actual leases,
registered references and borrowed-view obligations; the continuing World need
not be terminally retired.

`mc_world_store_free_checked` validates the complete known ownership graph before
releasing anything. Registrations, reservations, leases, invalid owners or live
runtime containers preserve the caller's owner pointer and all resources.
Successful close releases quiescent owners and clears that pointer. The Store
must still outlive borrowing Worlds and unregistered views. The legacy void free
retains its quiescent caller precondition. Neither close path saves or removes
the session file.

Decoder/document and header limits remain separate native budgets. A staged
load is not a whole-process heap limit, original malformed-array repair profile
or complete live Entity/TileEntity save implementation. The separate
[live GAME coordinator](saving.md) now composes supported Chest/Spawner records
and explicit empty live Entities over this same stored owner. Generic opaque
editing APIs retain their separate restrictions.

## Verification limits

`world.stored_chunk` tests ownership, shape/type restrictions, transient
defaults, explicit clocks, opaque edit guards and failure preservation.
`tools.chunk_storage_reference` compares complete original-derived local state
and supported fresh schemas, with separate C preservation/refusal checks.
`reference.chunk_storage` runs fresh genuine worlds and original loaders.

`tools.regions_*` checks owned filesystem scenarios, including nine global
mappings retained from original observations. Remaining transport scenarios
are constructed C contracts. They cover Unicode paths, cache clearing,
gzip/zlib interoperability, complete unrelated/dead-byte preservation, limits,
replacement failures and temporary-file collisions. They do not establish
original GC timing, concurrent mutation or failed-I/O durability.

`tools.world_store_interop` exercises native ownership, fallback, sessions,
rotation, dimensions, accounting and the actual load callback using paired
original-derived inputs and separately constructed C policies. At the accepted source checkpoint, all 71 selected tests pass without skips
on each of MSVC/GCC/Clang, with Linux ASan/UBSan. The separate
`reference.world_storage` profile opens original-created copies in C, opens
C-created containers in both originals and reloads both routes in fresh C
owners. It covers explicit dimensions 0/-1, signed storage boundaries and
opaque Boat/Sign transport. Independent source/provenance, typed-state,
clock/control and byte-preservation audits pass on all three hosts; all 74
Java-free world-harness guards pass as well.

These are finite seed23/API-context results. Entity/player simulation,
every subtype serializer, gameplay save/unload scheduling, dimension-transition
sharing, running-server persistence and crash recovery remain separate required
behavior. See [storage evidence](../reference/storage.md) for exact manifests,
controls, deliberate departures and excluded attempts.
