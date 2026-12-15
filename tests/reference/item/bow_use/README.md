# Original Bow use observations

Each of four fresh JDK 17 VMs ran 28 prepared calls to the original client
methods `qz.a(iz,fd,gs)` and `ix.c(int)`. In each VM, 23 calls returned and
five threw an exception. The ordinary and debugger-observed runs each used
both default and interpreted execution.

The helper constructs the real application, statistics writer, local World,
canonical Chunk provider, concrete local Player and its inventory. The Player is
published through the original World. The Bow and ammunition are original
ItemStacks. Authored preparation sets their fields, pose, World remote flag and
seeds for the original Item, Player, World and Math Random objects. Arrow
constructor entropy receives no seed replacement or substituted draw results.

The capture pins the supplied client archive, four SDK archives, tools, helper
sources and generated classes before and after execution. Each target checks
original class origins and resource hashes. Guards reject application network
access, native loading, subprocesses and writes outside its private directory.
The debugger uses the JDK's local JDWP transport and only reads fields, arguments,
returns, bytecode, exception locations and stack frames. It never invokes game
methods or writes game fields. No tick loop or GUI runs.

`source-pins.json` binds 16 original classes and 613 Code attributes. Both passive
VMs observe 21 executing game methods, including the Bow, inventory search and
consume, Arrow constructor/heading and World sound/publication methods.

| Method | Code bytes | SHA-256 |
| --- | ---: | --- |
| `qz.a(Liz;Lfd;Lgs;)Liz;` | 61 | `b5f0cce3cc64e96529ad871b79942735bc00837a62313bfce04d1695c5457d83` |
| `ix.c(I)Z` | 40 | `2f7acc49e348aad3712453298e38536611051c3486d7d106c84ddee99e0f1d22` |
| `ix.f(I)I` | 43 | `6648ec8609f7d39b93d1469a420f4d0609091967ed21ead8db5938f725eb6d6c` |

The Bow first consumes Arrow item ID 262 from the inventory at bytecode 10.
Inventory search scans the main array in ascending index order and matches only
the item ID. Selected slot, count, damage and armor slots play no part in
the search. It decrements the first matching stack with Java integer wrap,
clears its slot when the new count is at most zero, and returns true. A zero
stack therefore accepts a shot. A count of `Integer.MIN_VALUE` wraps to `Integer.MAX_VALUE`.
No match returns false before the Bow uses the World or Item Random.

Accepted use consumes one shared Item Random float, then calls World sound at
35 with `random.bow`, volume 1, and float pitch `1 / (draw * .4f + .8f)`.
It reads the World remote flag at 39 after the sound returns. Remote use still
consumes ammunition and plays sound. Local use constructs an Arrow at 52 and
calls World insertion at 55 and discards its Boolean result.
The Bow returns the exact supplied stack, including null, and does not change
its count, damage or animation. The direct Bow method has no statistic call.

The genuine Player dispatches `gs.w()` to `.12f`. The source pose preparation
`SN.c(x,65.5,z,yaw,pitch)` adds its `1.62f` offset, so observed Player Y is
`67.12000000476837`. Arrow construction uses the Player's actual pose, the
original float sine table, offsets `.16f`/`.1f`, speed `1.5f`, and spread `1f`.
Each local Arrow heading makes three calls to its own `Random.nextGaussian()`.
Both passive runs contain 39 actual calls, 78 in total. Admission checks their
LCG/cache transitions and computes reached velocity/angle stores from the actual
observed heading arguments and Gaussian return words. It also checks the
constructor receiver, final stream and Entity allocation counter delta.

The packet retains actual Arrow entropy, Gaussian-derived motion/angles and
absolute IDs from every VM. These remain unpaired across independent runs.
All four runs agree exactly on the declared deterministic projection. That
projection includes inventory contents and retained stack identities, Item,
Player and World Random state, sound words, deterministic Arrow geometry and
fields, and actual World/Chunk insertion state. Five exception classes and QZ
caller locations match for a null World at 35, a null Player at 1, a null
inventory at 10, a sound observer failure at 35 and a publication observer failure at 55.
Normal native diagnostic PCs remain unpaired.

To repeat the original capture, give each run a new private output directory.

```powershell
python tests/reference/item/bow_use/capture_reference.py `
  --client-jar C:/Users/admin/minecraft/b1.7.3.jar `
  --library-root "$env:APPDATA/.minecraft/libraries" `
  --output .local/bow-original-capture
python tests/reference/item/bow_use/export_reference.py --capture .local/bow-original-capture
```

The raw streams and full debugger journals remain private. The finite packet
retains selected original state and compact passive method receipts, and records
raw output hashes. No original classes or game assets are included.

`compare.py --self-test` checks admission and 40 rejection controls without Java.
Both normal Python and `python -O` exercise the same guards. The native comparison
authors statistic resources and a fresh Game directory below the supplied build
work directory, then runs the native fixture. It hashes the inputs before and after execution and writes
standard output, standard error and the comparison report in that directory.

```powershell
python tests/reference/item/bow_use/compare.py `
  --executable <native-bow-test> --work-dir <build-directory>/bow-use
```

The profile and observation shapes are in [PROTOCOL.md](PROTOCOL.md).
