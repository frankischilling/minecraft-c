# Save metadata and input streams

The Windows native stream probe matched all 35 cases with the pinned client
archive and Temurin 17.0.17. The client NBT cases check the decoded value or
exception class and whether the input remained open. Six cases exercise JDK
GZIP behavior alone, including broken trailers and concatenated streams.

Build `mc_source_stream_probe`, then run from the repository root with a
private output directory and the JDK 17 tools from the same installation.

```sh
python -B tests/reference/client/saves/compare_stream.py \
  --client-jar "$CLIENT_JAR" --native build/mc_source_stream_probe \
  --java "$JAVA_HOME/bin/java" --javac "$JAVA_HOME/bin/javac" \
  --work-dir "$PRIVATE_DIR"
```

Each run creates fresh fixtures from `stream_cases.py`. The controller
checks the client and JDK method hashes, compiles `StreamObservation.java`
and verifies which classes loaded. Keep the resulting files private. The
controller checks both processes for complete output, clean exits and
unexpected diagnostics. It sorts compound keys for comparison only.
Exception messages, stack traces and map iteration order remain unverified.

The source tables identify the inputs to these checks. They do not certify
a complete client build. The [SaveFormat tests](../../../../docs/client/save-metadata.md)
separately cover metadata lookup, backup handling, file ownership and native
faults. Opening a WorldStore, converting worlds and modifying saves fall
outside this stream comparison.
