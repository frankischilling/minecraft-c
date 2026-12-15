# Original charged Creeper passes

`PoweredCreeperObservation` calls the unchanged original
`m.a(Lgb;IF)Z` body for four passes with an uncharged Creeper and two charged
ages. It uses actual GB, canonical M/IL, IK, JI and default Settings objects.
The Creeper's World is null. A raw App allocation supplies the declared
Settings field and static App reference needed by the actual texture-pack
constructor. No game method, resource decoder or graphics function is
overridden.

The observer generates no model geometry. It records each predicate result,
texture matrix, matrix selection, lighting, blend factors and secondary-model
identity relation. The driver checks all twelve rows independently in
interpreted and ordinary JDK 17 processes, verifies selected loaded original
class bytes against the supplied archive and checks its own inputs before and
after. Authored PNG resources precede the archive on the resource classpath.

Supply the verified Beta 1.7.3 client, launcher LWJGL 2.9.0 library and the
native archive for the current platform. The output directory must be new.

```text
python tests/reference/client/powered_creeper/capture_reference.py \
  --client-jar b1.7.3.jar \
  --lwjgl /path/to/lwjgl-2.9.0.jar \
  --natives-archive /path/to/lwjgl-platform-2.9.0-natives-windows.jar \
  --java /path/to/jdk-17/bin/java \
  --javac /path/to/jdk-17/bin/javac \
  --output .local/powered-creeper-original-UNIQUE
```

The native device test separately exercises complete manager/model draws and
visible animation. This observer establishes direct original pass behavior.
Original/native pixels and whole-renderer execution are outside its scope.
