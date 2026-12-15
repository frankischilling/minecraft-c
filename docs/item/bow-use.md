# Shooting a Bow

In Beta 1.7.3, a right-click with a Bow fires immediately if the Player has an
Arrow. The Bow searches all 36 main inventory slots in order. It consumes the
first Arrow it finds, even when another stack is selected. The Bow keeps its
count and damage value.

The firing sound uses one draw from the shared Item Random. After the sound
returns, a local World constructs an Arrow with the Player as its shooter.
The Arrow uses its own Random for three Gaussian spread values. The World
then tries to add it to its Chunk and Entity list. If the Arrow starts outside
a loaded Chunk, the Player still spends the ammunition and hears the sound.
[Original Bow and inventory observations](../../tests/reference/item/bow_use/README.md)

The comparison retains two inventory quirks from the game. An Arrow stack
with count zero reaches minus one before the slot clears. A count of
`Integer.MIN_VALUE` wraps to `Integer.MAX_VALUE` and stays in its slot.
Arrows in armor slots do not count as ammunition. [Original profiles](../../tests/reference/item/bow_use/profiles.tsv)

The single-player controller compares the returned Bow stack and its count
with the stack it passed to the Item. Both still match after a shot, so the
controller returns false even though the World may now contain a new Arrow.
[Controller checks](../../tests/item/use/bow/controller_cases.inc)

Four runs of the original client methods covered 27 profiles and 28 calls per
run. The native comparison matched 23 returns and five exception prefixes.
Forty altered records were rejected. Each Arrow draws its own spread, so the
comparison checks the shared Item Random and publication separately from
the velocity of an individual Arrow. [Original and native comparisons](../../tests/reference/item/bow_use/README.md)

## Graphical save check

Two Windows single-player scenes used the normal right mouse button with a
Bow aimed at the sky. In the first scene, two Arrows became one, the firing
sound returned, and the World and Chunk each contained the same new Arrow.
Its shooter was the live Player. In the second scene the Player had no
ammunition. The click produced zero Arrows and zero firing sounds.

Both scenes returned through the World and HUD drawing code, paused, and
used Save and Quit. An independent NBT reader found the complete paused
Arrow record in the first save and zero Arrows in the second. The saved Bow
had count 1 and damage 0 in both. Arrow NBT stores the Player-pickup flag.
Shooter identity was checked while the Player and Arrow were live. Thirty-nine
altered fixture records were rejected in each Python mode. [Graphical fixture](../../tests/tools/client/test_bow_shot.py)
