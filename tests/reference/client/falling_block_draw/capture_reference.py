"""Capture unchanged GN/CV calls on genuine owners and a hidden Windows Pbuffer."""

import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import shutil
import sys
import zipfile

sys.dont_write_bytecode = True
HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
ARCHIVE_SHA256 = "af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c"
NATIVES_SHA256 = "68d4e8a53168123051cc5729c41e89f4eef074f7fe1b42984cbc140f6bef6d43"
LIBRARIES = {
    "org/lwjgl/lwjgl/lwjgl/2.9.0/lwjgl-2.9.0.jar":
        "c5fb453896fb511a7f949090795c79773f6d6c92e4d13d1f3100f4b2e331471a",
    "org/lwjgl/lwjgl/lwjgl_util/2.9.0/lwjgl_util-2.9.0.jar":
        "474c2ca620f4147c72db9fa582993688d3c9bca5aed9d9e937ec4fa89b3c2fad",
    "net/java/jinput/jinput/2.0.5/jinput-2.0.5.jar":
        "79b5a4f5829e1a49a415711f7fb8eb5b9ad22defa72929fda2da96ec30d3f018",
    "net/java/jutils/jutils/1.0.0/jutils-1.0.0.jar":
        "c3334ff39cf0ab3b54925619101054c90098b7c733b1e7834c7b75e4c41e84a5",
}
CLASSES = (
    "gn", "bw", "th", "cv", "nw", "uu", "gk", "ne", "ju", "sn", "fd", "lm", "wi",
    "ok", "xa", "ew", "ji", "ik", "kv", "kq", "net/minecraft/client/Minecraft", "dc",
    "gs", "gr", "hl", "in",
)
COMPLETE = (
    "FALLING_COMPLETE profiles=24 network=0 denied_writes=0 exec=0 "
    "raw_allocations=0 source_replacements=0"
)


def need(condition, message):
    if not condition:
        raise ValueError(message)


def module(name, path):
    specification = importlib.util.spec_from_file_location(name, path)
    loaded = importlib.util.module_from_spec(specification)
    specification.loader.exec_module(loaded)
    return loaded


def digest(path):
    with Path(path).open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def inventory(directory):
    return {
        path.relative_to(directory).as_posix(): digest(path)
        for path in sorted(directory.rglob("*")) if path.is_file()
    }


def write(path, value):
    path.write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8", newline="\n")


def rows(text):
    prefix = "FALLING "
    observed = [json.loads(line[len(prefix):]) for line in text.splitlines()
                if line.startswith(prefix)]
    need(len(observed) == 24, "all actual original profiles")
    for index, row in enumerate(observed):
        need(type(row["case"]) is int and row["case"] == index, "actual original row order")
    return observed


