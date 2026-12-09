"""Same-host Mesa evidence and an explicit current-color observation boundary.

The Windows packet remains the strict default. This additive checker excludes
only a post-direct-array current color when the real native API returns its
exact documented unknown status. Raw cached color is still retained and checked
for internal consistency; it is not promoted to a known source attribute.
"""

import argparse
import copy
import json
from pathlib import Path
import sys

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
import packet as P
import compare as BASE

DEVICE = {"vendor": "Mesa", "renderer": "llvmpipe (LLVM 21.1.8, 256 bits)",
          "version": "4.5 (Compatibility Profile) Mesa 26.0.8-1ubuntu0.3",
          "hidden_pbuffer": True}
NATIVE_DEVICE = {"vendor": "Mesa", "renderer": DEVICE["renderer"],
                 "version": "4.5 (Core Profile) Mesa 26.0.8-1ubuntu0.3", "profile": 2}
# These two runtime profiles can replay the same contract across drivers. The
# retained original current-color observations in this packet came from Mesa 26.
NOBLE_DEVICES = tuple(
    {"vendor": "Mesa", "renderer": "llvmpipe (LLVM 20.1.2, 256 bits)",
     "version": "4.5 (Core Profile) Mesa 25.2.8-0ubuntu0.24.04." + revision, "profile": 2}
    for revision in ("4", "5"))
OPERATION = "source current attribute query"
DETAIL = "unspecified current attribute after prior array draw"


