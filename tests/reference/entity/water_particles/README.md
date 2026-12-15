# Water particle ticks

`ticks.txt` contains 15 rows from two independent Java 17 processes using the
unchanged Beta 1.7.3 client JAR. Its SHA-256 is
`af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c`.
Each row records the case index, dead flag, age, lifetime, and the raw double
bits of position and velocity. The probe assigns identical position and
velocity inputs after each original constructor. It installs an authored
Chunk at negative coordinates and uses no-clip movement to isolate the tick
bodies. The expired grounded row still exercises the conditional draw and
horizontal damping. Its death outcome is already fixed by expiry.

Compile and run the probe in a scratch directory with the supplied client JAR
and LWJGL 2.9.0 on the classpath. Use the host classpath separator in place of
`:` on Windows. The numeric rows follow the game's achievement and recipe
counts.

```sh
javac -cp "$client_jar:$lwjgl_jar" -d . "$probe"
java -cp ".:$client_jar:$lwjgl_jar" WaterParticleObservation
```

`client.water_particles` compares all 15 rows without Java or game assets.
The native test separately checks constructor Random advances, a null World
failure prefix, and an authored pool with collision enabled. The Player's
first water tick publishes 13 Bubbles and 13 Splashes through RenderGlobal.
The test draws both sprite types into the CPU tessellator and runs their
ordinary queued ticks through retirement. This covers the CPU paths. The
generated-terrain route, original pixels, audio playback and FPS still need
measurement.
