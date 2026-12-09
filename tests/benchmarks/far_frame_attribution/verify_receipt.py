"""Recompute the portable Far attribution receipt without starting native code."""
import argparse
import hashlib
import json
import math
from pathlib import Path

PHASES = [
    'MC_PROBE_WORLD_TICK',
    'MC_PROBE_LIGHT',
    'MC_PROBE_SWAP',
    'MC_PROBE_WORLD_DRAW',
    'MC_PROBE_UPDATE',
    'MC_PROBE_COMPILE',
    'MC_PROBE_CACHE',
    'MC_PROBE_GENERATE',
    'MC_PROBE_POPULATE',
    'MC_PROBE_NW_DRAW',
    'MC_PROBE_LIST_END',
]

COUNTERS = [
    'MC_PROBE_COMPILES_OK',
    'MC_PROBE_LIGHT_QUEUE_BEFORE',
    'MC_PROBE_LIGHT_QUEUE_AFTER',
    'MC_PROBE_LIGHT_POPPED',
    'MC_PROBE_LIGHT_REGION_VOLUME',
    'MC_PROBE_CELL_CALLBACKS',
    'MC_PROBE_RANGE_CALLBACKS',
    'MC_PROBE_SKY_CALLBACKS',
    'MC_PROBE_GENERATE_OK',
    'MC_PROBE_GENERATE_TICK',
    'MC_PROBE_GENERATE_DRAW',
    'MC_PROBE_GENERATE_LIGHT',
    'MC_PROBE_GENERATE_OTHER',
    'MC_PROBE_GENERATE_HASH',
    'MC_PROBE_POPULATE_OK',
    'MC_PROBE_POPULATE_HASH',
]

SCOPE = (
    'Inclusive nested spans are not summed with their parents. Light volume is the clipped '
    'descriptor bounding volume before presence skips, not visited/changed cells. Successful '
    'generator returns need not equal retained-cache growth. Profiling overhead and normal '
    'wall-clock deadlines can change admitted work; no uninstrumented FPS or optimization '
    'speedup comparison.'
)


def require(condition, message):
    # Explicit checks remain active under python -O.
    if not condition:
        raise AssertionError(message)


def fields(line):
    return dict(token.split("=", 1) for token in line.split()[1:] if "=" in token)


def typed_rows(lines, prefix):
    return [
        [int(value) for value in line.split(" ", 1)[1].split(",")]
        for line in lines if line.startswith(prefix)
    ]


def distribution(values):
    values = sorted(values)
    result = {"count": len(values), "mean_ms": sum(values) / len(values)}
    for key, quantile in [("p50_ms", .5), ("p95_ms", .95), ("p99_ms", .99), ("max_ms", 1)]:
        result[key] = values[max(0, math.ceil(quantile * len(values)) - 1)]
    return result


