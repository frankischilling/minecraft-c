# Door auxiliary sound

`capture_reference.py` invokes the unchanged client JAR's
`n.a(gs,IIIII)V` effect 1003 and `fd.a(DDD,String,FF)V` on prepared real
RenderGlobal and World receivers. Their constructors are bypassed. The World
contains an ordinary WorldAccess proxy that records the emitted sound arguments;
no renderer, sound manager, audio backend or full World tick is exercised.

Ten profiles cover both Math.random branches, independent seeded World Random
pitch draws, integer coordinate extrema, ignored event data, a NULL initial
World, a NULL World Random and a NULL World access List. The declared Math and
World Random states are prepared before each unchanged body runs. Every row
records the selected name, raw coordinate/volume/pitch bits, and both final LCG
states. The observer verifies original class and method hashes and rejects
network and native-library activity. `finite.json` contains the exact JAR rows.

The door sound is chosen by `Math.random() < 0.5`, independently of the door's
open bit. Its position uses integer-to-double conversion followed by `+0.5`.
Pitch consumes one fresh `N.k.r.nextFloat()` and evaluates `draw*0.1f+0.9f` in
that order. The earlier local World Random capture is not the pitch receiver.

`run_native.py` compares the same ten rows from
`mc_test_render_global_access`. The native fixture uses a normal GAME World,
the shared Math Random profile, a real RenderGlobal WorldAccess identity and
ordinary World sound forwarding to a recording listener. It checks exact
retained exception sites, including the World List failure after both draws,
and that a captured failed callback blocks bridge retirement.

Capture the reference with JDK 17, the original client JAR and its declared
libraries:

```text
python tests/reference/client/door_sound/capture_reference.py --client-jar <JAR> --library-root <LIBRARIES> --output <NEW_OUTPUT>
python tests/reference/client/door_sound/run_native.py --executable <mc_test_render_global_access> --work-dir <OUTPUT>
```
