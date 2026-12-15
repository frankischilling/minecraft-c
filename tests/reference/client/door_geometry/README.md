# Door World geometry

The oracle is the unchanged Beta 1.7.3 client archive with SHA-256
`af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c`.
`source-pins.json` records the class bytes and method Code attributes for CV,
LE, UU, EW and NW. `provenance.json` pins the authored helper, profiles and
retained original results. It also records the actual observation JDK and
dependency hashes. Those runtime paths describe capture provenance, not a
dependency of the public native replay.

`DoorObservation.java` calls genuine original methods on actual saved-World,
ChunkCache, Block, RenderBlocks and Tessellator objects. It permits private
World writes, denies native library loading, network, subprocesses and other
writes, and confirms five deliberate denial controls after source calls finish.
It begins one ordinary NW batch and reads the constructor's own 2,097,152-word
backing without drawing or replacing it. All previous and inactive words,
buffer identities/positions and emission-array contents are checked each call.
Two fresh ordinary interpreter VMs returned identical full stdout.

The 40 profiles cover both registered Doors and every packed metadata value
through the actual CV.b dispatcher (32), then eight direct CV.p calls with
incoming mirror state, icon override, positive emission, inset/outset bounds and
seven different center/neighbor light values. The native replay compares all
six final bounds, every primitive CV/NW field and all 11,520 emitted words.
Each call emits 24 source vertices, expanded by the real NW quad path into 36
vertices. The dispatcher cases also exercise the actual LE bound update and
inherited UU texture virtual call.

The source has no modern upper-half hinge schema. LE.e maps a closed packed
metadata value to `(metadata-1)&3`, an open value to `metadata&3`; LE.d uses
thickness `0.1875f`. LE.a(II) returns a signed texture, and CV.p stores its
mirror flag only for negative side textures, then clears it after each returned
side. It samples each neighbor even when an inset bound later selects the
center brightness. Emission is read separately for each face. CV.p emits all
six faces and does not enter the standard AO/color-tint path.

To repeat the original observation, run `capture_reference.py --jar <archive>
--java <JDK17.0.17-java> --javac <matching-javac> --output <new-directory>`.
`client.door_geometry` runs the retained native comparison without Java or GL.
This finite CPU comparison does not claim a per-query invocation trace, Java
exception coverage, full terrain frame, gameplay or performance qualification.
The separate SDK placement scene covers actual returned terrain/HUD, placement,
Wooden Door activation and decoded ordinary save data.
