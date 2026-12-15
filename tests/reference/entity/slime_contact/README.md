# Original Slime contact observations

This packet records 32 direct calls to the unmodified Beta 1.7.3 client method
`uw.b(gs)V`, in each of two fresh JDK 17 processes. One VM uses `-Xint`; the
other uses the default compiler. Selected states agree exactly. These are
prepared CPU component observations. They do not qualify ticks, rendering,
ordinary movement, or sustained gameplay.

The helper constructs the original application, statistics writer, local World,
canonical provider and Chunks, concrete local Player, and Slime. It publishes
both entities through the original World. Authored preparation clears Chunk
planes, sets positions and primitive fields, resets original Random objects,
and installs an authored World observer. It invokes the actual contact method
without replacing game classes, overriding game methods, or patching the JAR.
It records complete Random seeds and Gaussian caches, selected Player fields,
entity positions, motion and bounds, statistics, sounds, and actual exception
class/method frames. It records raw binary32/binary64 words.

`source-pins.json` binds the supplied archive, 13 original classes and 535 Code
attributes. `uw.b(gs)V` has 75 Code bytes and SHA-256
`0aad27809f45c90d3a753fd47dc1394436944f5e539c82bbcc3aa1a8d70af365`.
The capture checks class origins and class-resource hashes in both VMs, input
and helper contents before and after, bounded process completion, and guards
against network access, native loading, subprocesses and writes outside each
private work directory. No GUI or tick loop runs.

The source order is signed watcher size at bytecode 1, size greater than one,
Living visibility at 12, Entity float distance at 20, strict comparison with
`0.6D * size`, Player damage at 37, and accepted-only Slime sound at 71. The
distance first narrows each coordinate difference to float. The two Slime
`Random.nextFloat()` calls at 55 and 62 precede the final sound invocation.

| Profiles | Prepared case | Original result |
| --- | --- | --- |
| 0–1, 24–26 | Signed sizes 0, 1, -128 and narrowed 256, 257; null Player and Slime World | Returns before either dependency is used |
| 2–3, 28 | Visible near sizes 2, 4, 16 | Player health 20 becomes 18, 16, 4 |
| 4–7 | Float distance boundary and just inside | `1.2`, `1.19999999`, and size 4 at `2.4` refuse; next float below `1.2f` accepts |
| 8–10 | Distant or solid wall between nearby entities | No damage, statistic or own Random change |
| 11–12 | Hurt resistance 20, previous damage 2 | Size 2 refuses; size 4 accepts damage difference 2 |
| 13–16 | Dead, remote, peaceful and hard Player Worlds | Dead/remote refuse; peaceful/hard both take 2 from size 2 |
| 17 | Null Slime Random | Player damage and hurt sound precede `uw.b` NPE |
| 18 | Observer throws on attack sound | Damage and both own Random draws survive the callback failure |
| 19–22 | Null Slime World, Player, Player World, Player Random | Actual exception frames and mutation prefixes are retained |
| 23 | Two contacts without ticking | First damages; second refuses; both increment damage statistic 2021 |
| 27 | Coincident positions | Damage accepts; original shared Math Random handles knockback direction |
| 29 | Player hurt observer clears Slime World | Damage and own Random draws survive; final sound receiver throws NPE |
| 30 | Observer throws on Player hurt sound | Damage survives; Slime Random remains untouched |

Seed 73 produces attack pitch word `3f867e3a`, volume `3f800000`, and final
48-bit seed `7885e1d5b37e`. A refused Player call can still reset its idle field
and increment damage statistic 2021. No Slime contact cooldown is written.

Capture into a new ignored directory:

```powershell
python tests/reference/entity/slime_contact/capture_reference.py `
  --client-jar C:/Users/admin/minecraft/b1.7.3.jar `
  --library-root "$env:APPDATA/.minecraft/libraries" `
  --output .local/slime-contact-capture
```

Raw attempts and process receipts remain private. The finite packet and compact
provenance retain successful observations, stream hashes, exact producer hashes
and the stated limits. No original class files or game assets are included.

`compare.py --self-test` checks the recorded packet without Java and exercises
36 rejection controls. The native transport compares all common entity,
Player, Random, sound and damage-statistic values before and after each call.
The current original packet retains 4,368 scalar values including transport;
the native projection compares 3,540 selected state values exactly.
It checks return versus interruption and six source exception caller sites.
Two authored observer failures use native IO statuses; their completed states
and interruption sites are compared without equating those statuses to Java
exceptions. Original-only Math Random state, World counts, signed size, and
unsent/dirty statistic maps remain in the packet outside that projection.

```powershell
python tests/reference/entity/slime_contact/compare.py `
  --executable <native-action-test> --work-dir <build-directory>/slime-contact
```

The comparison creates a fresh child of the supplied work directory. It retains
bounded native stdout/stderr and a comparison receipt, and verifies all executed
comparison inputs before and after. `--output` accepts a new repository `.local`
child; `--temporary-output` chooses one automatically.
