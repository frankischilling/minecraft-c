# Bow observation protocol

Each of the 27 rows in `profiles.tsv` has 13 signed decimal fields in the following order.

`case entry remote mode slot1 count1 slot2 count2 damage1 selected null_input steps pose`

`entry` is 0 for `QZ.a`, 1 for direct `IX.c(262)`. `mode` is 0 normally,
1 for a throwing sound observer, 2 for a throwing publication observer,
3 for a null QZ World argument, 4 for a null QZ Player argument and 5 for
a null actual Player inventory. The retained inventory is still observed in
the null-inventory case. `remote` is the World flag before entry.

For `slot1`, a value of -1 omits the first Arrow stack and -2 places it in
armor slot 0. Other values are main-array indices. `slot2=-1` means no second stack. Both stacks are
genuine `IZ(gm.j,count,damage)` instances. The second has damage zero. They
remain held by the helper after removal so their decremented counts are read.
The genuine Bow `IZ(gm.i,1,19)` occupies main slot 0. `null_input=1` passes null
to QZ while retaining the original Bow in the inventory. Direct IX calls ignore
that column. The inventory starts clean and stack animation starts at zero.

Pose 0 invokes `Player.c(8.5,65.5,8.5,30f,10f)`. Pose 1 invokes
`Player.c(64.01,65.5,8.5,0f,0f)`. This method adds `Player.bf=1.62f` to Y.
Actual Player Y is `67.12000000476837`. The Player is published, which loads
its Chunk. At pose 1 the Arrow starts in an unloaded neighboring Chunk,
and the debugger observes insertion returning false.

The original Item Random seed is 37, Player seed 38, World seed 2468, and shared
Math seed 0 before each profile. Only profile 21 has two steps without reset.
Arrow default constructor entropy is never reset. Source bootstrap is outside
the observed call, with one healthy published Player and no initial Arrow.

| Cases | Input |
| --- | --- |
| 0 | No main ammunition |
| 1–2 | One Arrow, or count three |
| 3–4 | Remote World with count one or zero |
| 5 | Two stacks with slot 8 selected and the first match at slot 2 |
| 6 | Earlier zero-count stack and later count-three stack |
| 7–8 | Count -2 and `Integer.MIN_VALUE` |
| 9 | Armor ammunition only |
| 10–11 | Main slot 35 and Arrow damage 7 in separate profiles |
| 12–13 | Null supplied Bow stack, without/with ammunition |
| 14–17 | Null World without/with ammo, null Player, null inventory |
| 18–19 | Actual sound and publication observer exceptions |
| 20 | Constructed Arrow reaches unloaded Chunk insertion |
| 21 | Two uses with count two, no intervening tick/reset |
| 22–26 | Direct IX no-match, count one, zero first match, integer wrap, armor only |

An original `BOW ` JSON row contains schema `BOW_RAW_V1`, sequential `call`,
`case`, `step`, all input integers, actual `returned`, `result`, exception
class/message/method frames and `before`/`after` states. QZ results are
`{same_input:bool,value:stack|null}`. IX returns an actual Boolean. Interrupted
calls have null result. A stack is `{id,count,animation,damage}` with signed
32-bit values.

Original state includes the Entity counter, occupied main/armor arrays, selected
slot, dirty flag, retained Bow/ammunition stacks, actual inventory alias,
Item/World/Math Randoms, concrete Player snapshot, World counts/flag, sounds,
publication snapshots and the most recently observed Arrow. Occupied slot rows
are `{slot,value,bow,one,two}`. The three flags record stack identity.

Random state is `[seed16,haveGaussian,cachedGaussian16]`. All words are lower-case
raw IEEE hexadecimal, with 16 characters for binary64 and 8 for binary32. A sound is
`{name,position:[3 Dhex],volume:Fhex,pitch:Fhex}`. A publication is
`{arrow,world_contains,chunk_contains,chunk_flag,chunk_coordinate:[x,ySection,z],world_entities}`.
The observer reads it after actual Chunk and World list insertion.

Each native row uses this key set.

`{case,step,returned,result,exception,pc,before,after}`

The comparison uses the following state fields.

`{main,armor,selected,dirty,bow,ammo_one,ammo_two,inventory_same,item_random,world_random,player_random,world_entities,world_players,remote,sounds,publications}`

`player_random` projects the actual original Player snapshot's Random. Each
paired publication Arrow retains `{class,world,arrow,position,history,dimensions,bounds,dead,watcher}`.
`class` is `sl`, World role is `world-a`, and the own `arrow` fields are
`{a,b,c,d,e,f,g,h,i,j,k}`, with shooter role `c="shooter"`. `history` records
`aJ,aK,aL,bl,bm,bn` and `dimensions` records width, height and offset. Watcher
records preserve actual type, key, payload and dirty state, using the existing
Arrow-construction packet's shape.

Original-only counter/IDs, shared Math state, full Player snapshots, Arrow own
entropy and derived motion/angles remain retained outside this native
projection. Normal native `pc` is a typed diagnostic and stays unpaired.
Interrupted `pc` is paired with the actual QZ frame observed by JDI. Native
fixture checks outside the rows retain lifecycle and independent constructor
Gaussian coverage.

Native argv is `executable RESOURCES GAME_DIRECTORY PROFILES_TSV`, with a fresh
existing Game directory. Rows use prefix `BOW_NATIVE `. The Python comparison
authors the resources through the existing statistic test helper and retains
bounded process output and before/after input hashes.
