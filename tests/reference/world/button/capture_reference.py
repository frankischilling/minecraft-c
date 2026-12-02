"""Capture unchanged original Button placement, activation and release bodies."""
import argparse
import copy
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import re
import shutil
import sys
import tempfile
import traceback
import zipfile

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location(
    "button_metadata_support", HERE.parent / "metadata_set/capture_reference.py")
common = importlib.util.module_from_spec(spec)
spec.loader.exec_module(common)
CLASS_SHA256 = "72ef2ce5d99dd36f5326c7177ba8b01dba585d34a84a978add8908d4890e72c1"
COMPLETE = "Original Button: 480 rows; network=0; native=0; rejected_write=0; genuine_world_chunks=9"
PLACEMENT_KEYS = {"kind", "mask", "face", "powered", "base", "face_result", "id", "metadata",
                  "event_order", "world_random_unchanged"}
ACTIVATION_KEYS = {"kind", "orientation", "powered", "click", "pressed", "press_order", "queued",
                   "due", "repeat", "repeat_queue", "repeat_order", "early_pending",
                   "before_due_pending", "before_due_metadata", "after_due_pending", "released",
                   "release_order", "final_queue", "membership", "world_random_unchanged"}
NEIGHBOR_KEYS = {"kind", "mask", "metadata", "id_after", "metadata_after", "world_random_unchanged"}


def projection(row):
    """Declared scalar state and callback order, excluding unpaired full payloads."""
    if row["kind"] == "placement":
        result = {key: value for key, value in row.items() if key in PLACEMENT_KEYS}
        result["event_order"] = "".join(event[0][0].upper() for event in row["events"])
    elif row["kind"] == "activation":
        result = {key: value for key, value in row.items() if key in ACTIVATION_KEYS}
        for key in ("press", "repeat", "release"):
            result[key + "_order"] = "".join(event[0][0].upper() for event in row[key + "_events"])
    else:
        result = {key: value for key, value in row.items() if key in NEIGHBOR_KEYS}
    return result


def native_rows(text):
    values = [json.loads(line[7:], object_pairs_hook=common.unique)
              for line in text.splitlines() if line.startswith("BUTTON ")]
    profiles = ([['placement', mask, face, powered] for mask in range(16)
                 for face in range(6) for powered in (0, 8)] +
                [['activation', orientation, powered, click] for orientation in range(8)
                 for powered in (0, 8) for click in (False, True)] +
                [['neighbor', mask, metadata] for mask in range(16) for metadata in range(16)])
    common.ensure(len(values) == len(profiles), "all 480 native Button rows")
    booleans = {"base", "face_result", "click", "early_pending", "before_due_pending",
                "after_due_pending", "world_random_unchanged"}
    strings = {"kind", "event_order", "press_order", "repeat_order", "release_order"}
    for row, profile in zip(values, profiles):
        keys = (PLACEMENT_KEYS if profile[0] == 'placement' else
                ACTIVATION_KEYS if profile[0] == 'activation' else NEIGHBOR_KEYS)
        common.ensure(row.keys() == keys, "exact native Button schema")
        operands = ({"placement": ("kind", "mask", "face", "powered"),
                     "activation": ("kind", "orientation", "powered", "click"),
                     "neighbor": ("kind", "mask", "metadata")}[profile[0]])
        common.ensure(common.exact([row[key] for key in operands], profile), "ordered native operands")
        for key, value in row.items():
            expected = bool if key in booleans else str if key in strings else int
            common.ensure(value is None and key == "due" or type(value) is expected,
                          "exact native Button value type " + key)
    return values


def compare(original, native):
    expected = [projection(row) for row in original]
    common.ensure(len(expected) == len(native) == 480, "complete original/native Button comparison")
    for index, (left, right) in enumerate(zip(expected, native)):
        common.ensure(common.exact(left, right), "Button original/native mismatch at row " + str(index))
    return expected


