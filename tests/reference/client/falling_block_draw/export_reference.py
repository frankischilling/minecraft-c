"""Publish a verified immutable original capture without its private runtime inputs."""

import argparse
import json
from pathlib import Path
import shutil
import sys

sys.dont_write_bytecode = True
import packet as P


def write(path, value):
    text = json.dumps(value, separators=(",", ":")) + "\n"
    path.write_text(text, encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture", type=Path, required=True)
    arguments = parser.parse_args()
    source = arguments.capture.resolve(strict=True)
    captured = P.load(source / "capture.json")
    P.receipt(captured)
    for name in P.ORIGINAL:
        if name in ("class-names.txt", "source-pins.json"):
            path = source / name
        else:
            path = P.HERE / name
        P.executed_source(captured, name, P.digest(path))
    for name in ("class-names.txt", "source-pins.json"):
        shutil.copyfile(source / name, P.HERE / name)
    shutil.copyfile(source / "capture.json", P.HERE / "capture-receipt.json")
    pins = P.load(P.HERE / "source-pins.json")
    runs = []
    traces = []
    code_runs = []
    raw_hashes = {}
    for index in range(2):
        runs.append(P.load(source / ("ordinary-" + str(index) + ".json")))
        runs.append(P.load(source / ("debugger-" + str(index) + ".json")))
        folder = Path("debugger-" + str(index))
        records = [P.loads(line) for line in
                   (source / folder / "journal.jsonl").read_text(encoding="utf-8").splitlines()]
        traces.append([record for record in records if record["event"] == "call"])
        code_runs.append([record for record in records if record["event"] == "code"])
        output_names = (
            Path("ordinary-" + str(index) + ".stdout"), folder / "journal.jsonl",
            folder / "target.stdout", folder / "target.stderr",
        )
        for relative in output_names:
            raw_hashes[relative.as_posix()] = P.digest(source / relative)
    selected = [P.project(row, observed, pins) for row, observed in zip(runs[0], traces[0])]
    finite = {
        "schema": "FALLING_DRAW_FINITE_V1", "scope": P.SCOPE, "rows": selected,
        "raw_runs": runs, "traces": traces, "code_runs": code_runs,
    }
    write(P.HERE / "finite.json", finite)
    proof = {
        "schema": "FALLING_DRAW_PROVENANCE_V1", "scope": P.SCOPE,
        "archive_sha256": P.ARCHIVE_SHA256,
        "original_sources": {name: P.digest(P.HERE / name) for name in P.ORIGINAL},
        "processing_sources": {name: P.digest(P.HERE / name) for name in P.PROCESSING},
        "support_sources": {name: P.digest(P.ROOT / name) for name in P.SUPPORT},
        "finite_sha256": P.digest(P.HERE / "finite.json"),
        "capture_sha256": P.digest(P.HERE / "capture-receipt.json"),
        "raw_output_sha256": raw_hashes,
    }
    write(P.HERE / "provenance.json", proof)
    P.read()
    print("Admitted original Falling Sand: 24 calls in four fresh VMs; " + str(P.HERE))


if __name__ == "__main__":
    main()
