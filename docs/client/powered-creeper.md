# Charged Creeper rendering

The Creeper renderer now draws the charged shell with `/armor/power.png` and
the expanded `IL(2)` model. Its ordinary second pass reads the current age,
adds the partial tick, and scrolls both texture coordinates by the rounded
float product with `0.01`. The shell uses additive `ONE, ONE` blending,
half-intensity RGB and disabled lighting. The following predicate call resets
the texture matrix, restores modelview selection and lighting, and disables
blending. Hurt and flashing overlays retain the separate false Creeper
predicate.

These operations follow the unchanged client archive with SHA-256
`af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c`.
The relevant body is `m.a(Lgb;IF)Z`, 139 bytes. The age conversion/addition is
at 16/18, texture lookup at 24, texture matrix selection/reset at 30/33,
coordinate products at 40/47, translation at 55 and secondary-model store
through `gv.a(Lko;)V` at 63. The returning shell path ends at 104. The next
predicate resets the matrix at 113/116 and returns false at 138.

## Display support

The OpenGL 3.3 backend retains an independent texture matrix and stack.
Immediate transforms and recorded display-list transforms use the selected
matrix. Compiled vertices retain their original coordinates, so replay reads
the current texture matrix. The vertex shader transforms the two-dimensional
texture coordinates with their original zero R and unit Q. Fragment sampling
performs the projective Q divide. The identity path keeps the original UV
values and avoids the transform and divide.

Texture uniforms upload when the matrix changes or when native reentry makes
cached state uncertain. Ordinary repeated terrain and model draws reuse the
uploaded identity. Modelview and projection selection, stacks and cached
uploads remain independent.

## Verification

The optional [original observer](../../tests/reference/client/powered_creeper/README.md)
calls the real protected pass twelve times in each of two fresh JVMs. Both
runs return the same exact matrices, predicate results, secondary-model
identity relation, blend factors and lighting states. The original caller
uses a genuine Creeper with a null World, the real canonical renderer and
actual texture-pack/engine objects. Its raw App allocation supplies only the
declared Settings and Engine operands. It performs no original model draw.

The asset-independent native device test runs complete ordinary manager draws
with an uncharged Creeper, two charged ages and another uncharged draw. It
checks the expanded model, first compilation and reuse, actual shell batches,
the GPU texture uniform at draw time, unchanged Random streams and final
texture identity. Authored image readback checks a visible shell and scrolling,
then compares the two uncharged images. The Display setup regression also
executes a recorded transform with the texture stack selected and checks that
the other stacks retain their values.

On Windows MSVC Release, the charged Creeper test passes 335 checks across
four returned draws and an injected native floating-point failure. Readback
changes 8,675 pixels when the shell appears and 8,427 between its two scroll
positions. The two uncharged images match exactly. The failure stops before
the secondary model returns and preserves the reached texture matrix, model,
lighting and blend state through checked retirement. The Display setup test
passes 179 checks. Both tests complete in 2.05 seconds together. The separate
original observer passes all 24 direct calls across its two fresh JVMs, with
matching input, helper, native-library and asset hashes before and after.

These finite controls cover the charged rendering path. Original whole-model
draws, paired original pixels, naturally acquired charged Creepers, sustained
play and gameplay performance still need qualification.
