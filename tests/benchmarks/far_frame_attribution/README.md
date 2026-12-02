# Far-view terrain measurement packet

The packet records one Windows run with Far render distance and terrain generation. [Frame times and measured work](../../../docs/performance/far-terrain-frames.md)

## Check the recorded measurements

Run the portable reader from this directory. It recomputes the frame-to-phase correspondence, distributions, call counts, thread cycles and work totals. Five corrupted inputs exercise the rejection paths.

```sh
python -B verify_receipt.py far-attribution.json
python -B -O verify_receipt.py far-attribution.json
```

## Recreate the measured sources

Nine files changed between the measurement and commit `b7af8e36`. The first patch restores their measured bytes in an isolated checkout. The second adds the instrumentation. These commands start in the repository containing this packet. Use Git Bash or a POSIX shell.

```sh
packet="$(pwd)/tests/benchmarks/far_frame_attribution"
git worktree add --detach ../mc-far-replay b7af8e36b0a25d57d076bbcf74879b9a424da60f
git -C ../mc-far-replay apply "$packet/measured-source.patch"
python -B "$packet/verify_receipt.py" --source-tree ../mc-far-replay
git -C ../mc-far-replay apply "$packet/instrumentation.patch"
python -B "$packet/verify_receipt.py" --source-tree ../mc-far-replay --instrumented
```

The first check covers 2,650 source files. The second covers those files and four new probe sources. The probe uses fixed thread-local storage. It copies each completed row after the frame clock stops and writes the rows after the timed interval.

For a physical replay, build the Release Ninja/MSVC `mc_test_workbench_open_shutdown` target and use `scripts/benchmarks/client_frames_build.py` to collect its support objects, archives and OpenAL DLL. Compile the seven instrumented runtime files, the observer and `frame_probe.c` with the flags recorded in the manifest. Link those objects ahead of the common archives in the recorded order. The manifest includes the measured executable’s link-map selections. Run the `repeat_command` in the receipt using that executable and the prepared source tree. Fresh runs can produce different frame times and amounts of generated terrain. [Compiler, source and link data](manifest.json)
