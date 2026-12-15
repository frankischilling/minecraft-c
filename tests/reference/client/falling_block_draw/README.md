# Original Falling Sand drawing observations

Four fresh JDK 17 target VMs each executed 24 prepared original calls: ordinary
and passive-JDI roles, each with interpreted and default execution. All four raw
row sets agree exactly. Each VM completed twelve real draws and retained twelve
actual Java exception prefixes. Every observed GL error was zero.

The source archive is the unchanged supplied Beta 1.7.3 client, SHA-256
`af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c`.
`source-pins.json` binds 26 original classes and 712 Code attributes. Each passive
run pins 29 executing game methods. The real GL11 wrapper calls and their order
are observed separately under the pinned LWJGL archive.

| Method | Code bytes | SHA-256 |
| --- | ---: | --- |
| `gn.a(Lju;DDDFF)V` | 84 | `ac2be01328bddeefe46fabf8d4eab77135f29a39085e1be6849c00a185a22811` |
| `gn.a(Lsn;DDDFF)V` | 18 | `6e566accab70ad0d0aa0c3823d0404ad8ea08cd9e2d7f211af69a40f6c65d4b4` |
| `cv.a(Luu;Lfd;III)V` | 433 | `744d65ea2175a879c90f90bce137e602eaad7df134cd5c13994a16339e772771` |
| `nw.a()V` | 415 | `6b22ea3c837c5afb9713209d9dea8c5bde822ffa4e6cef179f8c5e87be1b1218` |

The helper uses complete genuine constructors for KQ/Minecraft, settings,
texture packs, RenderEngine, World, canonical Chunks, local camera Player,
FallingSand, the RenderManager singleton and its registered GN renderer. The
texture engine performs original `/terrain.png` lookup/upload. A real hidden
32×32 LWJGL Pbuffer supplies the context. The observed device was NVIDIA GeForce
RTX 3060, OpenGL 4.6 compatibility, driver 581.42. No visible game window runs.

The helper authors finite Block/light/CV fields and declared failure operands.
Successful cases retain the constructor's genuine 2,097,152-word NW backing.
JDI reads the actual singleton at `nw.a` entry, then resumes it: original client
array setup, DrawArrays and the GN lighting/matrix suffix all execute normally.
No source method is replaced, no program counter is skipped and no game object
is allocated with RAW/Unsafe. The security guard rejects application networking,
subprocesses and writes outside the particular private work directory. Only the
pinned LWJGL DLL and required JDK native libraries are admitted. Source, archive,
SDK, JDK and generated helper hashes are checked before and after execution.

## Source behavior and failure prefixes

GN's bridge performs its actual JU cast at 2 and typed call at 14. The typed body
pushes the matrix, narrows each relative coordinate to float, translates at 11,
binds terrain at 17, reads the carried ID and Block table at 24/27, obtains the
actor's World, disables lighting, floors the actor coordinates and invokes CV at
71. Successful return enables lighting at 77 and pops the matrix at 80. It does
not preserve an initially disabled lighting state. Interrupted calls retain
their earlier matrix/lighting/texture effects.

CV begins its own NW batch, reads center brightness and then below, above, Z-,
Z+, X- and X+ brightness in that order. Its original FCMPG branch retains the
neighbor on either NaN comparison. Face shades are `.5f`, `1f`, `.8f`, `.8f`,
`.6f`, `.6f`; the six calls use actual side-only texture virtuals and retained
Block bounds at offset (-.5,-.5,-.5). Override, mirror, rotation and AO scratch
inputs remain observable. Each successful batch contains 24 source vertices,
expanded by the genuine NW quad conversion to 36 vertices and 288 words.

| Cases | Actual interruption, leaf through caller |
| --- | --- |
| 7, 14 | `UU.d13 → CV32`, null World, including positive emission in case 7 |
| 13 | `CV32`, null Block |
| 15 | `NW.a(I)16 → NW.b3 → CV22`, already-open batch |
| 16 | `NW.a(DDD)287 → NW.a(DDDDD)13 → CV.face-a764 → CV99`, short backing |
| 17 | `GN.bridge2`, genuine Item supplied to the bridge |
| 18 | `GN24`, null actor |
| 19 | `GN27`, carried ID 256 |
| 20 | `CV32 → GN71`, null captured Block-table element |
| 21 | `GN71`, null private CV |
| 22 | `UU.d13 → CV32 → GN71`, actor constructed with null World |
| 23 | `BW.a(String)11 → GN17`, null RenderEngine |

This CV method does not bypass its World brightness read when emission is
positive. Both complete World and actor Random seed/Gaussian-cache states remain
unchanged, and the actual WorldAccess registration records no callback during
the observed renderer calls. Constructor entropy and later Entity ticks are
outside this corpus.

## Profile and observation transport

`profiles.tsv` contains 24 rows with twenty signed decimal integer columns:

