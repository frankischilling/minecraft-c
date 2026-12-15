# Source SaveHandler

The source SaveHandler uses the same opaque WorldStore identity as the storage
module. Its native class scope retains the shared File namespace and Logger.
The constructor follows the original order: initialize the Logger, allocate the
Store, sample the session token, construct the world/players/data Files, create
the reached directories, and write the eight-byte big-endian `session.lock`.
SaveFormat returns that same completed Store. Failed candidates retain their
actual Files, streams, directory effects and typed causes for cleanup.

Metadata reads use the real FileInputStream, GZIP, DataInput/NBT and WorldInfo
owners. The method checks `level.dat`, then `level.dat_old` when the primary is
absent. If both are absent it returns NULL. A caught read/schema exception stops
at its actual, unfinished `printStackTrace` call; it does not silently continue
to the fallback. Successful reads transfer the actual WorldInfo occurrence.
Retained document/Data/Info aliases remain valid until their own holds end.

Session checking reads exactly eight bytes through the existing DataInput
scratch/readFully implementation, compares the live Store token, closes the
stream and returns on a match. Short reads retain their actual intake and
finally-close effects. A mismatch or caught I/O error reaches the original
exception allocation, which remains an explicit dependency. Native cleanup
never deletes the lock, invents a source exception, or repeats a consumed close.

## Retained session mismatch and terminal retirement

A real token mismatch stops the source session method at `fm.b:42`, before
allocating the unfinished `us` exception. Its native failure retains the token
comparison at35, an inactive DataInput at position eight, zero reader close
calls and an actually open FileInputStream. No thrown exception, source
finally-close, return or repaired token is credited.

Native terminal admission recognizes only that exact retained prefix. It checks
the typed File namespace and File identities, completed reader scratch owners,
eight bytes actually read, the unclosed native descriptor and one exclusive
FileInputStream hold. It also rejects aliases with metadata/output Files.
Active or independently retained stream occurrences return BUSY; extra Handler
holds retain their existing BUSY rule. The admission helper only inspects
state. It performs no I/O, source close, release or diagnostic mutation.

Actual terminal retirement later releases the retained native owners. In the
Windows UI control the handle is closed before the fixture restores and reads
back the original exact eight-byte token. The source failed call remains
failed. The [native save/title record](../client/world-saving.md) separates this
cleanup from normal leave and fresh-title construction.

The source-World regression first fails against the old runtime on both hosts,
then passes the eight default profiles on Windows and sanitized Linux. Real
external FileInputStream and Handler holds each produce BUSY with passive state
unchanged; releasing them permits retry. Metadata, region bytes and Info size
are preserved. The token is restored only after final native retirement.

### Windows input classification

The input owner opens the descriptor and checks the handle's file type.
For a regular disk file that fits the signed size range, the constructor
uses the same Windows file information query as the CRT and reads the
attributes directly. Other outcomes still use the CRT classifier and its
error details. The existing descriptor handles sharing, reading and closing.
[Windows file information API](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getfileinformationbyhandle)

A Far-view Release trace captured five autosaves with one World check and two
checks for each of the 24 Chunks saved. The checks still run at both Chunk
call sites.
Session checks took 4.68–6.05 ms per save. The former CRT classification
accounted for 0.61–0.79 ms of that time. A fixed local-file benchmark reopened
the same authored lock for each sample. Median classification time fell
from 10.40 to 6.97 µs and median open, classify and close time fell from
55.68 to 53.41 µs. The native controls also tested a changed token, missing
lock, partial reads, and descriptor-close failure.

### Windows native path preparation

Windows File operations use the stored UTF-16 directly for nonempty,
well-formed paths within the existing conversion budget. They still resolve
extended paths through the same native helper. Malformed inputs and strings
outside the fast path use the existing conversion and error handling.

A Windows Release comparison alternated the round-trip conversion and direct
UTF-16 across 24 pairs of each one-Chunk fixture. Each process saved a new
Chunk and then rewrote it. The controls decoded the written metadata and Chunk
data, then reloaded the World.

| Fixture | First save, path preparation | Rewrite, path preparation |
| --- | ---: | ---: |
| Empty Chunk | 17.10 to 8.40 Âµs | 19.45 to 9.85 Âµs |
| Item and Chest | 16.90 to 8.05 Âµs | 19.30 to 9.25 Âµs |