def controls(original, native):
    changes = (("metadata", 0, "metadata", 0), ("deadline", 192, "due", 21),
               ("sound-order", 192, "press_order", "CSR"),
               ("boolean-type", 0, "base", 0))
    refused = []
    for label, index, key, value in changes:
        altered = copy.deepcopy(native)
        altered[index][key] = value
        try:
            compare(original, altered)
        except (AssertionError, ValueError):
            refused.append(label)
    for label, altered in (("missing-row", native[:-1]),
                           ("reordered", list(reversed(native)))):
        try:
            compare(original, altered)
        except (AssertionError, ValueError):
            refused.append(label)
    common.ensure(len(refused) == 6, "all altered Button comparisons rejected")
    return refused


def rows(text):
    values = [json.loads(line[7:], object_pairs_hook=common.unique)
              for line in text.splitlines() if line.startswith("BUTTON ")]
    common.ensure(len(values) == 480, "all 480 original Button rows")
    position = 0
    for mask in range(16):
        for face in range(6):
            for powered in (0, 8):
                row = values[position]
                position += 1
                common.ensure(common.exact(
                    [row[key] for key in ("kind", "mask", "face", "powered")],
                    ["placement", mask, face, powered]), "ordered Button placement operands")
                common.ensure(type(row["base"]) is bool and type(row["face_result"]) is bool,
                              "exact predicate types")
    for orientation in range(8):
        for powered in (0, 8):
            for click in (False, True):
                row = values[position]
                position += 1
                common.ensure(common.exact(
                    [row[key] for key in ("kind", "orientation", "powered", "click")],
                    ["activation", orientation, powered, click]), "ordered Button activation operands")
                common.ensure(type(row["delay"]) is int and row["delay"] == 20,
                              "actual Button virtual delay")
    for mask in range(16):
        for metadata in range(16):
            row = values[position]
            position += 1
            common.ensure(common.exact(
                [row[key] for key in ("kind", "mask", "metadata")],
                ["neighbor", mask, metadata]), "ordered Button neighbor operands")
    for row in values:
        if row["kind"] == "placement":
            expected = PLACEMENT_KEYS - {"event_order"} | {"events"}
        elif row["kind"] == "activation":
            expected = ACTIVATION_KEYS - {"press_order", "repeat_order", "release_order"} | {
                "press_events", "repeat_events", "release_events", "delay"}
        else:
            expected = NEIGHBOR_KEYS | {"events"}
        common.ensure(row.keys() == expected, "exact original Button schema")
    common.ensure(all(row["world_random_unchanged"] is True for row in values),
                  "actual original World Random unchanged across declared bodies")
    return values


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jar", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, required=True)
    parser.add_argument("--library-root", type=Path, default=(
        Path(os.environ["APPDATA"]) / ".minecraft/libraries" if "APPDATA" in os.environ
        else Path.home() / ".minecraft/libraries"))
    parser.add_argument("--java", default=shutil.which("java"))
    parser.add_argument("--javac", default=shutil.which("javac"))
    parser.add_argument("--native-stdout", type=Path)
    args = parser.parse_args()
    args.work_dir.mkdir(parents=True, exist_ok=True)
    output = Path(tempfile.mkdtemp(prefix="button-", dir=args.work_dir)).resolve()
    classes = output / "classes"
    classes.mkdir()
    inputs, before, failure = [], None, None
    report = {"status": "FAIL"}
    try:
        jar = args.jar.resolve(strict=True)
        java = Path(shutil.which(args.java) or "").resolve(strict=True)
        javac = Path(shutil.which(args.javac) or "").resolve(strict=True)
        common.ensure(java.parent.samefile(javac.parent), "matching JDK tools")
        common.ensure(common.digest(jar) == common.JAR, "verified original client JAR")
        libraries = [(args.library_root / name).resolve(strict=True) for name in common.LIBRARIES]
        common.ensure(all(common.digest(path) == pin for path, pin in
                          zip(libraries, common.LIBRARIES.values())), "pinned runtime dependencies")
        jvm = (java.parent / "server/jvm.dll" if os.name == "nt"
               else java.parent.parent / "lib/server/libjvm.so")
        inputs = [jar, java, javac, jvm, java.parent.parent / "lib/modules", *libraries,
                  Path(__file__), HERE / "ButtonObservation.java", HERE / "README.md",
                  Path(common.__file__), common.HERE / "MetadataSetObservation.java",
                  common.SUPPORT / "capture.py", common.SUPPORT / "classfile.py"]
        if args.native_stdout is not None:
            inputs.append(args.native_stdout.resolve(strict=True))
        before = report["inputs_before_sha256"] = common.pins(inputs)
        with zipfile.ZipFile(jar) as archive:
            data = archive.read("oi.class")
            common.ensure(hashlib.sha256(data).hexdigest() == CLASS_SHA256,
                          "unchanged complete original Button class")
            report["button_class"] = common.inspect_class(data)
        environment = os.environ.copy()
        for key in ("JAVA_TOOL_OPTIONS", "_JAVA_OPTIONS", "JDK_JAVA_OPTIONS", "CLASSPATH"):
            environment.pop(key, None)
        classpath = os.pathsep.join(str(path) for path in (classes, jar, *libraries))
        compiled = common.capture([str(javac), "-encoding", "UTF-8", "-classpath", classpath,
            "-d", str(classes), str(common.HERE / "MetadataSetObservation.java"),
            str(HERE / "ButtonObservation.java")], output, "compile", 30, environment)
        report["compile"] = compiled
        common.require_success(compiled, empty_stderr=True)
        helpers = report["helpers_before_sha256"] = common.inventory(classes)
        common.ensure(all(name.startswith(("MetadataSetObservation", "ButtonObservation"))
                          for name in helpers), "authored helper classes only")
        records = []
        for label, flags in (("interpreter", ["-Xint"]), ("default", [])):
            target = output / (label + "-world")
            target.mkdir()
            observed = common.capture([str(java), *flags, "-Xverify:all", "-Xmx256m",
                "-Djava.awt.headless=true", "-Djava.security.manager=allow",
                "--add-opens=java.base/java.util=ALL-UNNAMED", "-classpath", classpath,
                "ButtonObservation", str(jar), str(target)], output, label, 60, environment, output)
            report[label] = observed
            common.require_success(observed)
            text = (output / observed["stdout_file"]).read_text(encoding="utf-8")
            common.ensure(text.splitlines()[-1] == COMPLETE, "complete original external-effect guards")
            records.append(rows(text))
        common.ensure(common.exact(*records), "both fresh original VM observations agree exactly")
        (output / "rows.json").write_text(json.dumps(records[0], indent=2) + "\n",
                                          encoding="utf-8", newline="\n")
        if args.native_stdout is not None:
            native_text = args.native_stdout.read_text(encoding="utf-8")
            common.ensure(re.fullmatch(r"PASS: [1-9][0-9]* Button checks \(world-button\)",
                                       native_text.splitlines()[-1]) is not None,
                          "complete passing native Button fixture")
            native = native_rows(native_text)
            projected = compare(records[0], native)
            (output / "compared-rows.json").write_text(json.dumps(projected, indent=2) + "\n",
                                                       encoding="utf-8", newline="\n")
            report["native_comparison"] = {"rows": 480, "status": "PASS",
                "compared_rows_sha256": common.digest(output / "compared-rows.json"),
                "scope": "Scalar predicates, metadata, queue/deadline state, callback order and World Random unchanged. Full callback payloads, arbitrary graphs, graphics and audio output are separate."}
            report["comparator_refusals"] = controls(records[0], native)
        report.update(status="PASS", rows=480, rows_sha256=common.digest(output / "rows.json"))
    except Exception as error:
        failure = error
        report["error"] = f"{type(error).__name__}: {error}"
        (output / "driver-error.txt").write_text(traceback.format_exc(), encoding="utf-8")
    finally:
        report["inputs_after_sha256"] = common.pins(inputs)
        report["helpers_after_sha256"] = common.inventory(classes)
        report["inputs_unchanged"] = before is not None and before == report["inputs_after_sha256"]
        report["helpers_unchanged"] = report.get("helpers_before_sha256") == report["helpers_after_sha256"]
        if not report["inputs_unchanged"] or not report["helpers_unchanged"]:
            report["status"] = "FAIL"
            failure = failure or ValueError("immutable input/helper audit")
        report["output_sha256"] = common.inventory(output)
        (output / "capture.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print("Original Button " + report["status"] + ": " + str(output / "capture.json"))
    if failure is not None:
        raise SystemExit(1)


if __name__ == "__main__":
    main()
