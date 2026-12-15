# Fire block rendering

Beta 1.7.3 uses render type 3 for a placed Fire block. The
[renderer](../../../../src/client/render/blocks/fire.c) implements
cv.f(Luu;III)Z and appends to the section compiler's open Tessellator batch.
It calls the Block's side texture and brightness methods, then applies the
existing texture override to compute UVs in the terrain atlas.

- A solid Block below Fire supports eight quads. A combustible Block below
  also supports them, even when it is unsuitable as a solid support.
- Without support, each combustible side adds a double-sided quad. A
  combustible Block above adds two quads at the top. Block coordinates choose
  the atlas row, horizontal UV direction and overhead orientation.
- Fire with no matching support or attachment returns true with an empty
  batch. The existing animated terrain tiles supply the textures.

## Original geometry and native tests

[The Java observer](FireGeometryObservation.java) uses an actual in-memory
World, ChunkCache, Fire Block and Tessellator from the pinned client archive.
It calls the unchanged renderer on 14 prepared cases. The cases cover no
support, solid and combustible support, all four side directions, both
overhead orientations, texture overrides, and combined attachments. Two
Java runs returned identical [packed rows](geometry.txt). These are CPU
geometry observations taken before drawing the batch.

The native section test checks all eight words of each of the 348 vertices.
A separate check compiles the supported Fire through the actual section
update and compares the active position, UV and color words of its 48
submitted vertices. The asset-independent test uses its existing display
fixture.

Run the comparison from a build configured with
**MC_ENABLE_CLIENT_DISPLAY_TESTS** enabled.

```sh
cmake --build build --target mc_test_chunk_compile
ctest --test-dir build -R '^client[.]chunk_compile$' --output-on-failure
```

To reproduce the original rows, use JDK 17 and the locally supplied Beta
1.7.3 client and LWJGL 2.9.0 dependencies listed in the
[controller capture](../controller_tick/capture_reference.py). The client
JAR SHA-256 is
af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c.
Pass the JAR as the observer's first argument and include the same JAR,
the compiled observer and the declared library JARs on the classpath.

```powershell
javac -encoding UTF-8 -cp $referenceClasspath -d $observerDirectory tests/reference/client/fire_world/FireGeometryObservation.java
java -Xint -Xverify:all '-Djava.security.manager=allow' -cp "$observerDirectory;$referenceClasspath" FireGeometryObservation $clientJar |
  Select-String '^FIRE_GEOMETRY ' | ForEach-Object { $_.Line }
```

## Saved World

A fresh Windows save placed Fire at (3, 64, 4) on Netherrack before the
client opened it. Both Release executables used the same observer,
dependencies, imported textures and Far-view scene at 854×480. The old
dispatch stopped during setup at section compile pc 464 and the missing
RenderBlocks Fire child. The new dispatch completed 848 ordinary frames
and 200 World ticks in the timed interval and shut down cleanly. Reading
the saved region after shutdown confirmed that the Fire and Netherrack
were still present.
