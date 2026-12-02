# Wooden and iron Doors

A Door placed on the top face of a block occupies the two cells above it.
The lower cell needs solid support, and both cells must pass Beta’s placement
test. The Player’s yaw, the neighboring blocks and the positions of nearby
Doors determine the orientation. The upper half receives the lower half’s
metadata plus eight.

Placement writes the lower half first and the upper half second, with
neighbor notifications suppressed during those two writes. It then enables
notifications, notifies each half in order and consumes one item. An
exception during either write leaves the earlier changes in the World.
A successful ordinary placement records the use statistic. Placing a Door
does not play a placement sound. [Item reference](../../tests/reference/item/door_placement)

The placement comparison exercises 59 calls across 58 profiles. It includes
both materials, obstructed cells, neighboring Doors and extreme stack counts.
The native calls match 52 returns and seven exceptions, including failures
after partial writes. Each call compares the observed cells,
callback sequence, stack, statistics, Random state and whole-Chunk plane
fingerprints. [Original and native placement cases](../../tests/reference/item/door_placement/README.md)

## Opening, support and power

Either mouse button can operate a wooden Door. Selecting its upper half
finds the matching block below. The interaction writes the toggled state
to a matching upper half first, writes the lower half and dispatches world
effect 1003 with the actual Player. An orphan upper half consumes the interaction. A manual
interaction with iron returns immediately.

Beta chooses the open or close sound with a separate random draw each time
it plays effect 1003. It then draws the pitch from the World Random and
centers the sound on the block. Ten original/native cases cover the two
sound selections, exact coordinate and pitch values and interrupted calls.
[Sound comparison](../../tests/reference/client/door_sound)

A lower half loses its Door when its support or matching upper half is
removed. In a local World it can drop the corresponding Door item. An
orphaned upper half disappears without a second item. Indirect power tests
the lower position first, then the upper position if needed. The retained
World-tick mutation path still stops when it reaches the indirect-power
query. The ordinary single-player Button release uses a separate tick path.
An adjacent Stone Button opened both iron Door halves through a Planks wall.
At World tick 20 the Button released and the Door closed. Both halves survived
save and reload. [Button pulse comparison](../client/iron-door-pulse.md)

The activation comparison covers 25 calls across 23 profiles, including
repeated clicks, missing halves, ten consecutive upper halves, nullable
Players and interrupted metadata writes or effects. The 21 returned calls
and four interrupted calls match the original client.
[Activation comparison](../../tests/reference/item/door_placement/activation)

## Single-player save and reload

Three scenes on Windows and Linux used the ordinary controller, hotbar and save menu.
The wooden Door went from metadata 1/9 to 5/13 and back to 1/9. Selecting
the saved World again restored the closed Door and the empty hotbar slot.
A fresh click opened it. Independent decoding found 1/9 in the first save
and 5/13 in the second, and the reloaded Player matched the first saved
Player. Placing iron consumed one item and saved block 71 in both cells.
Stone in the upper cell prevented a wooden Door from appearing and left
the item and its use statistic unchanged.
[Gameplay and save checks](../../tests/tools/client/test_door_placement.py)

On Linux the Release client ran with Mesa software OpenGL on a private Xvfb
display. The test requires `xvfb-run`, `xauth` and `bwrap`. The launcher
mounts the temporary profile at the account's home directory so the client
uses the same save path it would use on a desktop. Each run retains the
native executable, screenshots and save files. Enable
`MC_ENABLE_CLIENT_DOOR_PLACEMENT_TESTS` with the display tests and imported
resources to run `client.door_placement`.

## World geometry

The slab is 3/16 of a block thick. Door rendering draws six faces and mirrors
the side texture when the original signed texture index is negative. Forty
profiles compare both materials, all sixteen metadata values and separate
lighting, texture override and mirroring cases. Native and original geometry
agree on 11,520 submitted vertex words. [Geometry comparison](../../tests/reference/client/door_geometry)
