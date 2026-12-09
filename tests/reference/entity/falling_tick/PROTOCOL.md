# Falling Sand tick operands

`profiles.tsv` contains 23 LF-terminated rows with ten signed integer columns:

```text
case carried_block age layout motion no_clip grounded remote fault steps
```

Every profile constructs a fresh genuine client World and four canonical Chunks
at X/Z 0..1. Chunk planes are authored before the observed call; no World method
is replaced. The central Chunk starts as Air, metadata and block light zero,
direct sky fifteen, and a consistent heightmap. Layouts add:

| Layout | Input |
| --- | --- |
| 0 | Air |
| 1 | The carried Block at (8,8,8) |
| 2 | Gravel13 at (8,8,8) |
| 3 | Stone1 floor at Y7 |
| 4 | That floor and Torch50 at (8,8,8) |

The actor is actual `new ju(world,8.5,8.5,8.5,id)`. Motion0 is
`(.25,0,-.125)`, motion1 is `(0,-.25,0)`, and motion2 is zero. Input flags map
to inherited `bq` and `aX`; remote maps to `fd.B`. Explicit no-clip controls are
separate from normal collision cases, including ordinary first-age and
later-age matching Sand removal.

Fault0 runs normally. Fault1 throws from the actual WorldAccess cell callback
at (8,8,8), after recording its event. Fault2 throws from the actual Item
publication callback after genuine World/Chunk insertion. Fault3 supplies a
null actor World. The two callback failures are declared source receivers,
transported natively by independent WorldAccess receipts.

Preparation clears generated schedules and pending light requests, then seeds
actual actor Random38, World Random2468 and shared Math Random0. No tick, mover,
placement predicate, setter, Item constructor or publication call is replaced.
Each new Item's private Random clock entropy is captured separately and remains
unpaired. Global Entity numeric IDs are excluded.

Original rows contain case/step, returned/Throwable, ordinary stack frames,
before/after state and unpaired Item Random states. Native rows replace stack
frames with the actual interrupted JU receipt PC. Normal native receipts have
been cleared and use zero; their PC is not a source-return claim. Paired state
includes all actual primitive SN/JU/HL fields except Entity ID, complete bounds,
World role, Stack fields, real membership, three complete paired Random states,
selected cells, five whole-plane FNV1a64 hashes, ordered scheduled records and
ordered WorldAccess events.

Cells are ordered X7..9, Z7..9, Y6..9, each `[x,y,z,id,meta]`. Scheduled records
are `[x,y,z,id,due]`. Events are:

```text
["cell",x,y,z,age,dead,target_id]
["range",minx,miny,minz,maxx,maxy,maxz,age,dead,target_id]
["add",item_index,world_member,chunk_occurrences,age,dead,target_id]
["sound",name,x_hex64,y_hex64,z_hex64,volume_hex32,pitch_hex32]
```

`target_id` is the actual (8,8,8) Block at callback time. The death flag
distinguishes landing failure, which follows `K()`, from timeout publication
failure, which precedes `K()`.

Native CLI: `EXE RESOURCES GAME_DIRECTORY PROFILES_TSV`. It emits
`FALLING_TICK_NATIVE {json}` rows on stdout and checks tick, receipt, Entity,
Chunk and World retirement. The authored nullable World operand is restored
only for terminal constructor-binding cleanup, after the failed prefix was
captured and its actual retained children retired.
