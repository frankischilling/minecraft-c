"""Compare unchanged SN.f/GZ.a with four ordinary native Mob-tick controls."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile


HERE = Path(__file__).resolve().parent


def need(value, message):
    if not value:
        raise AssertionError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def records(text, pins):
    lines = text.splitlines()
    need(len(lines) == 12 and lines[-1] == "Original Creature distance: 4 samples",
         "complete unchanged-original observation inventory")
    need(all(line.startswith("DISTANCE ") for line in lines[:4]), "four distance rows")
    rows = [json.loads(line.removeprefix("DISTANCE ")) for line in lines[:4]]
    need([row["sample"] for row in rows] == list(range(4)), "source sample order")
    need(lines[4:-1] == [f"BIND {name} {sha}" for name, sha in pins["classes"].items()],
         "actual game classes loaded from the pinned original JAR")
    return rows


def compare(native, original):
    need(len(native) == len(original) == 4, "four actual native Mob-tick rows")
    for actual, expected in zip(native, original):
        need({key: actual[key] for key in expected} == expected,
             f"source numerical distance and reached attack control{expected['sample']}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--jar", type=Path, required=True)
    parser.add_argument("--libraries", type=Path, required=True)
    parser.add_argument("--work-dir", type=Path, required=True)
    parser.add_argument("--native-run", type=Path, required=True,
                        help="run.json from tests/tools/entity/test_mob_tick.py")
    args = parser.parse_args()
    jar = args.jar.resolve(strict=True)
    pins_path = HERE / "source-pins.json"
    pins = json.loads(pins_path.read_text(encoding="utf-8"))
    need(digest(jar) == pins["client_jar_sha256"], "unchanged pinned original client JAR")
    with zipfile.ZipFile(jar) as source:
        need(all(hashlib.sha256(source.read(name + ".class")).hexdigest() == sha
                 for name, sha in pins["classes"].items()), "original class byte hashes")
    library_root = args.libraries.resolve(strict=True)
    libraries = []
    for relative, expected in pins["libraries"].items():
        archive = library_root / relative
        if not archive.is_file():
            archive = library_root / archive.name
        need(archive.is_file() and digest(archive) == expected,
             "pinned Beta runtime archive: " + relative)
        libraries.append(archive)
    native_run_path = args.native_run.resolve(strict=True)
    native_run = json.loads(native_run_path.read_text(encoding="utf-8"))
    need(native_run["status"] == "PASS" and
         native_run["input_before_sha256"] == native_run["input_after_sha256"],
         "successful immutable native ordinary-entry run")
    executable = Path(native_run["command"][0]).resolve(strict=True)
    need(digest(executable) == native_run["input_after_sha256"][str(executable)],
         "native executable still equals the tested executable")
    native_path = native_run_path.with_name("native.ndjson")
    native = [row for line in native_path.read_text(encoding="ascii").splitlines()
              if (row := json.loads(line)).get("scene") == "creature_distance_rounding"
              and row.get("event") == "native_control"]
    args.work_dir.mkdir(parents=True, exist_ok=True)
    out = Path(tempfile.mkdtemp(prefix="creature-distance-", dir=args.work_dir.resolve()))
    java, javac = (Path(shutil.which(name)).resolve(strict=True) for name in ("java", "javac"))
    helper = HERE / "CreatureDistanceObservation.java"
    inputs = [Path(__file__).resolve(), pins_path, helper, jar, java, javac, executable,
              native_run_path, native_path, *libraries]
    before = {str(path): digest(path) for path in inputs}
    report = {"status": "FAIL", "input_before_sha256": before, "commands": []}
    try:
        classes = out / "classes"
        classes.mkdir()
        classpath = os.pathsep.join(map(str, [classes, jar, *libraries]))
        commands = [[str(javac), "-proc:none", "-encoding", "UTF-8", "-classpath", classpath,
                     "-d", str(classes), str(helper)]]
        commands += [[str(java), *mode, "-Xverify:all", "-classpath", classpath,
                      "CreatureDistanceObservation", str(jar)]
                     for mode in ([], ["-Xint"])]
        outputs = []
        for index, command in enumerate(commands):
            report["commands"].append(command)
            result = subprocess.run(command, capture_output=True, timeout=120,
                                    stdin=subprocess.DEVNULL)
            (out / f"command{index}.stdout").write_bytes(result.stdout)
            (out / f"command{index}.stderr").write_bytes(result.stderr)
            need(result.returncode == 0 and not result.stderr, f"original command{index}")
            if index:
                outputs.append(records(result.stdout.decode("ascii"), pins))
            else:
                compiled = classes / "CreatureDistanceObservation.class"
                before[str(compiled)] = digest(compiled)
        need(outputs[0] == outputs[1], "default and interpreted original JVM agree")
        compare(native, outputs[0])
        rejected = []
        for field, wrong in (("distance", "40000000"), ("hurt_entered", False)):
            altered = [dict(row) for row in native]
            altered[0][field] = wrong
            try:
                compare(altered, outputs[0])
            except AssertionError:
                rejected.append(field)
        need(len(rejected) == 2, "comparator rejects wrong numerical and attack observations")
        report.update(status="PASS", observations=outputs[0],
                      comparator_negative_controls=rejected,
                      native_run=str(native_run_path),
                      scope="Four SN.f results and direct GZ.a admission/hurt-entry controls "
                            "match ordinary native LS/II ticks with actual visibility rays. "
                            "Target World is deliberately null at hurt entry. This does not "
                            "compare complete original Creature ticks or completed damage.")
        print(f"Creature distance: 4 source/native samples; {out / 'observations.json'}")
    finally:
        report["input_after_sha256"] = {path: digest(Path(path)) for path in before}
        unchanged = before == report["input_after_sha256"]
        if not unchanged:
            report["status"] = "FAIL"
        (out / "observations.json").write_text(json.dumps(report, indent=2) + "\n",
                                               encoding="utf-8", newline="\n")
        need(unchanged, "original/native executable, helper and fixture inputs changed")


if __name__ == "__main__":
    main()
