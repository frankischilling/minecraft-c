# Original Door placement observations

Each of four fresh JDK 17 target VMs ran 59 prepared calls across 58 profiles to
the supplied, unchanged Beta 1.7.3 client. Two ran normally and two were observed
by a passive JDI process; both roles used interpreted and default execution.
In each VM, 52 calls returned and seven threw. The independent
[activation corpus](activation/README.md) uses the same canonical class pins.

The helper constructs the real application, statistics writer, local World,
canonical Chunk and concrete local Player. It publishes the Player through the
original World and retains the Player's actual inventory and Door ItemStack.
Fixture preparation authors block planes, pose, counters, flags and Random
seeds. Every predicate, setter, notification and callback reached during the
observed call executes original code. Nothing substitutes a successful game
dependency. An adjacent orphan upper half is removed by the real final neighbor
notification in two profiles.

The capture pins the client archive, four SDK archives, JDK tools, helper sources
and generated classes before and after execution. Each target verifies original
class origins and resource hashes. Guards reject application network access,
native loading, subprocesses and writes outside its private directory. JDI only
reads arguments, fields, returns, executing Code attributes and exception frames;
it never writes game fields or invokes game methods. No game tick or GUI runs.

The shared `source-pins.json` binds 19 original classes and 603 Code attributes.
Both passive placement runs observe 18 executing game methods. The archive
SHA-256 is `af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c`.

| Method | Code bytes | SHA-256 |
| --- | ---: | --- |
| `hu.a(Liz;Lgs;Lfd;IIII)Z` | 477 | `11eae14849878e4e6e9e7c80bb78924495e1ffe80ed12ba3c034baa6172f7aaf` |
| `iz.a(Lgs;Lfd;IIII)Z` | 40 | `3882fefba3a2359d4da00e1cb91bda09a75995ba0f650640f3157dd01a414cfd` |
| `le.a(Lfd;III)Z` | 53 | `a8d2ac4ba3b17d0c76647a967b8942a855d2a6ae6b5a075a271c9a410226e00f` |

Item 324 places Wooden Door block 64; item 330 places Iron Door block 71. Only
face 1 proceeds. The lower cell is one above the clicked cell. Placement refuses
a lower Y of at least 127, missing solid support, or an occupied lower or upper
cell that the original base predicate cannot replace. Tall Grass block 31
refuses in this client. The corpus includes both materials, all four cardinal
yaws, the float values around 45 degrees, all refused faces, supported and
blocked cells, height boundaries, adjacent Door/solid configurations and remote
Worlds.

The yaw calculation retains original float operations before widening for
`in.b`. Side solids and same-material Door IDs determine the legacy mirrored
orientation. Metadata uses rotated direction and bit 4, with 8 added for the
upper half. This format predates modern hinge metadata.

HU sets `World.o` true at bytecode 384, calls the lower setter at 401 and upper
setter at 424, clears `World.o` at 430, then notifies the lower and upper cells at
445 and 462. It ignores setter return values. Only afterward does it decrement
the supplied Stack at 472, with Java integer wrap. The same inventory slot still
contains that exact Stack when its count reaches zero or becomes negative. HU
does not inspect the initial count or emit a placement sound. The IZ wrapper
increments the appropriate used-item statistic only when HU returns true.

The seven exception prefixes cover a null World at HU 43, a null Player at HU 52,
a null argument Stack at HU 467 after both writes and notifications, lower and
upper observer failures at HU 401/424, and those observer failures through IZ at
its actual caller bytecode 14. Point observers record partial cell state,
`World.o` and retained count before throwing. Earlier side effects remain visible.

The selected native projection compares every declared cell, the FNV-1a words of
all five complete Chunk planes, editing/remote flags, retained Stack and inventory
aliases, complete Item/Player/World Random state, selected used-item statistics,
ordered callbacks, return values and actual exception/caller prefixes. Original
observations additionally retain SHA-256 plane digests, complete statistics maps,
the pending light-region list, World entity/player counts and Chunk dirty flag.
Those additional fields remain original-only. Normal native diagnostic PCs remain
unpaired. This component proof does not establish tick, controller, rendering,
audio or sustained gameplay behavior.

To repeat the original capture, supply the pinned archive and libraries and use
a new private output directory. Keep the raw streams and full debugger journals.

```powershell
python tests/reference/item/door_placement/capture_reference.py `
  --client-jar C:/Users/admin/minecraft/b1.7.3.jar `
  --library-root "$env:APPDATA/.minecraft/libraries" `
  --output .local/door-original-capture
python tests/reference/item/door_placement/export_reference.py `
  --capture .local/door-original-capture
```

The finite packet retains original rows, passive method receipts and raw output
hashes. It contains no original game classes or assets. Hash-bound text is
physically LF, including generated class names and profiles.

```powershell
python tests/reference/item/door_placement/compare.py --self-test
python -O tests/reference/item/door_placement/compare.py --self-test
python tests/reference/item/door_placement/compare.py `
  --executable <native-door-test> --work-dir <build-directory>/door-placement
```

Admission and its 35 rejection controls require no Java archive. The native
comparison creates statistic resources and a fresh Game directory under the
supplied work directory, hashes inputs before and after execution, and retains
native output and a JSON report. [PROTOCOL.md](PROTOCOL.md) defines the transport.