The table reports median time summed over the 11 or 12 path preparations in a
single save. Paired median path preparation time fell by 49â€“52%. The paired
median change in total save time ranged from a 2.1% decrease to a 0.4% increase.

## Metadata output

The World completes its actual first-Player selection and Info record before
entering the source transport. The transport borrows that record, constructs a
fresh root containing `Data`, and writes through the actual `level.dat_new`
FileOutputStream. It does not sample LastPlayed again or retain unknown children
from a previous root. The source path and legacy Store writer remain separate.

The compressed child streams NBT primitives through default raw deflate with a
512-byte output buffer, the installed JDK17 gzip header, CRC and trailer. Native
tree validation and allocation limits remain explicit safety policies. Compound
order follows the supplied native tree; Java HashMap iteration, zlib byte
identity and every intermediate JDK/NBT caller frame are not qualified.

After successful source close, the handler tests/deletes old, renames current
to old, tests/deletes current, renames new to current, then tests/deletes new.
Each reached Boolean remains observable and ignored as in the original.
Successful return does not imply that a rename succeeded.

The serialization failure branch runs its actual enclosing close at `as.a:30`;
a failed close replaces the write exception. Normal close at22 has no second
finally close. Native safety/provider failures do not invent Java catch/finally
execution. A reached source Exception still stops at the unfinished
`Exception.printStackTrace` call in `fm.a:147`, retaining its lower typed cause.

Native retirement frees the remaining compressed, FOS and File occurrences
without source finish, close or rotation. Terminal admission checks the owned
graph rather than requiring a successful save. Failed metadata-child
construction, partial output and consumed-close retry receipts can therefore
reach checked cleanup.
Independent retained File/FOS occurrences survive the handler's releases.

