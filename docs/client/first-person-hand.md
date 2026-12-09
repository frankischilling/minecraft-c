# First-person hand drawing

The normal empty hand now draws through the actual Player renderer, Biped model,
ModelRenderer, NW and Display. A loaded dry World frame can return from
`px.a(FJ)V` at 1013. Its parent now executes timing and
[GuiIngame](gui-ingame.md), returning the focused loaded frame. The next unpaused
tick enters the [Mob spawn prefix](../entity/mob-construction.md). The reached
[Dirt held-block path](mining.md) now uses the real inventory-Block geometry.
The first-person draw also handles fire, inside-block and underwater overlays.
[GuiIngame shows the underwater air meter](gui-ingame.md#source-drawing).

## Source order

The [outer body](../../src/client/world/entity_renderer/first_person_hand.c)
implements `px.b(FI)V`. It resets the selected matrix, applies the anaglyph eye
translation, pushes a matrix and calls the same hurt and bob bodies used by
camera setup. It reads Settings again at each source predicate. Third-person
view (`kv.A`) skips both held drawing and overlays. Hide GUI (`kv.z`) skips
held drawing only. Sleeping skips both through the actual Player predicate.

The held draw occurs before the outer pop. Overlays occur after it, followed
by another hurt effect. The final bob occurs outside the pushed matrix.
Source exceptions retain the reached stack and matrix; native retirement
releases occurrences without inventing a pop or undoing GL effects.

The [held body](../../src/client/world/entity_renderer/held_item_draw.c)
implements the empty-slot, ordinary held-block and ordinary non-Map Item routes
of `ra.a(F)V`.
It interpolates equipped height
and Player pitch, enables standard lighting under the actual rotation, queries
World brightness and performs the swing transforms. The actual Engine chooses
the downloaded skin or its fallback texture. RenderManager resolves the real
Player Class and caches its inherited DS renderer. The same DS Biped receives
the source pose stores before its right arm draws.

The `ra.b(F)V` body disables alpha testing before checking burning,
suffocation and water, in that order. It re-enables alpha testing after the
selected draws return.

Burning binds `/terrain.png` and calls `ra.d(F)V`. The helper draws one quad
from each of the two fire tiles, with opposing offsets and yaw rotations.
The authored atlas gives each tile a different color. The test checks both
colors in the framebuffer, the second quad's packed coordinates and UV, and
the restored matrix and blend state. The loaded Lava test places the Player's
feet in the fixture. An ordinary World tick sets the burn counter, and the
World and HUD frames return with eight fire vertices.

When the Player is suffocating, the renderer checks the floored center
Block. If it is solid, the original draws it twice. Otherwise, the eight
corner checks keep the last solid Block they find. The draw uses that Block's
side 2 tile and issues the brightness query before setting the original
dark tint. The authored test covers the two center quads and the last
corner among two solid candidates.

When the camera is underwater, the renderer binds `/misc/water.png` and calls
`ra.c(F)V`. The helper uses the Player's interpolated brightness at half
alpha and draws a quad. The texture scrolls with the Player's current yaw
and pitch. The tests cover the cold and cached lookups, packed UV, texture
identity, matrix balance and the combined fire and water route.

Four calls to the unchanged Java `ra.b(.375F)` used a real in-memory World
and Player and an authored texture in the actual Engine cache. They covered
burning, a solid center, two solid corner candidates and burning underwater.
The native test compares the five packed position and UV words of the first
vertex in the final Tessellator batch in each case. The original calls also
returned with alpha testing enabled, blending disabled and the modelview
stack back at depth one. The pixel checks use authored native textures.

A Windows run of the normal generated-world loop held W for 15 seconds. The
Player entered water, and the loop returned 377 World draws and 283 World ticks
over the full route. The production shutdown path completed after the input
was released. This route checks sustained play and shutdown. The original
focus history and authored graphics comparisons run in separate fixtures.

A nonempty ordinary Block uses the genuine Stack, source transforms, atlas and
six-face CV inventory body. Unsupported Item and render families keep their
reached draw child.

## Held Item leaves and extrusion

The Item method table now identifies the actual declaring bodies for all 38
runtime kinds. Inherited GM icon/color/full3D/rotate calls retain their source
field or literal behavior. DQ/QD/LA/CS full3D and CS rotate are literal-true
bodies, independent of `GM.bi`. BI Wool preserves its inverse low-four-bit
metadata icon. Other specialized metadata icons and UY color remain named
dependencies; a registered kind does not imply every override is complete.

The non-Block child of `RA.a(LS,IZ)` performs its real push, fresh Stack ID,
RA App/Engine read, item-atlas lookup/bind, captured NW and actual LivingEntity
icon query before extrusion. The first-person route reuses the existing
production extrusion kernel also used for Skeleton's Bow. The same arithmetic
and NW begin/normal/vertex groups supply both the full draw and CPU controls.
Each icon emits 264 source vertices in 66 quads, converted to 396 packed
vertices across six batches. Source failures retain the entered child and
matrix prefix; cleanup does not invent the source pop.

The [direct original packet](../../tests/reference/client/held_item_geometry/README.md)
observes wooden/stone/iron/diamond/golden Sword icons 64 through 68 and Bow 21.
Genuine original App, RenderEngine, Font, Player, Stack, RA and NW constructors
run on a hidden Pbuffer. Ordinary and read-only-JDI execution return all six
calls and retain 36 actual flush buffers. All 19,008 raw words match the native
CPU entry exactly, with eight corruption tests passing.

The original Font has already used the singleton NW. Its 18 nonzero stale
coordinate/UV words are retained. The source overwrites active geometry, and
the observed inactive color/reserved words remain zero. Full-word equality
has that finite prior-state scope. It provides direct Sword evidence without
borrowing a complete-App claim from the older RAW-App Bow packet. It does not
qualify a full first-person frame or original pixels. The
[damaged-Item HUD bar](gui-ingame.md#damaged-item-overlay) now has a passing
selected CPU comparison with its own inactive-buffer scope and zero completed
native prefix draws. The frozen Windows SDK profiles separately pass three
before/after hand frames for held Dirt and the Iron Sword break. The Sword
changes from icon 66 with 66 faces/264 source vertices to an empty hand after
source Inventory clearing. These native scenarios do not establish original
whole-frame or pixel equality; the [qualification record](../testing.md#held-item-attacks-and-direct-extrusion)
retains exact counts and prior failures.

## Arm geometry and reuse

[Model drawing](../../src/client/render/model_draw.c) implements `ps.a(F)V`
with its lazy `ps.d(F)V` compilation and six `tz.a(NW,F)V` faces. Each face uses
the original reverse-subtraction, cross product and normalized pooled Vec3,
then submits four vertices through actual NW methods. NW converts each quad
to six vertices. The first compilation consumes 24 pooled vectors and stores
the source list identity and compiled flag. Later draws replay that same list.

The source translation and Z/Y/X rotation branches operate on the canonical
Display matrix. Compilation preserves the original position, UV and normal
word behavior, including untouched duplicate normal words. Failed native
compilation aborts only its own pending definition. It preserves completed
source stores, list allocations and pool cursor changes.

The Engine's `ji.a(String,String)I` query reads the actual downloaded-image Map.
Absent/unready images use the existing texture lookup. Published images can
register a new texture; refreshing an already allocated downloaded texture is
still a precise dependency at 63. This query does not start a download.

## Evidence and limits

The [original fixtures](../../tests/reference/client/first_person_hand/README.md)
pin the verified client archive and unchanged source methods. They cover 64
outer return/null-receiver outcomes, two arm compile/reuse states, all six face
payloads, all 16 persistent Biped flag combinations and four complete
empty-arm/dry-overlay states. The reference Worlds,
Players and rendering helpers are genuine original owners with declared
prepared inputs. They do not establish whole-frame or original pixel equality.

The native test uses real App startup, a constructed GAME World and Player,
authored resources, and separate processes for fresh lazy-list profiles. Its
arm image is an authored skin, not an original asset. Full Entity rendering,
ordinary World ticks and the remaining HUD composition still prevent a playable
client. See [testing](../testing.md) for the qualified hosts and results.

## Qualification

All 53 selected targets build on Windows MSVC Debug and Linux Clang18
ASan/UBSan. The selections pass 62 Windows tests in 79.72 seconds and 58 Linux
tests in 120.12 seconds, without failures, skips or sanitizer findings. All
2,341 C/helper/build inputs remain unchanged through builds and tests.
Each host passes 1,741 hand/arm checks and renders 146 authored-skin pixels.
Both have a maximum outer-matrix error of 1.7881393432617188e-7 against the
predeclared 2e-6 absolute tolerance. Other stated rows and geometry hashes match
exactly. Fresh original captures retain unchanged tools, archives, inputs and
helpers, and reproduce the public fixture bytes.

Enable `MC_ENABLE_CLIENT_DISPLAY_TESTS` to register the authored graphics test:

```sh
cmake --build build --target mc_test_first_person_hand
ctest --test-dir build -R '^client.first_person_hand$' --output-on-failure
```

Use `--config Debug` for the Windows multi-configuration build and `-C Debug`
for CTest. Linux requires a working GL3.3 display, including an Xvfb/Mesa setup
as described in [build setup](../building.md). No original assets are needed
for this authored test.
