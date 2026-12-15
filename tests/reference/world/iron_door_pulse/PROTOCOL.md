# Iron Door pulse transport

`profiles.tsv` contains exactly `0` followed by LF: one literal circuit profile.
Its eight operations are `press`, `repeat`, `drain0`, `time19`, `drain19`,
`time20`, `drain20`, `drain20_again`, in that order, on the same World.

The native CLI is `EXE RESOURCES GAME_DIRECTORY PROFILES_TSV pulse`. The fresh
Game directory already exists. Machine lines have prefix `IRON_DOOR_PULSE_NATIVE `
and exactly these JSON keys:

`{step,operation,returned,result,exception,pc,before,after}`

Step is a zero-based integer. `returned` is an actual Boolean; `result` is the
source Boolean or null for the two void clock calls. All eight qualified calls
return normally with exception `NONE`. Normal diagnostic PCs are nonnegative
integers and remain unpaired. This corpus declares no interrupted call prefix.

Both state objects have exactly these keys:

| Key | Value |
| --- | --- |
| `time` | Actual signed 64-bit World clock value |
| `loaded` | Actual Boolean from the original scheduler region (2,56,0)..(18,72,16) |
| `cells` | Five `[x,y,z,id,metadata]` rows: support floor (8,63,8), lower Door (8,64,8), upper Door (8,65,8), Planks (9,64,8), Button (10,64,8) |
| `scheduled` | Actual ordered `[x,y,z,block_id,deadline]` rows; excludes the incidental absolute `qy` allocation counter |
| `membership` | Actual membership-set count; original fixture also checks that it contains every ordered entry |
| `world_random`, `player_random`, `item_random` | `[seed_hex16,have_cached_gaussian,cached_double_bits_hex16]` |
| `editing`, `remote` | Actual World Boolean flags |
| `selected_empty` | Actual selected inventory slot is null |
| `events` | Cumulative actual observer callback arrays |

Random seeds are World 2468, Player 38 and shared Item 37. The separate Math
stream is set to 0 during preparation. The clock begins at 0. All nine canonical
Chunks at X/Z -1..1 are acquired from the real World before the center floor is
authored. HU places the Iron Door genuinely; the Planks and supported Button are
prepared afterward. Preparation callbacks are cleared before step 0.

Every event ends in the three metadata values read at that callback:
`button_meta,lower_door_meta,upper_door_meta`. Arrays are:

* `['cell',x,y,z,...tail]`
* `['range',min_x,min_y,min_z,max_x,max_y,max_z,...tail]`
* `['sound',name,x_double_hex16,y_double_hex16,z_double_hex16,volume_float_hex8,pitch_float_hex8,...tail]`
* `['level',player_role,effect,x,y,z,data,...tail]`

`player_role` is `same`, `null` or `other` against the retained genuine Player.
The actual Door power path supplies `null`. IEEE words are lowercase hexadecimal
strings; integers and Booleans stay distinct JSON types. Before/after snapshots
compare exactly, including callback order and every sound word. Adjacent rows must
preserve complete state continuity.

The finite packet retains four original raw row sets, two passive journals, two
live Code-pin inventories and the selected native projection. Admission checks
closed schemas, types, source hashes, normal nested returns, true original loaded
presence, actual empty-hand controller arguments, one twenty-tick schedule, no
repeat extension, one release entry only within the due drain, force=false drain
arguments, and both actual effect1003 calls with null Player. It compares the
selected projection from all four original VMs without replacing any field.

`source-pins.json` contains only five new original owners and binds the shared
Door class inventory by SHA-256. `provenance.json` binds executed original helper
sources separately from processing sources, as well as generated inputs, finite
data, capture receipt and private raw output hashes. Existing Door evidence stays
immutable. Changing a producer requires a new four-VM capture; processing changes
require re-exporting that immutable capture.
