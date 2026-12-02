# Original Iron Door scheduled Button pulse

This corpus captures eight calls in one uninterrupted prepared local World.
Four fresh JDK 17 target VMs ran the sequence: ordinary and passive-JDI roles,
each with interpreted and default execution. Every selected state field and
callback word agrees across all four runs. All calls return normally.

The fixture constructs the genuine application, statistics writer, World,
canonical Chunk provider, concrete local Player and inventory through the
unchanged supplied client. It loads the nine canonical Chunks at X/Z -1..1 by
calling the real World provider. After authoring the center Chunk's floor, it
places the Iron Door through actual HU placement. Preparation adds a Planks wall
and supported Stone Button, empties the selected slot, clears preparation
callbacks/schedules, sets the clock to zero and seeds the real Random objects.

The circuit is Iron Door 71 at (8,64,8)/(8,65,8), Planks 5 at (9,64,8), and Stone
Button 77 at (10,64,8), orientation 1. The floor at Y 63 is Stone. The Button is
supported by the Planks on its negative X side. The Door receives indirect power
through that actual supporting cube. The real single-player controller's
inherited `ob.a(gs,fd,iz,IIII)` receives the genuine Player, World, null Stack,
Button coordinates and face 5.

| Step | Original call | Result | Button metadata | Door lower/upper | Scheduled deadline |
| --- | --- | --- | ---: | --- | --- |
| 0 | Controller press | true | 9 | 5 / 13 | 20 |
| 1 | Controller repeat | true | 9 | 5 / 13 | 20 |
| 2 | World drain, force=false, time 0 | true | 9 | 5 / 13 | 20 |
| 3 | World clock delegate to 19 | void | 9 | 5 / 13 | 20 |
| 4 | World drain, force=false, time 19 | true | 9 | 5 / 13 | 20 |
| 5 | World clock delegate to 20 | void | 9 | 5 / 13 | 20 |
| 6 | World drain, force=false, time 20 | false | 1 | 1 / 9 | empty |
| 7 | World drain again at 20 | false | 1 | 1 / 9 | empty |

The Button creates one genuine `qy` entry. Repeat activation adds no callback or
deadline extension. Every state reads the original loaded-region predicate for
(2,56,0)..(18,72,16); the real scheduler reaches and accepts that same presence
gate. At the deadline, the ordinary drain removes the scheduled entry and invokes
the Button release body. The helper never calls the release body directly and
never uses a forced drain.

Press callbacks occur in this order: Button point, Button range, click sound,
upper Door point, lower Door point, Door range, effect 1003. Release callbacks are
Button point, upper Door point, lower Door point, Door range, effect 1003, click
sound, Button range. Both Door effects carry a null Player. Click volume is the
original `.3f`; pitch is `.6f` for press and `.5f` for release. The packet retains
all sound coordinates and float words, plus partial Button/Door metadata at each
callback. Item, Player and World Random state remains unchanged throughout.

The existing immutable [Door class inventory](../../item/door_placement/source-pins.json)
is shared. This folder adds only five original class inventories (`oi`, `ob`,
`os`, `qy`, `ei`), containing 90 Code attributes. Both passive runs pin 31
executing methods, including controller activation, Button press/release and
strong power, Door neighbor/power handling, World indirect power, scheduling,
ordinary drain, loaded presence and clock delegation.

| Method | Code bytes | SHA-256 |
| --- | ---: | --- |
| `ob.a(Lgs;Lfd;Liz;IIII)Z` | 60 | `6cfdb94ab5e62ac68c529fd0c52cb52842020522d3609a74125a08004a8b662c` |
| `oi.a(Lfd;IIILgs;)Z` | 224 | `2d48cd31fd57168affdecb7919209480ac3fc87395a1f2fc838275ab3f8be03c` |
| `oi.a(Lfd;IIILjava/util/Random;)V` | 207 | `b5985ceb48b55baad2f2ec54231eac7e0ade6c8364a7392d32282b3c907221fe` |

The supplied archive SHA-256 is
`af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c`.
Each target verifies class origins and resource hashes. The capture binds archive,
SDK archives, JDK tools, executed sources and generated classes before and after
execution. Guards reject application networking, native loading, subprocesses and
writes outside each private work directory. JDI only reads source methods,
arguments, returns, fields and Code; it never writes fields or invokes game
methods. Raw output and complete passive journals remain private.

Clock progression is an authored input through the original World/Info delegate.
This component observation qualifies the ordinary schedule/presence/drain path.
It does not qualify a complete game tick loop, GUI input, rendered pixels, audio
playback, arbitrary circuits, unloaded-region behavior or exception paths.

```powershell
python tests/reference/world/iron_door_pulse/capture_reference.py `
  --client-jar C:/Users/admin/minecraft/b1.7.3.jar `
  --library-root "$env:APPDATA/.minecraft/libraries" `
  --output .local/iron-door-pulse-capture
python tests/reference/world/iron_door_pulse/export_reference.py `
  --capture .local/iron-door-pulse-capture
python tests/reference/world/iron_door_pulse/compare.py --self-test
python -O tests/reference/world/iron_door_pulse/compare.py --self-test
python tests/reference/world/iron_door_pulse/compare.py `
  --executable <native-pulse-test> --work-dir <build-directory>/iron-door-pulse
```

Admission and its 39 rejection controls run without the original archive. The
native comparison creates resources and a fresh Game directory under the supplied
work directory, hashes every input before and after execution, and preserves its
output and JSON report. All published hash-bound text is physically LF. No
original game classes or assets are included. [PROTOCOL.md](PROTOCOL.md) defines
the paired fields and source receipt checks.
