# Creature target distance rounding

The unchanged client JAR pinned by `source-pins.json` is the authority. In
`II.f_()V`, instruction 76 invokes `target.f(actor)` before visibility85 and
virtual attack97. `SN.f(Lsn;)F` subtracts double coordinates, narrows each delta
at9/20/31, squares in float at36/39/45, adds in float at40/46, and calls
`IN.c(F)F` at47. `IN.c` widens that already rounded sum, calls `Math.sqrt`, then
narrows the root. Keeping the squares and sum in double changes the result.

All samples use actor `(0,0,0)`, target `(dx,dy,0)`, overlapping bounds and zero
attack cooldown. The words below are raw IEEE754 binary32:

| dx | dy | Original/fixed distance | Old double calculation | Original distance <2 |
| --- | --- | --- | --- | --- |
| 1.9999999049240009 | 0.00054799998766305873 | `3fffffff` | `40000000` | true |
| 1.9999962612772380 | 0.0038359975329896258 | `40000000` | `3fffffff` | false |
| 2.0 | 0.0 | `40000000` | `40000000` | false |
| 1.5 | 0.0 | `3fc00000` | `3fc00000` | true |

`3fffffff` is 1.9999998807907104; `40000000` is exactly 2. `GZ.a(Lsn;F)V`
uses `fcmpg9/ifge10`, stores cooldown20 at52, then invokes hurt61. The Java
helper calls the unchanged distance and protected attack methods on actual
Zombie/Pig objects. A deliberately null target World makes admitted attacks
throw inside `LS.a`, before health changes. The native regression enters the
ordinary `mc_mob_tick` chain on published Zombie/Pig objects in a real World,
and also checks its actual visibility ray returned. It compares numerical
distance, admission, cooldown and reached hurt entry. Complete original
Creature ticks, successful damage and harmful Slime contact are outside this
four-sample comparison.

Build `mc_test_mob_tick` normally and run `ctest -R '^entity.mob_tick$'
`--output-on-failure` in the build directory. Its four controls need no JAR/JVM.
For a fresh optional comparison, from the repository root:

```powershell
python -B tests/tools/entity/test_mob_tick.py --executable build-release/mc_test_mob_tick.exe --work-dir .local/creature-distance/native
python -B tests/reference/entity/creature_distance/capture.py --jar C:/Users/admin/minecraft/b1.7.3.jar --libraries "$env:APPDATA/.minecraft/libraries" --work-dir .local/creature-distance/original --native-run <printed-native-run.json>
```

The capture selects the four pinned Beta dependency archives from the launcher
library tree or a directory containing those four JARs. It checks original
JAR/class hashes and actual class origins, runs
default and interpreted JVMs with verification, compares both against the
native records, and rejects deliberately wrong distance and hurt-entry
records. Its manifest retains command outputs and before/after hashes of
helpers, compiled helper, runtime dependencies and tested native inputs.
