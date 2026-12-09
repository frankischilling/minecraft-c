"""Admit original Falling Sand evidence and compare independently produced native rows."""

import argparse
import copy
import json
from pathlib import Path
import sys
import tempfile

sys.dont_write_bytecode = True
import packet as P


def rejected(callback):
    try:
        callback()
    except (ValueError, KeyError, TypeError):
        return
    raise ValueError("perturbed evidence was admitted")


def changed(value, path, replacement):
    result = copy.deepcopy(value)
    selected = result
    for key in path[:-1]:
        selected = selected[key]
    selected[path[-1]] = replacement
    return result


def controls(finite):
    pins = P.load(P.HERE / "source-pins.json")
    baseline = finite["raw_runs"][0]
    perturbations = (
        ("Boolean case", (0, "case"), False),
        ("wrong profile", (0, "input", 2), 13),
        ("numeric return", (0, "returned"), 1),
        ("numeric GL Boolean", (0, "after", "gl", "lighting"), 1),
        ("malformed matrix word", (0, "after", "gl", "modelview", 0), "x"),
        ("numeric CV flag", (0, "after", "cv", "m"), 0),
        ("Boolean NW count", (0, "after", "nw", "p"), False),
        ("malformed vertex word", (0, "after", "words", 0), "x"),
        ("changed World Random", (0, "after", "world_random", 0), "0000000000000000"),
        ("fabricated callback", (0, "after", "world_events"), 1),
        ("source GL failure", (0, "gl_error"), 1),
    )
    passed = []
    for label, path, replacement in perturbations:
        altered = changed(baseline, path, replacement)
        rejected(lambda: P.raw_rows(altered, pins))
        passed.append(label)
    incomplete = copy.deepcopy(baseline)
    incomplete.pop()
    rejected(lambda: P.raw_rows(incomplete, pins))
    passed.append("missing original row")
    captured = P.load(P.HERE / "capture-receipt.json")
    receipt_changes = (
        ("capture status", ("status",), "PASS"),
        ("Boolean process exit", ("ordinary", 0, "exit"), True),
        ("overflow process", ("debugger", 0, "output_overflow"), True),
        ("changed input inventory", ("input_after_sha256",), {}),
        ("changed helper inventory", ("helper_after_sha256",), {}),
    )
    for label, path, replacement in receipt_changes:
        altered = changed(captured, path, replacement)
        rejected(lambda: P.receipt(altered))
        passed.append(label)
    code = finite["code_runs"][0]
    altered = changed(code, (0, "sha256"), "0" * 64)
    rejected(lambda: P.code_records(altered, pins))
    passed.append("changed executing Code hash")
    duplicate = copy.deepcopy(code)
    duplicate.append(copy.deepcopy(code[0]))
    rejected(lambda: P.code_records(duplicate, pins))
    passed.append("duplicate executing method")
    rejected(lambda: P.code_records([], pins))
    passed.append("missing executing methods")
    first_trace = finite["traces"][0][0]
    altered = changed(first_trace, ("case",), False)
    rejected(lambda: P.trace(altered, baseline[0], pins))
    passed.append("Boolean passive identity")
    altered = changed(first_trace, ("events", 0, "sequence"), False)
    rejected(lambda: P.trace(altered, baseline[0], pins))
    passed.append("Boolean passive sequence")
    draw_index = next(index for index, event in enumerate(first_trace["events"])
                      if "geometry" in event["value"])
    altered = changed(first_trace, ("events", draw_index, "value", "geometry", "nw", "o"), 280)
    rejected(lambda: P.trace(altered, baseline[0], pins))
    passed.append("changed actual draw frontier")
    altered = changed(first_trace, ("events", draw_index, "value", "geometry", "words", 0),
                      "00000000")
    rejected(lambda: P.trace(altered, baseline[0], pins))
    passed.append("changed actual emitted word")
    source_failure = finite["traces"][0][13]
    exception_index = next(index for index, event in enumerate(source_failure["events"])
                           if event["value"]["kind"] == "EXCEPTION")
    altered = changed(source_failure, ("events", exception_index, "value", "class"),
                      "java/lang/IllegalStateException")
    rejected(lambda: P.trace(altered, baseline[13], pins))
    passed.append("changed actual exception class")
    native_baseline = []
    for original in baseline:
        index = original["case"]
        before = P.paired_state(original["before"])
        before["backend_shader"] = 0
        after = P.paired_state(original["after"])
        after["backend_shader"] = 0
        if index == 16:
            for observed in (before, after):
                observed["backing_length"] = 2097152
                observed["nw"]["B"] = 4
                observed["words"] = ["00000000"] * 288
        words = finite["rows"][index]["geometry"]["words"] if original["returned"] else []
        source_prefix = finite["rows"][index]["source_prefix"] or []
        gn_frames = [P.site_array(frame) for frame in source_prefix if frame["class"] == "gn"]
        cv_frames = [P.site_array(frame) for frame in source_prefix
                     if frame["class"] in ("cv", "uu")]
        graphics_frames = [P.site_array(frame) for frame in source_prefix
                           if frame["class"] == "nw"]
        gn_site = gn_frames[0] if gn_frames else None
        gn_parent = gn_frames[1] if len(gn_frames) > 1 else None
        inherited_bw = [P.site_array(frame) for frame in source_prefix if frame["class"] == "bw"]
        if inherited_bw:
            gn_site = inherited_bw[0]
            gn_parent = gn_frames[0]
        if original["returned"] and original["input"][1] != 0:
            events = [record["value"] for record in finite["traces"][0][index]["events"]]
            returned_typed = next(event["site"] for event in events
                                  if event["kind"] == "RETURN" and P.site_key(event["site"]) ==
                                  ("gn", "a", "(Lju;DDDFF)V"))
            gn_site = P.site_array(returned_typed)
            if original["input"][1] == 2:
                draw = next(event for event in events if "geometry" in event)
                parent = next(frame for frame in draw["frames"]
                              if P.site_key(frame) == ("gn", "a", "(Lsn;DDDFF)V"))
                gn_parent = P.site_array(parent)
        native_baseline.append({
            "case": index,
            "unpaired_native_extent_control": index == 16,
            "input": copy.deepcopy(original["input"]),
            "randoms_unchanged": True,
            "gn_site": gn_site,
            "gn_parent": gn_parent,
            "cv_frames": cv_frames,
            "graphics_site": graphics_frames[0] if graphics_frames else None,
            "before": before,
            "returned": original["returned"],
            "exception": original["exception"],
            "after": after,
            "batches": 1 if original["returned"] else 0,
            "batch_bad": False,
            "batch_words": copy.deepcopy(words),
            "retired_prefix_preserved": True,
        })
    P.compare_native(finite, native_baseline)
    native_changes = (
        ("Boolean native identity", (0, "case"), False),
        ("unpaired extra case", (0, "unpaired_native_extent_control"), True),
        ("missing unpaired declaration", (16, "unpaired_native_extent_control"), False),
        ("numeric native return", (0, "returned"), 1),
        ("wrong native outcome", (13, "exception"), "java/lang/IllegalStateException"),
        ("wrong native CV field", (0, "after", "cv", "m"), True),
        ("wrong native NW flag", (0, "before", "nw", "n"), False),
        ("wrong native bounds", (0, "after", "bounds", 0), "3ff0000000000000"),
        ("wrong native vertex", (0, "batch_words", 0), "00000000"),
        ("wrong native batch count", (0, "batches"), 0),
        ("bad actual batch", (0, "batch_bad"), True),
        ("changed cleanup prefix", (0, "retired_prefix_preserved"), False),
        ("wrong semantic lighting", (10, "after", "gl", "lighting"), False),
        ("wrong semantic matrix", (11, "after", "gl", "modelview", 0), "00000000"),
        ("numeric semantic Boolean", (0, "after", "gl", "texture_enabled"), 0),
        ("Boolean backend program", (0, "after", "backend_shader"), True),
        ("changed native Random continuation", (0, "randoms_unchanged"), False),
        ("changed actual GN failure PC", (18, "gn_site", 3), 0),
        ("changed actual CV failure PC", (13, "cv_frames", 0, 3), 0),
        ("changed actual UU leaf PC", (7, "cv_frames", 0, 3), 0),
        ("changed inherited BW caller PC", (23, "gn_parent", 3), 11),
        ("false native short backing claim", (16, "after", "backing_length"), 4),
    )
    for label, path, replacement in native_changes:
        altered = changed(native_baseline, path, replacement)
        rejected(lambda: P.compare_native(finite, altered))
        passed.append(label)
    missing_native = copy.deepcopy(native_baseline)
    missing_native.pop()
    rejected(lambda: P.compare_native(finite, missing_native))
    passed.append("missing native row")
    return passed


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--native-stdout", type=Path)
    parser.add_argument("--work-dir", type=Path)
    arguments = parser.parse_args()
    finite = P.read()
    refused = controls(finite)
    if arguments.self_test:
        P.need(arguments.native_stdout is None and arguments.work_dir is None,
               "self-test arguments")
        print("Falling Sand packet: 24 original calls, four VMs; " + str(len(refused)) +
              " rejection controls")
        return
    P.need(arguments.native_stdout is not None and arguments.work_dir is not None,
           "native stdout and writable report parent required")
    native_file = arguments.native_stdout.resolve(strict=True)
    parent = arguments.work_dir.resolve()
    parent.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="falling-block-draw-", dir=parent))
    inputs = [native_file]
    inputs.extend(P.HERE / name for name in (*P.ORIGINAL, *P.PROCESSING))
    inputs.extend(P.ROOT / name for name in P.SUPPORT)
    inputs.extend(P.HERE / name for name in ("finite.json", "provenance.json",
                                           "capture-receipt.json"))
    before = {str(path): P.digest(path) for path in inputs}
    report = {
        "schema": "FALLING_DRAW_COMPARISON_V1", "status": "FAIL",
        "input_before_sha256": before, "negative_controls": len(refused),
    }
    try:
        native = [P.loads(line) for line in native_file.read_text(encoding="utf-8").splitlines()]
        paired = P.compare_native(finite, native)
        report.update(
            status="PASS", original_calls=24, paired_calls=paired, unpaired_original_case=16,
            scope="Twenty-three actual before/after CV/NW/bounds/word/outcome pairs and "
                  "all successful draw words. Original case16 short backing and native "
                  "extent control remain unpaired. GL comparison uses original fixed-function "
                  "state versus native source-semantic tracker, excluding shader programs; "
                  "actual native backend_shader remains independently retained. Actual "
                  "retained GN/CV/NW failure milestones and GN return/caller sites pair; "
                  "unexposed Java leaf frames, complete Random words and WorldAccess counts "
                  "remain original-only observations. Native producer execution/terminal cleanup "
                  "has its separate fixture receipt.",
        )
    finally:
        report["input_after_sha256"] = {str(path): P.digest(path) for path in inputs}
        unchanged = before == report["input_after_sha256"]
        if not unchanged:
            report["status"] = "FAIL"
        text = json.dumps(report, indent=2) + "\n"
        (output / "comparison.json").write_text(text, encoding="utf-8", newline="\n")
        P.need(unchanged, "comparison inputs remain unchanged")
    print("Falling Sand original/native: 23 pairs; report=" + str(output / "comparison.json"))


if __name__ == "__main__":
    main()
