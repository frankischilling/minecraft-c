# Owned World block values

The private owned entry in [the collision reader](../../../src/world/runtime/collision/blocks.c)
shares the complete existing block ID/metadata body with the held entry. The
caller owns the exact evaluated World before later source arguments and passes
its defining Chunk code sites plus a fresh required acquisition result. The
reader checks that current ownership before source fields, pairs its own native
World call, and leaves that exact World on every entered return.

The query keeps the bounds, provider validation, one get, normal/Blank dispatch
and block or Nibble read in that order. Provider validation reads the four live
bindings used by the get. After acquisition, the reader loads World.w and
borrows the actual Store/state pair for the scalar read. The Store checks the
concrete Chunk before native Store admission and checks the lease limit. The
borrow ends at the last payload read before publishing the scalar.

Both the held and owned entry points share this reader. The material-movement
control disables a live Chunk and checks the concrete-owner error, reached
positions and caller output. It then restores the Chunk and reads the same
cell successfully.

Six alternating Windows Release pairs each read 524,288 ID or metadata values
per interval from a loaded Chunk with different values in both packed metadata
positions. All intervals matched the value digest, and both builds passed the
fixture's World and Store cleanup checks. The median across 42 timed intervals
per build fell from 103.38 to 66.76 ns per read. The
[mob-tick comparison](../../performance/mob-tick-diagnostics.md#scalar-block-reads)
measures the effect on whole entity ticks.

## Loader results and source order

At the one reached get, the owned route uses the same
[acquisition kernel](../world-acquisition-execution.md). Its required result
receives the actual selected outcome and both possible pending continuations
before the local full acquisition frame is projected into collision diagnostics.
A completed failed selection supplies the protected inline loader view. The
selected child's acquisition status can differ from its parent's status; the
reader does not infer ownership by matching those numbers or searching old errors.

The actual source cause remains primary. Native ownership errors have their own
first-error result. If get succeeds but native completion refuses, the reader
stops before Chunk payload reads or scalar assignment and retains the pending
result. A native continuation cannot resume source execution or repeat the get.
Only a completed successful NONE selection is cleared before later scalar work.
The reader never pops its caller's scope or repairs a source field.

The source domain preserves the positive-Z distinction: z=32000000 passes the
World guard, while z=32000001 does not. That permitted far coordinate is not
claimed as tested by an outside-domain case. Existing
[collision reference notes](../../reference/collision-boxes.md) retain the
original client/server method and virtual-body evidence. No original JVM ran
for these native controls.

## Executed native controls

The [fixture](../../../tests/world/runtime/world_access/test_collision_query_execution.c)
uses real SourceSaving World, Store, Registry, resources, region and loader
owners. All defining code and the existing external descendant graph stay live
through diagnostics and checked cleanup. Inputs are authored before bootstrap;
no provider result, Chunk field, source pointer or loader reservation is fabricated.

| Mode | Checks per host | Actual behavior |
| --- | ---: | --- |
| id-first | 62 | Cold ID 1, cached metadata 5, ID 3 and metadata 10, with alternating NULL error output |
| metadata-first | 62 | Cold metadata 10, then cached ID 1, metadata 5 and ID 3 |
| domain | 51 | Six true outside-domain inputs return 0 before provider/get; loader/cache stay unchanged |
| loader-error | 46 | One actual malformed-source scalar query selects its inline diagnostic before producer inspection; caller diagnostics are freed |
| loader-null-error | 45 | The same one-query selected outcome survives NULL public diagnostics |
| armed | 54 | Genuine dirty callback probes ID/metadata on the current ARMED node without consuming its rights |
| held | 55 | Actual callback self-removal and managed receipt handoff; current HELD probes preserve output and retained ownership |

The two ordinary modes start with a canonical complete empty stored graph. The
[recipe](../../../tests/tools/world/collision_query_inputs.py) authors only
Blocks(8,64,8)=1, Blocks(8,65,8)=3 and their packed Data byte 0xA5. The real normal
Chunk/Nibble supplies even metadata 5 and odd metadata 10. Loader reader, document,
record and PC remain identical across cache reads. The six domain inputs are
x=-32000001, x=32000000, z=-32000001, z=32000001, y=-1 and y=128.

Each malformed mode reaches the canonical complete selector2 region with a
non-Compound root exactly once. Actual INVALID_DATA storage cause and
CALLBACK_FAILED acquisition status remain distinct, with World 48/provider 6/load 6
and ld 18 diagnostics. The selected view is the real inline copy, distinct from
the producer diagnostic. Failed scope pop retains it; World free stays BUSY until
checked execution retirement. ARMED/HELD probes reject before source prefix work,
including NULL error output, without changing scalar sentinels, loader/cache,
current node or actual receiver/receipt rights.

The seven modes pass **375 checks per host**. The common 16-test selection also
reruns all earlier loader and Tile lookup modes, for **799 native checks** in
fourteen fresh processes plus normal/optimized Python controls. It passes Windows
in 121.83 seconds and Clang Debug ASan/UBSan Linux in 55.71 seconds. These are test
run durations. Additional disjoint regressions pass Windows 94/94 in 144.03 seconds and
Linux 92/92 in 97.43 seconds. The combined selections contain 110 unique Windows Passed
names and 108 on Linux, preserve every preceding name and contain no skipped or unrun
tests.

Each collision process retains exact stdout/stderr and typed capture JSON, unchanged
source/product/helper/six-table guards and all four authored files. Only the
actual eight-byte session.lock addition is allowed. Source-region flush closes
cached handles before independent strict byte readback, including Windows.
The common runner keeps its 240-second child and one MiB per stream bounds.
Normal and optimized Python each reject 798 corrupt transports, 280 retained-red
payload changes, seven literal mutations, four bundle changes, three real root
loss/replacements and 62 filename/idcounts corruptions, while preserving the
first failure. Each also passes 97 pure authored-byte/NBT recipe checks. These
Python checks do not count as native bootstrap or original execution.

Both native builds, exact clang-format 18.1.3 over 2,285 files and two actual GCC
syntax recipes pass. The production reader and fixture also passed strict
standalone MSVC, Clang 18 and GCC syntax checks before integration. The broader
runs use a disjoint selection so already-passed focused tests are not repeated
on the unchanged frozen source cohort.

```text
ctest --test-dir <build> -C Release --output-on-failure -R "^world\.collision_query_execution_(id-first|metadata-first|domain|loader-error|loader-null-error|armed|held)$"
```

For Linux Debug, omit the Windows configuration argument. Include
`tools.world_query_controls_(normal|optimized)` to rerun the pure controller checks.

## Remaining caller work

The Arrow parent still needs result storage, typed source classification and
checked unwind/resume propagation. A refused descendant close needs the actual
callee's exact scope token and operation-specific continuation; a pending loader
alone cannot authorize popping another current World. The reader does not close
that parent boundary. Classless source errors also need their typed producer
classification rather than a guessed exception name.

Blank, the permitted far positive-Z boundary, foreign World/joint Store,
structural native completion refusal and general import/generation/population/
captured-provider descendant ownership remain unqualified here. Existing box,
ray, material/fluid, base, damage and full World-tick joins remain unfinished.
These controls establish this finite native scalar boundary; whole Arrow flight,
unrestricted single-player, original audiovisual equality and sustained FPS
remain open.
