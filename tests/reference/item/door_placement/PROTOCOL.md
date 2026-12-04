# Door observation transport

All profile fields are signed decimal Java integers separated by a single space.
The files have no header. Rows are ordered by case, then zero-based step. Raw
float yaw values use signed integer representations of IEEE 754 binary32 bits.

## Placement profiles

The 12 columns in `profiles.tsv` are:

`case entry kind face yaw_bits clicked_y layout count remote editing fault steps`

| Field | Meaning |
| --- | --- |
| `entry` | 0 direct HU; 1 actual IZ ItemStack wrapper |
| `kind` | 0 Wooden item 324/block 64; 1 Iron item 330/block 71 |
| `face` | Original face number; only 1 reaches placement |
| `clicked_y` | Clicked cell Y; lower placement Y is one greater |
| `count` | Initial retained Stack count, including zero and `Integer.MIN_VALUE` |
| `remote`, `editing` | Initial `World.B` and `World.o` Boolean flags |
| `fault` | 0 none; 1 null World; 2 null Player; 3 null HU argument Stack; 4 lower point observer throws; 5 upper point observer throws |
| `steps` | One or two calls on the same prepared state |

All calls use X=Z=8 in one actual Chunk at (0,0). The floor is Stone at the
clicked Y; other cells are Air except for these authored layouts:

| `layout` | Preparation |
| --- | --- |
| 0 | Floor and two clear target cells |
| 1 | Remove center support |
| 2 / 3 | Stone in lower / upper target cell |
| 4 / 5 | Tall Grass 31 in lower / upper target cell |
| 6 | Stone at both right-side heights |
| 7 / 8 / 9 | Same-material Door pair on left / right / both sides |
| 10 | Opposite-material Door pair on left |
| 11 | Same-material orphan upper half on left |

For direction `d`, `(dx,dz)` is `(0,1),(-1,0),(0,-1),(1,0)`. Left is the
negative offset and right is the positive offset. Side Door pairs have metadata
0/8. Authored side profiles use yaw 0. Heightmap and skylight preparation match
the actual Stone columns. The fixture clears pending light and scheduled-tick
lists before observation. World, Player and shared Item Random seeds are 2468,
38 and 37; the separate Math stream is seeded 0. Stack animation and damage are 0.

## Activation profiles

The 12 columns in `activation/profiles.tsv` are:

`case entry kind lower_meta target_offset halves remote null_world null_player fault steps upper_count`

`entry` is 0 for actual LE right activation and 1 for actual LE left-click
delegation. `kind` has the placement meaning. The lower cell is (8,64,8), and the
target Y is 64 plus `target_offset`. `halves` is 0 for paired, 1 for lower only,
and 2 for upper only. `upper_count` is normally 1 and is 10 in the two recursive
descent controls. Normal lower metadata is 1, with 8 added for upper cells; one
profile starts at lower metadata 5. `fault` is 0 for none, 3 for an upper point
observer exception, 4 for lower point observer exception, and 5 for level-effect
observer exception. The other flags and `steps` are literal Boolean/count inputs.

Each activation fixture first succeeds through actual HU placement. Preparation
then authors the missing-half, metadata or repeated-upper variant, restores the
retained Stack count to 1, clears observed callback/light history and installs
the activation observer. This occurs before the observed LE call. Random seeds
and genuine owners are shared with the placement fixture.

## Native rows

The native program accepts `EXE RESOURCES GAME_DIRECTORY PROFILES_TSV`, with a
final `activation` argument for activation mode. The Game directory is fresh and
already exists. Native output may include unrelated diagnostic lines. Machine
rows use prefix `DOOR_NATIVE ` or `DOOR_ACT_NATIVE ` followed by strict JSON:

`{case,step,returned,result,exception,pc,before,after}`

`returned` is a Boolean. A returned placement/right activation has a Boolean
`result`; a left click or exception has null. `exception` is `NONE` or an original
slash-separated class name. `pc` is the actual selected HU/IZ/LE entry's interrupted
caller location; its normal-return value is typed but unpaired. Native typed
causes remain available to native controls independently of this projection.

Both state objects have exactly these keys:

| Key | Shape |
| --- | --- |
| `cells` | `[x,y,z,id,metadata]` arrays in X, Z, Y order |
| `planes` | `blocks`, `metadata`, `skylight`, `block_light`, `heightmap`: 16 lowercase hex FNV-1a-64 digits over each complete byte plane |
| `editing`, `remote` | Actual Boolean flags |
| `stack` | `{id,count,animation,damage}` of the retained genuine Stack |
| `inventory_same`, `slot_same` | Player inventory identity and main slot 0 identity against retained owners |
| `world_random`, `player_random`, `item_random` | `[seed_hex16,have_cached_gaussian,cached_double_bits_hex16]` |
| `statistics` | `{used_wood,used_iron}` from the actual writer |
| `events` | Cumulative actual observer callbacks in order |

Placement cells cover X/Z 7..9 and Y `clicked_y`..`clicked_y+2`: 27 cells.
Activation uses Y 63..65 for those columns, extending the center column through
Y 76: 38 cells. Out-of-height cells report Air/metadata 0 as the source reads do.
Packed byte planes use index `(x<<11)|(z<<7)|y`, low nibble for even indexes;
heightmap uses `(z<<4)|x`.

Point events are `['cell',x,y,z,lower_id,lower_meta,upper_id,upper_meta,editing,count]`.
Range events are
`['range',min_x,min_y,min_z,max_x,max_y,max_z,lower_id,lower_meta,upper_id,upper_meta,editing,count]`.
Their trailing fields are read at callback time. Activation always uses the base
cells Y 64/65 for these trailing snapshots. Level events are
`['level',player_role,effect,x,y,z,data]`, where role is `same`, `null` or `other`
relative to the retained genuine Player. The source Door effect is 1003/data 0.

## Original evidence and admission

Each packet retains four raw JSON row sets, two passive call journals and two
live Code-pin inventories. Raw rows include the profile, global call index,
actual exception text/Java stack and six additional original-only state fields:
`plane_sha256`, `statistics_raw`, `light_queue`, `world_entities`, `world_players`
and `chunk_modified`. Exception text is runtime-specific; the selected projection
uses the actual exception class and JDI caller PC. All four original selected
projections must agree exactly. No entropy or mutation is normalized into an
expected result.

`provenance.json` binds executed producer sources, processing sources, support
sources, receipt, finite data and private output hashes. Both independent packets
bind the same parent `source-pins.json`; their raw VM receipts remain separate.
Processing changes require re-exporting the existing immutable capture. Changing
an executed producer requires a new four-VM capture. Physical LF bytes are used
for every published hash-bound input.