def read():
    windows = P.read()
    proof = P.load(HERE / "provenance.json")
    P.need(type(proof) is dict and set(proof) ==
           {"schema", "archive_sha256", "files", "raw_sha256", "scope"} and
           proof["schema"] == "FALLING_DRAW_MESA_PROVENANCE_V1" and
           proof["archive_sha256"] == P.ARCHIVE_SHA256, "closed Mesa provenance")
    names = {"finite.json", "capture-receipt.json", "FallingObservation.java", "FallingJdi.java",
             "compare.py", "export_reference.py", "README.md"}
    P.need(type(proof["files"]) is dict and set(proof["files"]) == names,
           "closed additive source inventory")
    for name, digest in proof["files"].items():
        P.need(P.digest(HERE / name) == digest, "actual additive input " + name)
    P.need(type(proof["scope"]) is str and proof["scope"] ==
           "Four fresh unchanged-original Linux LWJGL 2.9.0 Pbuffer VMs on Mesa26/LLVM21; "
           "alpha8 Pbuffer selection; denied SDK setup probes retained; no observed source-call "
           "network/exec/write attempts; no raster or framebuffer parity claim.", "exact Mesa scope")
    P.need(type(proof["raw_sha256"]) is dict and len(proof["raw_sha256"]) == 14 and
           all(type(name) is str and P.word(digest, 64)
               for name, digest in proof["raw_sha256"].items()), "complete raw capture hashes")
    capture = P.load(HERE / "capture-receipt.json")
    P.need(capture["ordinary"]["status"] == "PASS" and capture["passive"]["status"] == "PASS",
           "all four Mesa VMs returned normally")
    for role in ("ordinary", "passive"):
        receipt = capture[role]
        P.need(P.ARCHIVE_SHA256 in receipt["input_before_sha256"].values(),
               "actual original Minecraft archive")
        P.executed_source(receipt, "FallingObservation.java", P.digest(HERE / "FallingObservation.java"))
        if role == "passive":
            P.executed_source(receipt, "FallingJdi.java", P.digest(HERE / "FallingJdi.java"))
        P.need(P.exact(receipt["input_before_sha256"], receipt["input_after_sha256"]),
               "executed Mesa inputs unchanged")
        P.need(type(receipt["runs"]) is list and len(receipt["runs"]) == 2,
               "two fresh Mesa VM modes")
        for run in receipt["runs"]:
            P.need(type(run["exit"]) is int and run["exit"] == 0 and
                   run["timed_out"] is False and run["pipe_capture_complete"] is True and
                   run["reader_errors"] == {} and run["output_overflow"] is False,
                   "bounded complete Mesa process")
    finite = P.load(HERE / "finite.json")
    P.need(type(finite) is dict and set(finite) ==
           {"schema", "raw_runs", "traces", "code_runs", "devices", "setup_denials"} and
           finite["schema"] == "FALLING_DRAW_MESA_FINITE_V1", "closed Mesa packet")
    for field, count in (("raw_runs", 4), ("traces", 2), ("code_runs", 2),
                         ("devices", 4), ("setup_denials", 4)):
        P.need(type(finite[field]) is list and len(finite[field]) == count,
               "complete Mesa " + field)
    pins = P.load(P.HERE / "source-pins.json")
    for device in finite["devices"]:
        P.need(P.exact(device, DEVICE), "actual same-host original Mesa identity")
    for effect in finite["setup_denials"]:
        P.need(type(effect) is dict and set(effect) ==
               {"network", "execs", "active_network", "active_execs", "writes", "denials"},
               "closed SDK initialization denials")
        P.need(P.exact([effect[name] for name in
                       ("network", "execs", "active_network", "active_execs", "writes")],
                      [1, 2, 0, 0, 0]), "blocked setup only, no observed source effects")
        P.need(type(effect["denials"]) is list and len(effect["denials"]) == 3,
               "all setup attempts retained")
        identities = []
        for denied in effect["denials"]:
            P.need(type(denied) is dict and set(denied) ==
                   {"kind", "target", "port", "active", "frames"} and
                   type(denied["active"]) is int and denied["active"] == -1 and
                   type(denied["frames"]) is list and len(denied["frames"]) > 2 and
                   all(type(frame) is str for frame in denied["frames"]), "inactive setup stack")
            identities.append([denied["kind"], denied["target"], denied["port"]])
        P.need(P.exact(identities, [["exec", "ps", 0], ["exec", "xrandr", 0],
                                  ["connect", "DESKTOP-CJL9TT2", -1]]),
               "specific denied SDK initialization probes")
    for mode in range(2):
        P.code_records(finite["code_runs"][mode], pins)
        P.need(type(finite["traces"][mode]) is list and len(finite["traces"][mode]) == 24,
               "all passive Mesa calls")
        for rows in finite["raw_runs"][mode * 2:mode * 2 + 2]:
            P.raw_rows(rows, pins)
            projected = [P.project(row, trace, pins) for row, trace in
                         zip(rows, finite["traces"][mode])]
            P.need(P.exact(projected, windows["rows"]),
                   "Mesa/NVIDIA geometry and actual source milestones agree")
            for original, previous in zip(rows, windows["raw_runs"][0]):
                for phase in ("before", "after"):
                    P.need(P.exact(P.paired_state(original[phase]), P.paired_state(previous[phase])),
                           "all cross-host pairable original state including RGBA")
    result = copy.deepcopy(windows)
    result.update(raw_runs=finite["raw_runs"], traces=finite["traces"], code_runs=finite["code_runs"])
    return result


