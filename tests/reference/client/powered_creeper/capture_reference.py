"""Observe charged-Creeper passes in an explicitly supplied original client."""
import argparse
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import struct
import subprocess
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]
JAR_SHA256 = "af1fa04b8006d3ef78c7e24f8de4aa56f439a74d7f314827529062d5bab6db4c"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def float_word(value):
    return struct.pack(">f", value).hex()


def narrow(value):
    return struct.unpack(">f", struct.pack(">f", value))[0]


def validate(rows):
    if len(rows) != 12:
        raise AssertionError("complete three-profile/four-pass transport")
    identity = [float_word(1 if index % 5 == 0 else 0) for index in range(16)]
    for index, row in enumerate(rows):
        profile, which = divmod(index, 4)
        selected = profile > 0 and which == 1
        expected = identity.copy()
        if selected:
            age = narrow((42 if profile == 2 else 17) + .375)
            expected[12] = expected[13] = float_word(narrow(age * narrow(.01)))
        if row["profile"] != profile or row["pass"] != which or row["returned"] != selected or \
           row["mode"] != 5888 or row["lighting"] == selected or row["blend"] != selected or \
           row["matrix"] != expected or row["error"] != 0:
            raise AssertionError(f"original source-pass state {index}")
        if index >= 5 and (row["blend_source"], row["blend_destination"]) != (1, 1):
            raise AssertionError("actual additive blend pair")
        if row["secondary_is_power"] != (index >= 5):
            raise AssertionError("actual secondary-model assignment")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--client-jar", type=Path, required=True)
    parser.add_argument("--lwjgl", type=Path, required=True)
    parser.add_argument("--natives-archive", type=Path, required=True)
    parser.add_argument("--java", type=Path, required=True)
    parser.add_argument("--javac", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    jar, lwjgl, native = (p.resolve(strict=True) for p in
                          (args.client_jar, args.lwjgl, args.natives_archive))
    if digest(jar) != JAR_SHA256:
        raise AssertionError("verified Beta 1.7.3 client archive required")
    output = args.output.resolve()
    output.mkdir(parents=True)
    classes, natives, assets = output / "classes", output / "natives", output / "assets"
    classes.mkdir()
    natives.mkdir()
    assets.mkdir()
    paths = [jar, lwjgl, native, HERE / "PoweredCreeperObservation.java", Path(__file__).resolve()]
    before = {str(p): digest(p) for p in paths}
    with zipfile.ZipFile(native) as archive:
        for name in archive.namelist():
            if Path(name).name == name and name.endswith((".dll", ".so", ".jnilib", ".dylib")):
                (natives / name).write_bytes(archive.read(name))
    png_path = ROOT / "tests/tools/client/test_startup.py"
    spec = importlib.util.spec_from_file_location("powered_original_png", png_path)
    png = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(png)
    for name in ("armor/power.png", "pack.png"):
        path = assets / name
        path.parent.mkdir(exist_ok=True)
        path.write_bytes(png.authored_png(64, 32, lambda x, y:
            ((x * 11) & 255, (y * 19) & 255, ((x + y) * 7) & 255, 255)))
    environment = os.environ.copy()
    for name in ("JAVA_TOOL_OPTIONS", "_JAVA_OPTIONS", "JDK_JAVA_OPTIONS", "CLASSPATH"):
        environment.pop(name, None)
    command = [str(args.javac), "-g:none", "-classpath", os.pathsep.join(map(str, (jar, lwjgl))),
               "-d", str(classes), str(HERE / "PoweredCreeperObservation.java")]
    subprocess.run(command, check=True, env=environment, capture_output=True, timeout=120)
    products = [p for directory in (classes, natives, assets) for p in directory.rglob("*") if p.is_file()]
    products_before = {str(p): digest(p) for p in products}
    classpath = os.pathsep.join(map(str, (classes, assets, jar, lwjgl)))
    runs = {}
    for mode in ("interpreted", "compiled"):
        directory = output / mode
        directory.mkdir()
        command = [str(args.java), "-Xverify:all", "-Djava.awt.headless=true",
                   "-Dorg.lwjgl.librarypath=" + str(natives), "-classpath", classpath,
                   "PoweredCreeperObservation", str(directory)]
        if mode == "interpreted":
            command.insert(1, "-Xint")
        result = subprocess.run(command, cwd=directory, env=environment, capture_output=True, timeout=120)
        (directory / "stdout.txt").write_bytes(result.stdout)
        (directory / "stderr.txt").write_bytes(result.stderr)
        if result.returncode:
            raise AssertionError(f"original failure {mode}: {result.stderr.decode(errors='replace')}")
        rows = [json.loads(line) for line in (directory / "original.ndjson").read_text().splitlines()]
        validate(rows)
        with zipfile.ZipFile(jar) as archive:
            for name in ("m", "gb", "gv", "bw", "ji", "ik"):
                expected = hashlib.sha256(archive.read(name + ".class")).hexdigest()
                matches = [line for line in result.stdout.decode().splitlines()
                           if line.startswith("BIND " + name + " ")]
                if len(matches) != 1 or not matches[0].endswith(" " + expected):
                    raise AssertionError("loaded original class binding " + name)
        runs[mode] = {"command": command, "rows": rows}
    after = {str(p): digest(p) for p in paths}
    products_after = {str(p): digest(p) for p in products}
    if before != after or products_before != products_after or \
       runs["interpreted"]["rows"] != runs["compiled"]["rows"]:
        raise AssertionError("immutable inputs and independent JVM agreement")
    report = {"status": "PASS", "scope": "direct original M.a(GB,IF) pass state",
              "before_sha256": before, "after_sha256": after,
              "products_before_sha256": products_before, "products_after_sha256": products_after,
              "runs": runs}
    (output / "capture.json").write_text(json.dumps(report, indent=2) + "\n")
    print(f"Charged Creeper original: 24 returned calls; {output / 'capture.json'}")


if __name__ == "__main__":
    main()