def validate(text):
    lines = text.splitlines()
    source = typed_rows(lines, "PERF_ROW ")
    probes = typed_rows(lines, "PROBE_ROW ")
    results = [fields(line) for line in lines if line.startswith("PERF_RESULT ")]
    work = [
        fields(line) for line in lines
        if line.startswith("PERF_WORK ") and "stage=timed-entry " in line
    ]
    require(len(results) == len(work) == 1, "unique result/entry-work required")
    require(len(source) == len(probes) > 0, "complete source/probe rows required")
    result = results[0]
    frequency = int(result["qpc-hz"])
    previous = int(result["start"])
    world_ticks = int(work[0]["world-ticks"])
    require(frequency > 0 and len(source) == int(result["frames"]), "frequency/frame count")
    frames = []
    for source_row, raw in zip(source, probes):
        require(len(source_row) == 19, "Source row width")
        require(len(raw) == 2 + 4 * len(PHASES) + len(COUNTERS), "probe row width")
        require(raw[0] == source_row[0], "Source/probe frame identity")
        require(not frames or raw[0] == frames[-1]["frame"] + 1, "consecutive frames")
        require(raw[1] == 0 and all(value >= 0 for value in raw), "flagged/negative probe data")
        phase = {}
        for index, name in enumerate(PHASES):
            start = 2 + 4 * index
            phase[name] = dict(zip(
                ["ticks", "cycles", "entered", "returned"], raw[start:start + 4]
            ))
        counters = dict(zip(COUNTERS, raw[2 + 4 * len(PHASES):]))
        for name, span in phase.items():
            require(span["entered"] == span["returned"], ("unclosed phase", name))
            require(
                span["entered"] != 0 or span["ticks"] == span["cycles"] == 0,
                ("time without calls", name),
            )
        for name in ["MC_PROBE_LIGHT", "MC_PROBE_SWAP", "MC_PROBE_WORLD_DRAW"]:
            require(phase[name]["entered"] == 1, ("stationary-scene top level", name))
        require(
            phase["MC_PROBE_WORLD_TICK"]["entered"] == source_row[14] - world_ticks,
            "World coordinator tick closure",
        )
        world_ticks = source_row[14]
        generated = sum(
            counters["MC_PROBE_GENERATE_" + parent]
            for parent in ["TICK", "DRAW", "LIGHT", "OTHER"]
        )
        require(counters["MC_PROBE_GENERATE_OK"] == generated, "generation parent partition")
        require(
            counters["MC_PROBE_COMPILES_OK"] <= phase["MC_PROBE_COMPILE"]["entered"],
            "successful compiles exceed entries",
        )
        require(
            counters["MC_PROBE_COMPILES_OK"] == phase["MC_PROBE_CACHE"]["entered"],
            "dirty compile/cache constructor closure",
        )
        for unit in ["ticks", "cycles"]:
            for child, parent in [
                ("MC_PROBE_UPDATE", "MC_PROBE_WORLD_DRAW"),
                ("MC_PROBE_COMPILE", "MC_PROBE_UPDATE"),
                ("MC_PROBE_CACHE", "MC_PROBE_COMPILE"),
                ("MC_PROBE_NW_DRAW", "MC_PROBE_COMPILE"),
                ("MC_PROBE_LIST_END", "MC_PROBE_COMPILE"),
            ]:
                require(phase[child][unit] <= phase[parent][unit], ("child outside parent", child))
            children = sum(
                phase[name][unit]
                for name in ["MC_PROBE_CACHE", "MC_PROBE_NW_DRAW", "MC_PROBE_LIST_END"]
            )
            require(children <= phase["MC_PROBE_COMPILE"][unit], "compile subspan sum")
        top_level = sum(
            phase[name]["ticks"]
            for name in ["MC_PROBE_WORLD_TICK", "MC_PROBE_LIGHT", "MC_PROBE_SWAP", "MC_PROBE_WORLD_DRAW"]
        )
        require(top_level <= source_row[2] - source_row[1], "top-level sum exceeds host frame")
        frames.append({
            "frame": source_row[0],
            "interval_qpc": source_row[2] - previous,
            "host_qpc": source_row[2] - source_row[1],
            "source_tick_ns": source_row[4] - source_row[3],
            "source_pre_HUD_ns": source_row[16] - source_row[4],
            "source_HUD_ns": source_row[5] - source_row[16],
            "world_ticks": source_row[14],
            "phases": phase,
            "counters": counters,
        })
        previous = source_row[2]
    require(previous == int(result["end"]), "final QPC endpoint")
    require(
        sum(row["interval_qpc"] for row in frames) == int(result["end"]) - int(result["start"]),
        "complete FPS denominator",
    )
    return {
        "status": "PASS", "qpc_hz": frequency, "frames": len(frames),
        "phase_distributions": {
            name: distribution([row["phases"][name]["ticks"] * 1000 / frequency for row in frames])
            for name in PHASES
        },
        "phase_calls": {
            name: sum(row["phases"][name]["entered"] for row in frames) for name in PHASES
        },
        "phase_cycles": {
            name: sum(row["phases"][name]["cycles"] for row in frames) for name in PHASES
        },
        "work_counts": {
            name: sum(row["counters"][name] for row in frames)
            for name in COUNTERS if not name.endswith("_HASH")
        },
        "slowest_10": sorted(frames, key=lambda row: row["interval_qpc"], reverse=True)[:10],
        "raw_rows": probes,
        "raw_schema": {
            "prefix": ["source_frame", "flags"],
            "per_phase": ["qpc_ticks", "thread_cycles", "entered", "returned"],
            "phases": PHASES, "counters": COUNTERS,
        },
        "scope": SCOPE,
    }


