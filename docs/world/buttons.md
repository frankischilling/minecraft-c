# Buttons

Beta 1.7.3 names the stone button `Button` in its English language file.
Its block ID is 77 and its original class is `oi`. The client implements wall
placement, pressing, release and removal. The
[original collector](../../tests/reference/world/button/README.md) exercises
unchanged Button and World classes with a genuine World and cached Chunks.

## Support and removal

The base support predicate tests west, east, north and south and returns at
the first solid support. It has no floor-support branch. The neighbor body
first runs that general predicate through the private survival method.
Without any support it reads metadata, invokes inherited dropping and then
uses the notifying air setter. The original remote flag suppresses the
inherited drop body while the Button's support check still runs.

With at least one support, the neighbor body freshly reads metadata and keeps
its low three bits. All four directional support queries execute in order.
Only a missing support matching orientations one through four detaches the
Button. Other orientations survive when any wall supports the general
predicate. A detached Button reads metadata again before dropping and removal.

Removal freshly reads metadata. A pressed Button notifies its own position
before the attached support position. Orientations one through four select
their wall. The other orientations select the cell below. Each notification
reads the live receiver's block ID after earlier synchronous work has returned.
The inherited removal body then returns.

Retained mutation callers use the existing support, scalar, Item publication,
removal and recursive notification owners. A failed child keeps its actual
diagnostic producer until checked caller retirement. Current and deepest hook
sites are a finite error projection. They impose no gameplay recursion limit.

## Press and release

Placement preserves the power bit and selects a supported clicked wall.
Otherwise it takes the first supported wall in west/east/north/south order.
With no supported wall, the original placement method still writes orientation
one. The separate placement predicates determine whether ordinary Item use
admits that position and face.

Both mining-start and right-click reach the original press behavior. A pressed
Button returns before metadata writes, sound or scheduling. An unpressed
Button writes the low orientation bits plus eight, marks its cell's range,
plays `random.click` at volume 0.3 and pitch 0.6, notifies its own and attached
positions and requests a twenty-tick scheduled update. Repeated presses leave
the original deadline in place.

The scheduled body skips a remote World before reading metadata. An unpressed
Button returns after the metadata read. Otherwise it clears the power bit,
notifies its own and attached positions, plays the click at pitch 0.5 and then
marks the cell's range. The Random argument is unused, including a null
argument. A failed sound retains the already released metadata and earlier
notifications while the later range callback remains unreached.

The original constructor marks the Button in the random-tick table. World
random Block sampling therefore reaches this same release body. The client
keeps that registration and dispatcher behavior.

## Reference scope

The verified client JAR is recorded in [binary evidence](../reference/binaries.md).
The complete `oi.class` SHA-256 is
`72ef2ce5d99dd36f5326c7177ba8b01dba585d34a84a978add8908d4890e72c1`.
The collector records its complete method Code identities, pins the archive,
runtime libraries and helper inputs, checks loaded class origins and keeps
exact output from fresh interpreter and default VMs.

The collected 480 rows cover 192 placement combinations, 32 press/repeat/release
combinations and 256 neighbor combinations. The original output agrees across
both VM modes. In those finite calls, World Random state stays unchanged.
Actual scheduled drains remain pending at time nineteen and release at time
twenty. Initially pressed inputs schedule no new record and receive a separate
direct release tick.

The native `world.button` contract covers real loaded Chunk owners, all wall
masks and metadata values, inherited Item publication on support loss, scheduler
deadlines, release callback order and the prefix retained after a sound failure.
The 480-row comparison selects scalar state, queue/deadline state, callback
order and unchanged World Random. Native callbacks additionally validate sound
coordinates, name, volume and pitch. Complete original callback arguments stay
in the raw observation rows.

Windows MSVC Release passes 3,306 native Button checks. The 480 native
projections match both fresh original VM outputs exactly. Six changed
comparison inputs fail as required. The affected Rail and Minecart-detector
contracts also pass. Retained metadata notification and support-loss removal
use the normal World execution owners and complete checked retirement.

Run the native contracts from a configured build with the Button, Rail and
Minecart-detector test targets available.

```sh
ctest --test-dir build -R '^world\.(button|rails|minecart_detector)$' --output-on-failure
```

## Single-player circuit

In three consecutive Windows Release runs, a Player loaded with two Stone
Buttons placed one on a wall, powered adjacent redstone dust with a right
click, waited for release and repeated the pulse with a left click. Both
presses set the dust to 15 and both releases returned it to zero. Save and
Quit followed by World selection restored the wall-mounted Button, the
unpowered dust and the remaining inventory item. An independent reader
checked those cells and the saved Player inventory across the 441-Chunk save.

To run this local scene, enable `MC_ENABLE_CLIENT_BUTTON_TESTS` and
`MC_ENABLE_CLIENT_DISPLAY_TESTS`, set `MC_APPLICATION_STARTUP_IMPORTED_RESOURCES`
to the imported asset directory, build `mc_test_lever_placement` and run
`ctest --test-dir build-release -R "^client[.]button_circuit$" --output-on-failure`.
The scene uses synthetic mouse events and a private save. Natural acquisition,
physical input, original pixel and audio comparisons, longer circuits and
dedicated-server behavior still need coverage.