Windows and sanitized Linux each pass 23 metadata profiles with 1,294 checks,
plus the codec's 141 checks and sixteen existing regressions. Seven prepared
transport scenarios match unchanged original calls on each host. Original
ordinary and read-only JDI observations, direct JDK payload output and authored
native/original fault controls retain distinct scopes. The
[test record](../testing.md#source-metadata-output) and
[comparison recipe](../../tests/reference/world/source_metadata_output/comparison-README.md)
describe the exact boundaries. These metadata-only controls do not establish
a loaded World save/reload.

## Source chunk loader

`mc_world_store_source_loader` implements `mx.a(xa)` and returns a retained
[`mc_world_source_chunk_loader`](../../include/mc/world/storage/source_chunk_loader.h).
For an ordinary dimension, its `ld.a` field holds the handler's exact world
File. A Nether provider reaches a new `File(world, "DIM-1")` and `mkdirs`
before the loader stores that File. The ignored source `mkdirs` boolean stays
ignored. `ld(File)` performs no region open or chunk read. The current Nether
chunk-provider dependency occurs later than this completed loader construction.

The World keeps this loader in its existing source-construction owner and
retains a separate occurrence of the same Store. The loader holds its own
Store, File and shared region-namespace occurrences. A failed factory can
return a native candidate containing the reached File prefix; the World records
that candidate for checked retirement. No second Store or legacy root path is
created. [SavedData](saved-data.md) uses the same handler through its separate
File factory and lifetime.

On a read, `ld` calls the shared source region namespace with its stored File
and the requested chunk coordinates. A source null record becomes a loader
miss. A returned record enters the existing incremental DataInput/NBT parser.
The completed document moves directly into the canonical GAME stored-chunk
decoder and Store stage. The existing Entity and TileEntity import bodies then
run over that same document and Chunk. `lm.i`/`vi` normalization follows both
imports and uses the shared map initialized from the bound Registry. There is
no serialization round trip or replacement chunk owner.

The loader keeps a counted document occurrence through its retained call
prefix, independently of the Store's adopted occurrence. Its full typed error
records region, compression, NBT, Registry and Store causes. Enclosing callers
borrow that error while the loader remains live. Native cleanup can consume
earlier children before a later cleanup failure; remaining slots and the
original failure stay available for inspection and retry. Strict loader
retirement rejects extra loader holds before consuming its children.

## Region descriptors and incremental input

The handler classes cold-bind one
[`mc_world_source_regions`](../../include/mc/world/storage/source_regions.h)
namespace using the same File namespace. Client Worlds and dimensions share
that `rj` cache. `mc_world_source_regions_flush` runs its shared `rj.a()`
close/clear body; the SaveFormat `hi.c()` caller is still an explicit dependency.
Its File keys select
`region/r.<x >> 5>.<z >> 5>.mcr`; `qj` receives local coordinates masked with 31.
Cached `qj` owners retain real read/write RandomAccessFile descriptors and
their header tables. The legacy `mc_world_regions` whole-file cache remains a
separate transport with its existing contract.

Opening a region reads its location and timestamp tables in two 4 KiB reads
on the ordinary path. Creating an empty header writes those same two sectors
in two calls. A short read retries for the remaining bytes. If it fails, only
complete entries count toward the constructor's read progress. Record bodies
still come from the live descriptor.

Selector 1 constructs GZIP input over the compressed byte array returned by
`qj`; selector 2 constructs the default wrapped inflater. Both feed the same
incremental parser. `ld` does not close its DataInputStream or request an EOF
read after parsing. Native retirement therefore neither credits a source close
nor drains the stream or forces an unread gzip trailer check. A later explicit
read can still detect a corrupt trailer. This preserves the distinction between
a constructor IOException caught inside `qj` and a later parse/read failure
that must stop loading rather than generate a replacement chunk.

The selected Windows JDK 17 RandomAccessFile provider permits read/write sharing
and denies delete sharing. The native Windows handle uses those same flags,
so a rename while the descriptor is open fails. Unix permits renaming the open
file; the cached descriptor continues to read that file until close. POSIX
opens use `O_CLOEXEC`, declared through the source's POSIX.1-2008 feature profile.
The [region reference](../reference/region.md#current-client-source-transport)
describes the cache, limits and read behavior in more detail.

## Limits and remaining source calls

Source Stores keep the legacy whole-file transport guards. Native chunk
reservations, cache registration, leases, generated owners, GAME stages and
checked retirement use the canonical Store algorithms through explicit source
admission. The default Store bound remains 512 retained or reserved chunks.
Fixed-array shape checks and the existing NBT/header allocation budgets remain
native policies; they do not reproduce every malformed Java array outcome or
Java heap-allocation failure.

Missing `Level` or `Blocks` data reaches an unfinished source `println` call;
coordinate mismatch reaches the relocation diagnostic. These return typed
failures rather than successful misses. The source Chunk-save entry uses
the actual loader, fresh semantic records and concrete region output through
close and late Info growth accounting. The [save contract](saving.md) and
[region output contract](region-output.md) describe their order and native
safety limits. Remaining live subtype writers, named-data writes and reached
exception/printing methods retain explicit dependencies. Cache flush and
native retirement do not establish ordinary Save-and-quit or crash durability.

## Focused qualification

The 2026-10-29 Windows MSVC Debug run passed five tests with no skips:
`storage.source_handler_constructor`, `world.source_construction`,
`world.saved_data_source_ordinary`, `world.saved_data_source_close` and
`storage.source_regions`. A later Windows `world.source_construction` rerun
passed the added retained read-cause checks. These use `/W4 /WX /fp:strict`.

Linux WSL runtime builds with GCC 13.3 and Clang 18.1.3 each passed those five
tests plus `storage.source_handler_reads_ordinary` and
`storage.source_handler_reads_close`: 14 test executions, no failures or skips.
Both used Debug C17, strict warnings as errors, `-fno-fast-math`,
`-ffp-contract=off`, ASan, UBSan and leak detection. Builds used the retained
pinned zlib source with downloads disabled. The GCC test build first exposed a
shadowed typedef name in the World fixture; renaming its parameter preserved
every assertion before the successful rerun.

The World test covers eight constructor scenarios and 278 checks, including
READY existing Worlds, old metadata, retained HC/metadata failures, a malformed
region read, File/String identity and checked cleanup. Region controls exercise
both compression selectors, a corrupt unread gzip trailer, real descriptor
reads after an in-place payload change, platform-specific rename behavior,
flush and new-header creation. These authored runs do not execute an original
game or qualify complete terrain preparation, Display, source save/reload or
gameplay.

Earlier constructor and metadata/session cohorts passed twenty selected tests
per compiler and a 27-case scope, respectively, on Windows, Clang and GCC.
Their ordinary and close-fault read controls pass 257 and 283 checks. The earlier
corrected Windows fixture failure and affected rerun remain part of that record. Legacy storage and
live-original compatibility results also retain their separate scopes.