def environment_for(work):
    environment = os.environ.copy()
    for name in ("JAVA_TOOL_OPTIONS", "_JAVA_OPTIONS", "JDK_JAVA_OPTIONS", "CLASSPATH"):
        environment.pop(name, None)
    for name in ("APPDATA", "TEMP", "TMP"):
        directory = work / name
        directory.mkdir()
        environment[name] = str(directory)
    return environment


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--client-jar", type=Path, required=True)
    parser.add_argument("--library-root", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    arguments = parser.parse_args()
    need(os.name == "nt", "qualified Windows x64 hidden Pbuffer capture")
    archive = arguments.client_jar.resolve(strict=True)
    library_root = arguments.library_root.resolve(strict=True)
    output = arguments.output.resolve()
    private = (ROOT / ".local").resolve()
    need(output.is_relative_to(private) and output != private and not output.exists(),
         "new isolated private capture directory")
    output.mkdir()
    java, javac = [Path(shutil.which(name)).resolve(strict=True) for name in ("java", "javac")]
    need(java.parent == javac.parent and "17." in java.parent.parent.name, "matching JDK17 tools")
    need(digest(archive) == ARCHIVE_SHA256, "supplied untouched client archive")
    libraries = [library_root / name for name in LIBRARIES]
    for library, expected in zip(libraries, LIBRARIES.values()):
        need(digest(library) == expected, "verified SDK archive")
    native_archive = library_root / (
        "org/lwjgl/lwjgl/lwjgl-platform/2.9.0/"
        "lwjgl-platform-2.9.0-natives-windows.jar"
    )
    need(digest(native_archive) == NATIVES_SHA256, "verified Windows native archive")
    natives = output / "natives"
    natives.mkdir()
    with zipfile.ZipFile(native_archive) as native_zip:
        (natives / "lwjgl64.dll").write_bytes(native_zip.read("lwjgl64.dll"))
    capture_path = ROOT / "tests/reference/client/controller/capture.py"
    classfile_path = ROOT / "tests/reference/entity/player/classfile.py"
    json_path = ROOT / "tests/reference/entity/player/ConstructorJson.java"
    capture = module("falling_bounded_capture", capture_path)
    classfile = module("falling_original_classfile", classfile_path)
    with zipfile.ZipFile(archive) as source_zip:
        entries = source_zip.namelist()
        need(len(entries) == len(set(entries)), "unique original archive entries")
        for name in entries:
            need(not name.startswith(("FallingObservation", "FallingJdi", "ConstructorJson")),
                 "no original/helper class collision")
        pins = {
            "archive": {"bytes": archive.stat().st_size, "sha256": ARCHIVE_SHA256},
            "classes": {name: classfile.parse_class(source_zip.read(name + ".class"))
                        for name in CLASSES},
        }
    write(output / "source-pins.json", pins)
    names = output / "class-names.txt"
    names.write_text("\n".join(CLASSES) + "\n", encoding="ascii", newline="\n")
    source_files = [HERE / name for name in (
        "FallingObservation.java", "FallingJdi.java", "profiles.tsv", "capture_reference.py"
    )]
    inputs = [archive, *libraries, native_archive, natives / "lwjgl64.dll", java, javac,
              java.parent.parent / "lib/modules", java.parent / "server/jvm.dll",
              *source_files, capture_path, classfile_path, json_path, names,
              output / "source-pins.json"]
    inputs.extend(path for path in java.parent.glob("*.dll") if path.is_file())
    before = {str(path): digest(path) for path in inputs}
    producer = output / "producer"
    producer.mkdir()
    for path in source_files:
        shutil.copyfile(path, producer / path.name)
    classes = output / "classes"
    classes.mkdir()
    classpath = os.pathsep.join(map(str, (classes, archive, *libraries)))
    report = {
        "schema": "FALLING_DRAW_PRIVATE_CAPTURE_V1", "status": "FAIL",
        "input_before_sha256": before,
    }
    helper_before = None
    try:
        command = [str(javac), "--add-modules", "jdk.jdi", "-encoding", "UTF-8",
                   "-classpath", classpath, "-d", str(classes),
                   str(HERE / "FallingObservation.java"), str(HERE / "FallingJdi.java"),
                   str(json_path)]
        compiled = capture.capture(command, output, "compile", 60, os.environ.copy(), output)
        report["compile"] = compiled
        capture.require_success(compiled, empty_stderr=True)
        helper_before = inventory(classes)
        report["helper_before_sha256"] = helper_before
        observed = []
        report["ordinary"] = []
        report["debugger"] = []
        for index, mode in enumerate(("interpreter", "default")):
            work = output / ("ordinary-work-" + str(index))
            work.mkdir()
            environment = environment_for(work)
            command = [str(java)]
            if mode == "interpreter":
                command.append("-Xint")
            command.extend([
                "-Xverify:all", "-Xmx512m", "-Djava.awt.headless=true",
                "-Djava.security.manager=allow", "--add-opens=java.base/java.util=ALL-UNNAMED",
                "-Djava.io.tmpdir=" + str(work / "TEMP"),
                "-Dorg.lwjgl.librarypath=" + str(natives), "-classpath", classpath,
                "FallingObservation", str(archive), str(work), str(natives),
                str(HERE / "profiles.tsv"), str(names),
            ])
            receipt = capture.capture(command, output, "ordinary-" + str(index),
                                      300, environment, work)
            report["ordinary"].append(receipt)
            capture.require_success(receipt)
            stdout = (output / receipt["stdout_file"]).read_text(encoding="utf-8")
            need(stdout.splitlines()[-1] == COMPLETE, "complete guarded original source")
            observed.append(rows(stdout))
            write(output / ("ordinary-" + str(index) + ".json"), observed[-1])
            print("Completed ordinary " + mode, flush=True)
            folder = output / ("debugger-" + str(index))
            folder.mkdir()
            work = folder / "work"
            work.mkdir()
            environment = environment_for(work)
            command = [str(java), "--add-modules", "jdk.jdi", "-Xmx512m", "-classpath",
                       classpath, "FallingJdi", str(java.parent.parent), classpath,
                       str(archive), str(work), str(natives), str(HERE / "profiles.tsv"),
                       str(names), str(folder), mode]
            receipt = capture.capture(command, output, "debugger-" + str(index),
                                      360, environment, work)
            report["debugger"].append(receipt)
            capture.require_success(receipt, empty_stderr=True)
            stdout = (folder / "target.stdout").read_text(encoding="utf-8")
            need(stdout.splitlines()[-1] == COMPLETE, "complete genuine passive target")
            observed.append(rows(stdout))
            write(output / ("debugger-" + str(index) + ".json"), observed[-1])
            print("Completed passive " + mode, flush=True)
        baseline = observed[0]
        for actual in observed[1:]:
            need(actual == baseline, "all four genuine original raw observations agree")
        report.update(
            status="PASS_ORIGINAL_FALLING_DRAW", profiles=24, calls_per_vm=24,
            vm_modes=["ordinary-interpreter", "JDI-interpreter",
                      "ordinary-default", "JDI-default"],
            limits="Prepared genuine constructors and hidden Pbuffer; complete original CV/GN "
                   "calls, actual draw-entry words and retained failure prefixes; no complete "
                   "RenderGlobal frame, raster, gameplay or performance qualification.",
        )
    finally:
        report["input_after_sha256"] = {str(path): digest(path) for path in inputs}
        report["helper_after_sha256"] = inventory(classes)
        unchanged = before == report["input_after_sha256"]
        unchanged = unchanged and (
            helper_before is None or helper_before == report["helper_after_sha256"]
        )
        if not unchanged:
            report["status"] = "FAIL"
        write(output / "capture.json", report)
        need(unchanged, "every executed producer and helper remains unchanged")
    print("Original Falling Sand draw: " + str(output / "capture.json"))


if __name__ == "__main__":
    main()