`case entry id null_world box override mirror ao g h i j k l light emission fault position render_position initial_lighting`

Entry 0 calls CV directly, 1 calls typed GN and 2 calls the actual bridge.
IDs are Sand 12 and Gravel 13. Boxes use genuine float setter arguments:
full cube; `[.125,.25,.375,.875,.75,.625]`; and
`[-.25,-.5,-.125,1.5,1.25,1.75]`. Position indices are
`(8.75,64.25,8.5)`, `(-.25,64.75,-.75)`, `(16.125,65.125,-.125)`;
CV receives their genuine original floor results. Relative render positions are
`(.125,-.5,1.75)`, `(16777217.25,-16777217.75,-0.0)` and `(-3.125,2.25,-4.5)`.

Light 0 is all zero. Light 1 uses block-light levels 2 at center and
3/5/7/9/11/13 below/above/Z-/Z+/X-/X+. Light 2 uses center 15 and
0/2/4/6/8/10 at those neighbors. Lights 3 and 4 use light 1 and replace the actual
WorldProvider brightness element at index 3 or 2 with raw float `7fc12345`.
Sky light and World subtraction are zero.

The 27 CV light scratch values are `(index+1)*.03125f`, the twelve color scratch
values are `(index+1)*.015625f`, and twelve scratch flags alternate false/true.
The first 512 actual backing words receive sentinel `5a6b7c8d`. The literal
preparation call `tess.b(0,0,0)` compiles to **NW.b(FFF), the real zero-normal
setter**; it sets the normals flag and packed normal without changing translation.
Translations remain their actual retained zero values. World and actor Random
seeds are 2468 and 38. GL preparation uses modelview identity, color
`(.125,.25,.5,.75)`, profile lighting, and the actual disabled texture state.

Faults are 1 null CV Block argument; 3 already drawing; 4 actual `int[4]`
backing; 10 null typed actor; 11 wrong bridge class; 12 carried ID 256;
13 null Block-table element; 15 null private CV; 16 null texture engine. Null
World is its separate column. All preparation and post-observation cleanup are
outside the observed call. Cleanup closes an unfinished batch through the real
empty NW draw and restores matrix depth before preparing the next profile.

Raw rows retain complete before/after CV and NW primitive fields, bounds,
observed words, backing extent, CV presence, Randoms, WorldAccess count and actual
GL matrix/depth/lighting/current color/texture/program. Passive journals retain
ordered game/GL entries and returns, exception locations/stacks and live Code.
The selected projection records actual pre-draw geometry on success and the
retained failure geometry otherwise.

## Native comparison and limits

The native producer emits all 24 NDJSON records. The reader compares 23 actual
before/after states, outcomes, all 3,456 successful draw words, exposed retained
UU/CV/NW/GN/BW failure milestones, GN return/caller sites and cleanup-prefix
preservation. The native fixture separately checks its own Random continuation.

Original case 16 is explicitly **unpaired**. Java replaces `g` with an actual
four-element array while retaining its old capacity field. The native
representation cannot independently express that short pointer. Its separately
labeled control executes real native code with extent `B=4` over the genuine
full backing, restores only that caller input afterward, and independently
produces subsequent retained attributes. The reader requires that label only at
16 and never claims that its outcome or partial words match the Java short array.

Original GL values are actual fixed-function driver observations. Native paired
GL values are its source-semantic matrix/color/lighting/texture tracker. Its
host-owned shader program is retained separately as `backend_shader`; original
program zero remains in the raw evidence. There is no cross-backend shader-state,
raster-pixel or driver fixed-function equality claim. Original pre-draw NW has
`w=true`; the native DrawArrays observer is after the real `w=false` store.
Only their emitted words are paired at that frontier; complete post-draw NW
state compares normally. Complete Random words and unexposed Java leaf frames
remain original-only. Native draw/terminal cleanup has its own fixture receipt.

## Reproduce

```powershell
python tests/reference/client/falling_block_draw/capture_reference.py `
  --client-jar C:/Users/admin/minecraft/b1.7.3.jar `
  --library-root "$env:APPDATA/.minecraft/libraries" `
  --output .local/falling-draw-original-capture
python tests/reference/client/falling_block_draw/export_reference.py `
  --capture .local/falling-draw-original-capture
python tests/reference/client/falling_block_draw/compare.py --self-test
python -O tests/reference/client/falling_block_draw/compare.py --self-test
python tests/reference/client/falling_block_draw/compare.py `
  --native-stdout <native.ndjson> --work-dir <build-directory>/falling-draw
```

Admission and 48 rejection controls need no Java archive or GL. Normal and
optimized Python exercise the same explicit guards. Published hash-bound text is
physically LF. The raw VM streams, full journals and runtime binaries remain in
the private capture; no original game classes or assets are published. This
component packet does not qualify a complete RenderGlobal frame, natural game
survival, saved-World drawing, water particles or unrestricted play.
