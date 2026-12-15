# Linux current-color observation

The Windows NVIDIA packet in the parent directory remains unchanged and strict.
Four fresh Linux original VMs (ordinary and passive JDI, interpreter and default)
ran the unchanged pinned Beta JAR and LWJGL2.9.0 on Xvfb with Mesa26.0.8/LLVM21.1.8
llvmpipe. All24 original before/after RGBA observations are `.125,.25,.5,.75`,
including the12 completed real draws. Geometry, source milestones and every
pairable original state field agree with the Windows packet. Native geometry,
CV/NW fields, outcomes, matrices, lighting, texture enable and source milestones
remain paired. Shader program IDs remain separate host observations.

The failing Linux fixture read `source.color` directly before querying current
attributes. Mesa stages Color4f; the source API query commits that staging. The
fixture now queries at the same observation point as original glGetFloat. It
retains the prior cache, committed cache, query return/status/operation/detail,
known flag and exact driver identity in `native.ndjson.attributes.ndjson`.

After direct color arrays, the actual native API returns
`MC_CLIENT_DISPLAY_UNSUPPORTED_GL` (5), operation `source current attribute query`,
detail `unspecified current attribute after prior array draw`, GL error0 and
known=false. Exactly12 after-state current colors therefore remain unsupported
source attributes. Their raw RGBA words are preserved and cache continuity is
checked, but those cache words do not establish a known current attribute. The
other36 current-color queries must succeed and pair. Every remaining field stays
strictly compared; no expected RGBA is substituted. An unknown before-state,
unmeasured driver, different error, missing API query or unrelated corruption
fails admission.

Original Linux uses `PixelFormat().withAlphaBits(8)`. Default LWJGL2.9.0 Pbuffer
selection on this host picks a pbuffer-only 10-bit RGB configuration whose
subsequent ID lookup requires a window configuration and fails. Alpha8 selects
an actual window+pbuffer configuration. This is observer setup only: no game or
SDK class is replaced, and framebuffer/raster output is outside this comparison.
The original context is Mesa compatibility; native uses its measured Mesa core
profile. Both run on the same host/device and software implementation.

The private JDK17.0.21.1 and SDK input hashes, complete commands and bounded
process receipts are retained in `capture-receipt.json`. Initialization attempted
`ps`, `xrandr` and a local hostname permission check; all remained blocked. Each
attempt's inactive phase (-1) and stack are retained. Every observed source call
has zero network, exec and denied-write attempts. These setup probes are not
silently reset or enabled. JDI's target `user.home` and temp directory are private.

Re-export completed raw captures, then compare a fresh native stream:

```
python3 -B tests/reference/client/falling_block_draw/mesa/export_reference.py --ordinary ORIGINAL_CAPTURE --passive JDI_CAPTURE
python3 -B tests/reference/client/falling_block_draw/mesa/compare.py --native-stdout native.ndjson --attributes native.ndjson.attributes.ndjson --output mesa-comparison.json
python3 -O -B tests/reference/client/falling_block_draw/mesa/compare.py --native-stdout native.ndjson --attributes native.ndjson.attributes.ndjson --output mesa-comparison-optimized.json
```

The checker executes the parent's48 rejection controls and additional typed
boundary controls. The original failed receipt and the failed unconditional
post-draw-query attempt remain in private evidence. The correction is confined
to the fixture observer and this additive qualified checker; game/runtime source
and the frozen Windows oracle are unchanged.

The display test also accepts the two Mesa 25.2.8 builds already supported
by the client (Ubuntu revisions 24.04.4 and 24.04.5 with LLVM 20.1.2).
For those builds the report records both drivers and labels the replay
`cross-driver`. It checks all words, milestones, known current attributes
and typed refusals against the Mesa 26 reference. The standalone checker
requires the measured driver unless `--allow-noble-replay` is specified.