def compare_native(finite, native, attributes, *, device=NATIVE_DEVICE):
    P.need(any(P.exact(device, known) for known in (NATIVE_DEVICE, *NOBLE_DEVICES)),
           "one explicitly supported native driver")
    P.need(type(native) is list and len(native) == 24 and
           type(attributes) is list and len(attributes) == 48, "complete actual native observations")
    expected = copy.deepcopy(finite)
    selected = copy.deepcopy(native)
    omitted = []
    previous = None
    fields = {"schema", "case", "phase", "driver", "completed_direct_batches", "attempted",
              "returned", "status", "operation", "detail", "gl_error", "known", "prior",
              "stored", "values"}
    for index, row in enumerate(native):
        for phase_index, phase in enumerate(("before", "after")):
            value = attributes[index * 2 + phase_index]
            P.need(type(value) is dict and set(value) == fields and
                   value["schema"] == "GN_CURRENT_COLOR_OBSERVATION_V1" and
                   type(value["case"]) is int and value["case"] == index and
                   value["phase"] == phase, "closed ordered current-color receipt")
            P.need(P.exact(value["driver"], device), "same declared native driver throughout the run")
            batches = row["batches"] if phase == "after" else 0
            P.need(type(value["completed_direct_batches"]) is int and
                   value["completed_direct_batches"] == batches,
                   "actual phase-specific direct-array completion")
            for name in ("prior", "stored"):
                P.need(type(value[name]) is list and len(value[name]) == 4 and
                       all(P.word(word, 8) for word in value[name]), "retained raw RGBA words")
            P.need(P.exact(value["stored"], row[phase]["gl"]["color"]),
                   "raw source cache remains visible in native state")
            P.need(value["attempted"] is True and type(value["status"]) is int and
                   type(value["gl_error"]) is int and value["gl_error"] == 0,
                   "real current-color API query and no GL error")
            if phase == "before":
                if previous is not None:
                    P.need(P.exact(value["prior"], previous), "staged cache continuity")
                before = value["stored"]
            else:
                P.need(P.exact(value["prior"], before) and P.exact(value["stored"], before),
                       "direct arrays retain cache without claiming a known attribute")
            unknown = phase == "after" and batches == 1
            if unknown:
                P.need(value["returned"] is False and value["known"] is False and
                       value["status"] == 5 and value["operation"] == OPERATION and
                       value["detail"] == DETAIL and value["values"] is None,
                       "only actual documented post-direct-array unknown color")
                # Omit the exact unsupported field on both projections. Never
                # substitute expected RGBA or omit any unrelated GL/geometry data.
                expected["raw_runs"][0][index][phase]["gl"].pop("color")
                selected[index][phase]["gl"].pop("color")
                omitted.append([index, phase, "gl/color"])
            else:
                P.need(value["returned"] is True and value["known"] is True and
                       value["status"] == 0 and value["operation"] is None and
                       value["detail"] == "" and P.exact(value["values"], value["stored"]),
                       "all other color queries are known and successful")
            previous = value["stored"]
    paired = P.compare_native(expected, selected)
    P.need(len(omitted) == 12, "exactly twelve explicit post-direct-array unknown observations")
    return {"paired_calls": paired, "unknown_current_color": omitted,
            "known_current_color_queries": 36, "actual_current_color_queries": 48}


def rejected(callback):
    try:
        callback()
    except (ValueError, KeyError, TypeError):
        return
    raise ValueError("corrupt typed boundary was admitted")