def selftest():
    phase = {name: [0, 0, 0, 0] for name in PHASES}
    for name, ticks in [
        ("MC_PROBE_LIGHT", 20), ("MC_PROBE_SWAP", 10), ("MC_PROBE_WORLD_DRAW", 100),
        ("MC_PROBE_UPDATE", 90), ("MC_PROBE_COMPILE", 80), ("MC_PROBE_CACHE", 20),
        ("MC_PROBE_GENERATE", 10), ("MC_PROBE_NW_DRAW", 5), ("MC_PROBE_LIST_END", 5),
    ]:
        phase[name] = [ticks, ticks * 2, 1, 1]
    counters = {name: 0 for name in COUNTERS}
    counters.update(MC_PROBE_COMPILES_OK=1, MC_PROBE_GENERATE_OK=1, MC_PROBE_GENERATE_DRAW=1)
    raw = [1, 0] + [value for name in PHASES for value in phase[name]]
    raw += [counters[name] for name in COUNTERS]
    source = [1, 0, 200, 0, 0, 0, 0, 0, 7, 0, 1, -1, 1, 0, 0, 1, 0, 1, 1]

    def fixture(row):
        return (
            "PERF_RESULT qpc-hz=10000000 start=0 end=200 frames=1\n"
            "PERF_WORK stage=timed-entry world-ticks=0 main-ticks=0\n"
            "PERF_ROW " + ",".join(map(str, source)) + "\n"
            "PROBE_ROW " + ",".join(map(str, row)) + "\n"
        )

    require(validate(fixture(raw))["status"] == "PASS", "valid synthetic profile rejected")
    malformed = []
    row = raw.copy()
    row[1] = 1
    malformed.append(fixture(row))
    row = raw.copy()
    row[2 + 4 * PHASES.index("MC_PROBE_CACHE")] = 90
    malformed.append(fixture(row))
    row = raw.copy()
    row[2 + 4 * PHASES.index("MC_PROBE_COMPILE") + 3] = 0
    malformed.append(fixture(row))
    malformed.append(fixture(raw).replace("PROBE_ROW", "MISSING_ROW"))
    malformed.append(fixture(raw) + fixture(raw))
    for text in malformed:
        try:
            validate(text)
        except (AssertionError, ValueError):
            continue
        raise AssertionError("malformed/off-scope profile accepted")
    print("PASS: synthetic closure plus five rejection controls")


def verify_sources(root, instrumented):
    packet = Path(__file__).resolve().parent
    manifest = json.loads((packet / "manifest.json").read_text(encoding="utf-8"))
    expected = dict(manifest["base_source_sha256"])
    if instrumented:
        for name, entry in manifest["bindings"].items():
            expected[name] = entry["instrumented_sha256"]
    for name, digest in expected.items():
        actual = hashlib.sha256((root / name).read_bytes()).hexdigest()
        require(actual == digest, "source SHA-256 differs: " + name)
    print(f"Verified {len(expected)} source files")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("receipt", nargs="?", type=Path)
    parser.add_argument("--source-tree", type=Path, help="check the measured source checkout")
    parser.add_argument("--instrumented", action="store_true", help="include the measurement overlay")
    args = parser.parse_args()
    if args.instrumented and args.source_tree is None:
        parser.error("--instrumented requires --source-tree")
    selftest()
    if args.source_tree is not None:
        verify_sources(args.source_tree, args.instrumented)
    if args.receipt is None:
        return
    receipt = json.loads(args.receipt.read_text(encoding="utf-8"))
    expected = receipt["probe"]
    require(expected["raw_schema"]["phases"] == PHASES, "phase schema")
    require(expected["raw_schema"]["counters"] == COUNTERS, "counter schema")
    work = receipt["work_ledger"]["checkpoints"][0]
    lines = [
        "PERF_RESULT " + " ".join(key + "=" + str(value) for key, value in receipt["measurement"].items()),
        "PERF_WORK stage=timed-entry world-ticks=" + work["world-ticks"] + " main-ticks=" + work["main-ticks"],
    ]
    lines += ["PERF_ROW " + ",".join(map(str, row)) for row in receipt["source_raw_rows"]]
    lines += ["PROBE_ROW " + ",".join(map(str, row)) for row in expected["raw_rows"]]
    actual = validate("\n".join(lines))
    require(actual == expected, "recomputed phase/work/raw projection differs")
    print("PASS: recomputed", actual["frames"], "frames and all phase/cycle/call/work aggregates")


if __name__ == "__main__":
    main()
