# Original Door activation observations

Four fresh target VMs each ran 25 original LE calls across 23 profiles: ordinary
and passive-JDI roles, each with interpreted and default execution. In each VM,
21 calls returned and four threw. Each fixture starts from successful genuine HU
placement, then authors its declared half/metadata variant before observation.
The application, local World/Chunk, published Player, inventory and Stack remain
genuine. [The parent README](../README.md) describes guards and shared pinning.

| Method | Code bytes | SHA-256 |
| --- | ---: | --- |
| `le.a(Lfd;IIILgs;)Z` | 139 | `1c74ff9a7ba20bada99e47d6d151a1f3db11dac52f5c27ee45e7b71616b6bc1f` |
| `le.b(Lfd;IIILgs;)V` | 13 | `e81ddc49d7e16423ef06fdc89d8809044a2b3dbb8aed0a3028bf4a6e3ba99eb0` |

Both passive runs observe 13 executing game methods. Iron Door activation returns
true before reading World or Player, including null arguments. Its left-click
entry delegates and returns void. Wooden upper-half activation recursively calls
the lower Door when its ID matches; an orphan upper half returns true unchanged.
Two controls descend through ten upper cells, recording all 11 genuine LE
activation entries from Y 74 through Y 64.

For a Wooden lower half, a matching upper half receives `(lower_meta ^ 4) + 8`
through the original metadata setter at bytecode 94. The lower receives
`lower_meta ^ 4` at 106. The source then sends the range callback at 120 and
effect 1003/data 0 at 134, preserving the actual supplied Player identity. A null
Player succeeds and reaches the effect callback as null. A missing upper half
still permits the lower write, range and effect. Repeated lower and upper
activations toggle both halves back. Remote Worlds follow the same source path.

The four interrupted prefixes are a null World at LE 17, an upper point observer
failure at 94, a lower point observer failure at 106, and an effect observer failure
at 134. Captured callbacks and complete plane words preserve each partial write.
The selected native projection and original-only limits are identical to the
placement corpus. Effect dispatch is observed; audible playback is outside this
component proof.

```powershell
python tests/reference/item/door_placement/activation/capture_reference.py `
  --client-jar C:/Users/admin/minecraft/b1.7.3.jar `
  --library-root "$env:APPDATA/.minecraft/libraries" `
  --output .local/door-activation-capture
python tests/reference/item/door_placement/export_reference.py `
  --capture .local/door-activation-capture --activation
python tests/reference/item/door_placement/activation/compare.py --self-test
python -O tests/reference/item/door_placement/activation/compare.py --self-test
python tests/reference/item/door_placement/activation/compare.py `
  --executable <native-door-test> --work-dir <build-directory>/door-activation
```

The packet has 35 rejection controls, exercised by normal and optimized Python
without Java. Both packets use the one canonical [class pin inventory](../source-pins.json)
and preserve their separate original captures. The full
[transport protocol](../PROTOCOL.md) includes profile columns and callback shapes.