def controls(finite, native, attributes, *, device=NATIVE_DEVICE):
    def verify(original, rows, queries):
        return compare_native(original, rows, queries, device=device)

    checks = []
    changes = (
        ("receipt status", (1, "status"), 0),
        ("known flag", (1, "known"), True),
        ("false success", (1, "returned"), True),
        ("wrong operation", (1, "operation"), "other query"),
        ("wrong detail", (1, "detail"), "other failure"),
        ("GL error", (1, "gl_error"), 1280),
        ("missing actual query", (1, "attempted"), False),
        ("wrong phase", (1, "phase"), "before"),
        ("wrong driver", (1, "driver", "vendor"), "NVIDIA Corporation"),
        ("wrong profile", (1, "driver", "profile"), 0),
        ("future Mesa", (1, "driver", "version"), "Mesa future"),
        ("wrong direct count", (1, "completed_direct_batches"), 0),
        ("numeric known flag", (0, "known"), 1),
        ("numeric API result", (0, "returned"), 1),
        ("fabricated returned words", (1, "values"), ["00000000"] * 4),
        ("unexplained cache change", (1, "stored", 0), "00000000"),
        ("before unknown", (0, "status"), 5),
        ("before wrong RGBA", (0, "values", 0), "3f800000"),
        ("retained prior changed", (1, "prior", 0), "3f800000"),
    )
    for label, path, replacement in changes:
        altered = BASE.changed(attributes, path, replacement)
        rejected(lambda: verify(finite, native, altered)); checks.append(label)
    for label, path, replacement in (
        ("unrelated matrix", (0, "after", "gl", "modelview", 0), "00000000"),
        ("unrelated lighting", (0, "after", "gl", "lighting"), True),
        ("unrelated vertex", (0, "batch_words", 0), "00000000"),
        ("unrelated CV", (0, "after", "cv", "d"), 123),
        ("actual source milestone", (18, "gn_site", 3), 0),
        ("cache data changed", (0, "after", "gl", "color", 0), "00000000"),
    ):
        altered = BASE.changed(native, path, replacement)
        rejected(lambda: verify(finite, altered, attributes)); checks.append(label)
    rejected(lambda: verify(finite, native, attributes[:-1]));checks.append("missing receipt")
    altered = copy.deepcopy(attributes);altered[1]["ignored"] = True
    rejected(lambda: verify(finite, native, altered));checks.append("extra receipt field")
    # Corrupt both stored copies together: the before/after cache continuity still
    # refuses this instead of allowing the unsupported field to conceal damage.
    actual = BASE.changed(native, (0, "after", "gl", "color", 0), "00000000")
    attrs = BASE.changed(attributes, (1, "stored", 0), "00000000")
    rejected(lambda: verify(finite, actual, attrs));checks.append("coordinated cache corruption")
    # The unchanged strict Windows path must continue to reject stale white.
    wrong = BASE.changed(native, (0, "before", "gl", "color", 0), "3f800000")
    rejected(lambda: P.compare_native(finite, wrong));checks.append("strict comparison remains strict")
    return checks


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native-stdout", type=Path, required=True)
    parser.add_argument("--attributes", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--allow-noble-replay", action="store_true",
                        help="Compare an admitted Mesa 25 driver with the Mesa 26 original capture")
    arguments = parser.parse_args()
    paths = [arguments.native_stdout.resolve(strict=True), arguments.attributes.resolve(strict=True)]
    before = {str(path): P.digest(path) for path in paths}
    report = {"schema": "FALLING_DRAW_MESA_COMPARISON_V1", "status": "FAIL",
              "input_before_sha256": before}
    try:
        finite = read()
        native = [P.loads(line) for line in paths[0].read_text().splitlines()]
        attributes = [P.loads(line) for line in paths[1].read_text().splitlines()]
        baseline_controls = BASE.controls(P.read())
        device = NATIVE_DEVICE
        if arguments.allow_noble_replay and attributes:
            device = next((known for known in NOBLE_DEVICES if P.exact(attributes[0]["driver"], known)),
                          NATIVE_DEVICE)
        result = compare_native(finite, native, attributes, device=device)
        boundary_controls = controls(finite, native, attributes, device=device)
        same_driver = P.exact(device, NATIVE_DEVICE)
        report.update(native_driver=device, original_driver=DEVICE, same_driver=same_driver,
                      comparison_kind="same-driver" if same_driver else "cross-driver")
        report.update(result, status="PASS", strict_negative_controls=len(baseline_controls),
                      boundary_negative_controls=len(boundary_controls),
                      scope="Every original/native field and source milestone checked except the "
                            "twelve explicitly typed unknown post-direct-array current colors. "
                            "All raw RGBA words retained; known queries and cache consistency checked. "
                            "Windows NVIDIA comparison remains unchanged and strict.")
    finally:
        report["input_after_sha256"] = {str(path): P.digest(path) for path in paths}
        if report["input_after_sha256"] != before:
            report["status"] = "FAIL"
        arguments.output.write_text(json.dumps(report, indent=2) + "\n", newline="\n")
    P.need(report["status"] == "PASS", "unchanged native comparison inputs")
    print("Mesa Falling Sand:23 pairs;48 typed queries;12 explicit unknowns;" +
          str(report["boundary_negative_controls"]) + " boundary rejection controls")


if __name__ == "__main__":
    main()
